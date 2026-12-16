# Gentoo and OpenRC

The optional installer manages the read-only monitor, the command-line reader, a sensors configuration, a kernel install hook and an OpenRC service in the default runlevel. It builds an external kernel module locally. It leaves the BIOS fan controller in charge.

Use either this installer or [DKMS](dkms.md) to manage the module. Remove a previous DKMS installation before using the OpenRC manager.

## Before installing

Use a trusted source tree and a matching kernel build tree with `Module.symvers`. The installer expects Python 3, GCC, Make, kmod, OpenRC and lm-sensors. Follow the [build instructions](../README.md) for the full test suite. Run this additional check as an ordinary user from the project root.

```sh
python3 -I packaging/openrc/manage.py check
```

This runs the conversion tests, builds in a temporary directory and checks the module name and target kernel. A successful build alone cannot establish firmware compatibility. Test a temporary load first and unload that instance before installing. The service expects an available `srcversion` and refuses to start alongside `it87`. The installer has no module signing step. If the kernel requires signing, use the distribution's trusted signing procedure before loading and keep signature enforcement enabled.

### Experimental boards only

Skip this section on the X570 UD.

For an experimental board, read the [compatibility limits](compatibility.md) and complete the temporary test first. To opt in on every service start, an administrator must create a regular, root-owned file at `/etc/conf.d/gbx570fan` with mode `0644` containing this one line.

```sh
allow_untested=1
```

The installer selects generic labels and checks this setting on install and update. The service warns when enabling the option. The module still checks the vendor, product, table fingerprint and ACPI objects. If testing ends, remove the managed installation before deleting the administrator-created file.

## Install and inspect

Run the following from the root of the trusted source tree. Use an administrative account for the installer. Review the source and keep the tree protected from changes by other users while running it.

```sh
sudo python3 -I packaging/openrc/manage.py install
rc-service gbx570fan status
gbx570fan-read
sensors 'gbx570fan-*'
```

Installation adds the service to the default runlevel and checks the live reader. The manager refuses to overwrite an existing unmanaged installation. Move custom sensor settings to a separate file. Local edits to managed files can block later maintenance.

## Update or roll back

Run an update from the new trusted source tree. It rebuilds for the running kernel and previously managed kernel releases still present. A short gap in readings is expected when the service reloads.

```sh
sudo python3 -I packaging/openrc/manage.py update
```

If applying the update fails, the manager attempts to restore the previous files and service. After a successful update, one previous version is available for rollback on the same kernel while the updated files and inventory remain unchanged. A subsequent update replaces the backup. A kernel rebuild can invalidate it.

```sh
sudo python3 -I packaging/openrc/manage.py rollback
```

## Kernel changes

On systems that invoke `/etc/kernel/postinst.d/89-gbx570fan.install` with the new release as the first argument, the hook rebuilds the module for that release without restarting the current service. A failure prints a warning and lets kernel installation continue. Check the build before booting a new kernel. Replace `KERNEL_RELEASE` below with the exact installed release.

```sh
python3 -I packaging/openrc/manage.py rebuild KERNEL_RELEASE --check
sudo python3 -I packaging/openrc/manage.py rebuild KERNEL_RELEASE
modinfo -k KERNEL_RELEASE gbx570fan
```

The first command tests the installed sources with the target headers. The second installs the rebuilt module and updates the dependency index. The hook uses the same installed sources, including `firmware.h`. After boot, check the service and readings again.

## Remove

```sh
sudo python3 -I packaging/openrc/manage.py remove
```

This stops the managed service, removes its runlevel entry, managed files, modules and rollback state. An experimental opt-in file created by the administrator remains under their control.
