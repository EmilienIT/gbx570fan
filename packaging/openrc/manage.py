#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-only
"""Gentoo/OpenRC installer. Run with Python's isolated mode from a trusted checkout."""
import argparse
import base64
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import sys
import tempfile


NAME = "gbx570fan"
HERE = Path(__file__).resolve().parent
SRC = Path("/usr/local/src") / NAME
STATE = Path("/var/lib") / NAME
HOOK = Path("/etc/kernel/postinst.d/89-gbx570fan.install")
INIT = Path("/etc/init.d/gbx570fan")
LABELS = Path("/etc/sensors.d/gbx570fan.conf")
READER = Path("/usr/local/bin/gbx570fan-read")
LOADED = Path("/sys/module/gbx570fan")
LINK = Path("/etc/runlevels/default/gbx570fan")
MODULES = Path("/lib/modules")
LIVE = os.uname().release
SOURCES = ("Makefile", "gbx570fan.c", "count.h", "firmware.h", "test_count.c")
ENV = {"PATH": "/usr/sbin:/usr/bin:/sbin:/bin", "LC_ALL": "C"}


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def command(*args, capture=False, check=True):
    return subprocess.run(args, check=check, text=True, env=ENV,
                          stdout=subprocess.PIPE if capture else None,
                          stdin=subprocess.DEVNULL)


def output(*args):
    return command(*args, capture=True).stdout.strip()


def release(value):
    require(re.fullmatch(r"[0-9][A-Za-z0-9._+-]+", value) and ".." not in value,
            "Invalid kernel release")
    return value


def module(ver):
    return MODULES / release(ver) / "extra" / "gbx570fan.ko"


def package(experimental=False):
    repo = HERE.parents[1]
    result = {SRC / n: (repo / n, 0o644) for n in SOURCES}
    result[SRC / "test_count.c"] = (repo / "tests/test_count.c", 0o644)
    result.update({
        SRC / "manage.py": (HERE / "manage.py", 0o755),
        SRC / "rebuild.sh": (HERE / "rebuild.sh", 0o755),
        INIT: (HERE / NAME, 0o755),
        HOOK: (HERE / HOOK.name, 0o755),
        LABELS: (repo / "examples/x570-ud.conf", 0o644),
        READER: (repo / "tools/gbx570fan-read", 0o755),
    })
    if experimental:
        result[LABELS] = (repo / "examples/experimental.conf", 0o644)
    return result


def build(ver, sources):
    tree = MODULES / release(ver) / "build"
    require((tree / "Module.symvers").is_file() and
            (tree / "include/config/kernel.release").read_text().strip() == ver,
            "Missing or mismatched kernel build tree")
    with tempfile.TemporaryDirectory(prefix="gbx570fan-", dir="/var/tmp") as tmp:
        work = Path(tmp)
        for name in SOURCES:
            shutil.copyfile(sources[SRC / name][0], work / name)
        cc = "x86_64-pc-linux-gnu-gcc" if shutil.which(
            "x86_64-pc-linux-gnu-gcc", path=ENV["PATH"]) else "gcc"
        command(cc, "-O2", "-Wall", "-Wextra", "-Werror", "-I", work,
                work / "test_count.c", "-o", work / "unit")
        command(work / "unit")
        command("make", "-s", "-C", tree, f"M={work}", f"CC={cc}", "-j2", "W=1", "modules")
        ko = work / "gbx570fan.ko"
        require(output("modinfo", "-F", "name", ko) == NAME and
                output("modinfo", "-F", "vermagic", ko).split()[0] == ver,
                "Module metadata does not match the target")
        print(f"Built {NAME} for {ver}", flush=True)
        return ko.read_bytes()


def atomic(path, data, mode):
    path.parent.mkdir(parents=True, exist_ok=True)
    require(not path.is_symlink() and not path.parent.is_symlink(),
            f"Refusing a symbolic link at {path}")
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as f:
        tmp = Path(f.name)
        try:
            f.write(data)
            f.flush()
            os.fchmod(f.fileno(), mode)
            os.fsync(f.fileno())
            os.replace(tmp, path)
        finally:
            tmp.unlink(missing_ok=True)


