# DKMS installation

Use this route if your distribution manages external kernel modules with DKMS 3. It builds the same read-only driver as the [manual build](../README.md). DKMS handles kernel changes. The reader, temperature labels and service configuration are separate.

Use **one installer at a time**. The [OpenRC installation](openrc.md) has its own kernel hook. If that service already manages the module, keep using it or remove it with its own manager before switching. Avoid running a direct Super I/O driver alongside this module.

## Prerequisites

Use a trusted source tree that includes [`dkms.conf`](../dkms.conf). DKMS support starts with source release v0.3.1. The DKMS package and module both report 0.3 because the driver source is unchanged. You need a configured build tree for each kernel, DKMS, a compiler toolchain, Make, kmod and lm-sensors. For Debian and Ubuntu with a distribution kernel, install the matching headers.

```sh
sudo apt install dkms build-essential "linux-headers-$(uname -r)" kmod lm-sensors
```

Check the [board and firmware requirements](compatibility.md) before loading. A successful build only checks kernel compatibility. If Secure Boot requires signed modules, follow the distribution's module signing and key enrollment instructions. Keep signature enforcement enabled.

## Register and build

Start from the project root. Confirm that there is no previous installation or registered DKMS version of gbx570fan. The following subshell stops if the dedicated source directory already exists. The copy includes the build inputs and license only.

```sh
(
    set -eu
    src=/usr/src/gbx570fan-0.3
    sudo mkdir -m 0755 "$src"
    sudo install -m 0644 dkms.conf Makefile gbx570fan.c count.h firmware.h LICENSE "$src/"
    sudo dkms add -m gbx570fan -v 0.3
    sudo dkms build -m gbx570fan -v 0.3 -k "$(uname -r)"
    sudo dkms install -m gbx570fan -v 0.3 -k "$(uname -r)"
    sudo dkms status -m gbx570fan -v 0.3
    modinfo -k "$(uname -r)" gbx570fan
)
```

The version `0.3` identifies the module. Check that the first field of `vermagic` matches the target kernel and that the module path belongs to the DKMS installation. The configuration requests automatic builds when the distribution runs the DKMS kernel hooks. After a kernel update, check `dkms status` for the new release before rebooting.

## Load when needed

On a supported X570 UD with neither driver loaded, run the following.

```sh
sudo modprobe gbx570fan
sensors -c examples/x570-ud.conf 'gbx570fan-*' 'gigabyte_wmi-*'
python3 tools/gbx570fan-read
```

For a temporary test on a [reviewed experimental board](compatibility.md), substitute `sudo modprobe gbx570fan allow_untested=1` for the load command. Use `examples/experimental.conf` and query only `gbx570fan-*`. Check the kernel warning and verify the generic fan numbers against the firmware monitor. The option is disabled by default. DKMS does not set it or configure boot-time loading.

## Remove

Stop any readers that depend on the driver. If you loaded the module manually, unload it with `sudo modprobe -r gbx570fan`. If unloading fails, resolve that first. Remove only this package version and its dedicated source files.

```sh
(
    set -eu
    sudo dkms remove -m gbx570fan -v 0.3 --all
    cd /usr/src/gbx570fan-0.3
    sudo rm -- dkms.conf Makefile gbx570fan.c count.h firmware.h LICENSE
    cd ..
    sudo rmdir gbx570fan-0.3
)
```

A nonempty source directory is retained for inspection. Some package managers clean up source files themselves. For a distribution package, use its own removal procedure.