def dump(path, obj):
    atomic(path, json.dumps(obj, sort_keys=True).encode(), 0o600)


def snapshot(paths):
    result = {}
    for p in paths:
        require(not p.is_symlink() and not p.parent.is_symlink(), f"Symlink at {p}")
        if p.exists():
            require(p.is_file(), f"Expected a regular file at {p}")
            result[p] = (p.read_bytes(), stat.S_IMODE(p.stat().st_mode))
    return result


def fingerprint(files):
    return {str(p): [hashlib.sha256(data).hexdigest(), mode]
            for p, (data, mode) in files.items()}


def checked_files():
    record = STATE / "current.json"
    if not record.exists():
        return {}
    known = json.loads(record.read_text())
    # A distro kernel removal can remove the module alongside its build tree.
    for name in list(known):
        p = Path(name)
        if p.name == "gbx570fan.ko" and not p.is_symlink() and not p.exists():
            del known[name]
    files = snapshot(map(Path, known))
    require(fingerprint(files) == known, "Managed files changed or missing. Check before continuing.")
    return files


def store_previous(old, new):
    dump(STATE / "previous.json", {
        "release": LIVE, "after": fingerprint(new),
        "files": {str(p): [base64.b64encode(data).decode(), mode]
                  for p, (data, mode) in old.items()},
    })


def previous(current):
    backup = json.loads((STATE / "previous.json").read_text())
    require(backup["release"] == LIVE and fingerprint(current) == backup["after"],
            "Rollback requires the original kernel and unchanged updated files")
    return {Path(p): (base64.b64decode(b, validate=True), mode)
            for p, (b, mode) in backup["files"].items()}


def running():
    return command("rc-service", NAME, "status", capture=True, check=False).returncode == 0


def stop():
    if INIT.exists() and running():
        command("rc-service", NAME, "stop")
    require(not LOADED.exists(), "A module outside the service is still active")


def start():
    command("rc-service", NAME, "start")
    require(running() and LOADED.is_dir(), "Service did not load the module")
    expected = output("modinfo", "-F", "srcversion", module(LIVE))
    require(expected and (LOADED / "srcversion").read_text().strip() == expected,
            "Unexpected loaded module")
    command(READER)
    command("sensors", "gbx570fan-*")
    if not LINK.is_symlink():
        command("rc-update", "add", NAME, "default")
    require(LINK.resolve(strict=True) == INIT, "Missing OpenRC default link")


def sync_files(old, new):
    for p in old.keys() - new.keys():
        p.unlink(missing_ok=True)
    for p, item in new.items():
        if old.get(p) != item:
            atomic(p, *item)
    changed = {p for p in old.keys() | new.keys()
               if p.name == "gbx570fan.ko" and old.get(p) != new.get(p)}
    for ko in changed:
        ver = release(ko.parent.parent.name)
        command("depmod", "-a", ver)
        if ko in new:
            require(Path(output("modinfo", "-k", ver, "-n", NAME)).resolve() == ko.resolve(),
                    "A different module takes precedence")
    require(fingerprint(snapshot(new)) == fingerprint(new), "Installed file mismatch")


def apply(old, new, reload_service):
    require(not snapshot(new.keys() - old.keys()), "Refusing to overwrite unmanaged files")
    if reload_service:
        require(not Path("/sys/module/it87").exists() or not new, "it87 is active")
        if old:
            require(LINK.is_symlink() and LINK.resolve() == INIT and running() and
                    LOADED.is_dir(), "Expected an active managed service in default")
            require((LOADED / "srcversion").read_text().strip() ==
                    output("modinfo", "-F", "srcversion", module(LIVE)),
                    "Refusing to unload an unexpected module")
        else:
            require(not LINK.is_symlink() and not LINK.exists() and not LOADED.exists(),
                    "Another installation is active")
    try:
        if reload_service and old:
            stop()
            if not new:
                command("rc-update", "del", NAME, "default")
        sync_files(old, new)
        if reload_service and new:
            start()
        dump(STATE / "current.json", fingerprint(new))
    except BaseException:
        print("Failed, restoring the preceding files and service", file=sys.stderr)
        if reload_service:
            if INIT.exists() and running():
                stop()
            elif LOADED.exists() and (LOADED / "srcversion").read_text().strip() == output(
                    "modinfo", "-F", "srcversion", module(LIVE)):
                command("rmmod", NAME)
            if not old and LINK.is_symlink():
                command("rc-update", "del", NAME, "default")
        sync_files(new, old)
        if reload_service and old and not running():
            start()
        raise


def check_board():
    name = Path("/sys/class/dmi/id/board_name").read_text().strip()
    if name == "X570 UD":
        return False
    require(name in {"X570 AORUS ELITE", "X570 AORUS ELITE WIFI", "X570 GAMING X"},
            "Unrecognized board")
    config = Path("/etc/conf.d/gbx570fan")
    require(config.is_file() and config.read_text().strip() == "allow_untested=1",
            "Experimental boards require explicit OpenRC opt-in. See the installation guide.")
    require(not config.is_symlink() and config.stat().st_uid == 0 and
            not config.stat().st_mode & 0o022, "Unsafe OpenRC configuration")
    print("WARNING: Experimental board, check physical fan assignments", file=sys.stderr)
    return True


def change(action, ver):
    old = checked_files()
    require(bool(old) == (action != "install"), "Use install once, then update")
    if action == "remove":
        new = {}
    elif action == "rollback":
        new = previous(old)
    elif action == "rebuild":
        new = dict(old)
        new[module(ver)] = (build(ver, {p: (p, mode) for p, (_, mode) in old.items()}), 0o644)
    else:
        assets = package(experimental=check_board())
        new = {p: (source.read_bytes(), mode) for p, (source, mode) in assets.items()}
        targets = {LIVE} | {p.parent.parent.name for p in old if p.name == "gbx570fan.ko"}
        for k in sorted(targets):
            new[module(k)] = (build(k, assets), 0o644)
    backup = STATE / "previous.json"
    last = backup.read_bytes() if action == "update" and backup.exists() else None
    if action == "update":
        store_previous(old, new)
    try:
        apply(old, new, action != "rebuild")
    except BaseException:
        if action == "update":
            if last is None:
                backup.unlink(missing_ok=True)
            else:
                atomic(backup, last, 0o600)
        raise
    if action in ("install", "remove", "rollback"):
        (STATE / "previous.json").unlink(missing_ok=True)
    if action == "remove":
        (STATE / "current.json").unlink()
        for d in (SRC, STATE):
            try:
                d.rmdir()
            except OSError:
                pass
    print(f"{action} OK")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["install", "update", "remove", "rollback",
                                            "rebuild", "check"])
    parser.add_argument("kernel", nargs="?", default=LIVE, type=release)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    require(args.action in ("rebuild", "check") or
            (not args.check and args.kernel == LIVE), "Unexpected option or target")
    if args.action == "check":
        build(args.kernel, package())
        return
    if args.check:
        build(args.kernel, {SRC / n: (SRC / n, 0o644) for n in SOURCES})
        return
    require(os.geteuid() == 0, "Administrative privileges required")
    os.umask(0o022)
    STATE.mkdir(mode=0o700, parents=True, exist_ok=True)
    require(not STATE.is_symlink() and STATE.stat().st_uid == 0 and
            stat.S_IMODE(STATE.stat().st_mode) == 0o700, "Unsafe state directory")
    lock = os.open(STATE, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW)
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        change(args.action, args.kernel)
    finally:
        os.close(lock)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as error:
        sys.exit(f"{NAME}: {error}")
