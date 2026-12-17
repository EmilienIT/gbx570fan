# gbx570fan

Read fan speeds on the **Gigabyte X570 UD** through ACPI. Three additional X570 boards are available for opt-in testing. This experimental Linux hwmon module is intended for systems where the firmware already reserves the IT8688E sensor ports. It leaves the board's fan control settings untouched.

The driver reports five tachometers, five raw PWM registers, five modes and fifteen curve thresholds. It exposes read-only attributes and uses ACPI methods and locked fields. It contains no fan control commands, direct port access or voltage estimates.

## Compatibility

| Motherboard | Firmware samples | Result |
| --- | --- | --- |
| X570 UD | F37a, F39, F40, F40d, F41b, F41e | Enabled by default for recognized layouts |
| X570 AORUS ELITE | F40, F41d | Experimental with `allow_untested=1` |
| X570 AORUS ELITE WIFI | F40, F41d | Experimental with `allow_untested=1` |
| X570 GAMING X | F40, F41d | Experimental with `allow_untested=1` |

**Hardware testing covers the X570 UD with F41e only.** Of the five channels, CPU_FAN was the only one to report a speed above zero. The other three boards passed offline checks on six manufacturer images. The default configuration rejects all six. See [test results](docs/verification.md).

**A matching firmware table cannot guarantee valid readings.** These ACPI methods come from a legacy Gigabyte monitoring interface and may be unreliable on other boards. [Check the readings against the firmware monitor](docs/compatibility.md#checking-fan-readings) before relying on them, especially after a BIOS update.

Version 0.3 checks the board, the ACPI namespace and a fingerprint of a reviewed table layout. On the X570 UD it permits specific changes to version strings, build metadata and firmware relocation. Experimental boards require a fingerprint specific to that product and firmware image. An unfamiliar layout fails closed. A new BIOS may still need review. The [compatibility notes](docs/compatibility.md) explain the allowed changes.

## Build and test

Use Linux with a matching configured kernel build tree, a C compiler, Make, Python 3 and the OpenSSL development headers for the userspace tests. The module uses the kernel SHA-256 implementation. The user-space library is only linked into test binaries.

```sh
make test
python3 -IB tests/test_openrc.py
make W=1
```

With no firmware fixtures, three optional tests are skipped. To test privately extracted GSWApp SSDTs, supply your own raw table files. Use the complete SSDT with its 36-byte ACPI header.

```sh
python3 tests/test_firmware.py --accept ud.aml --reject elite.aml \
    --candidate 'X570 AORUS ELITE' elite.aml
python3 tools/compare_readers.py ud.aml elite.aml
```

The second command compares only the reader blocks. Its output cannot establish hardware support. Neither tool executes AML.

## Temporary hardware check

Start with the offline checks. Loading an external module can destabilize the kernel. Use an appropriate signing process if required by the system. Keep firmware resource checks enabled. Avoid concurrent access with a direct Super I/O driver or another version of this module. If an existing module or service is active, leave it in place until you have a separate maintenance window.

For a **fresh test** on the X570 UD, run the following from the build directory with a trusted build. Administrative privileges are required for loading and unloading.

```sh
sudo insmod ./gbx570fan.ko
sensors 'gbx570fan-*'
python3 tools/gbx570fan-read
sudo rmmod gbx570fan
```

If loading fails, stop and check the kernel log. Do not unload an instance started by another service. The example above makes no boot-time changes. For optional WMI temperature labels and to hide misleading PWM percentages, preview the [board-specific configuration](examples/x570-ud.conf) on the X570 UD.

```sh
sensors -c examples/x570-ud.conf 'gbx570fan-*' 'gigabyte_wmi-*'
```

### Experimental boards

On an AORUS ELITE, AORUS ELITE WIFI or GAMING X with a matching image from the table above, use this **in place of** the X570 UD load command for a temporary test.

```sh
sudo insmod ./gbx570fan.ko allow_untested=1
```

The parameter defaults to off and can only be set at load time. The kernel warns that the board is untested on hardware. The reader prints a warning and shows `fan1` through `fan5`. Verify the physical assignments against the firmware monitor. Use [the neutral configuration](examples/experimental.conf) to hide PWM percentages. Unknown boards, mismatched firmware and unexpected ACPI objects remain blocked even with this option.

## Installation options

Source release v0.3.1 adds DKMS packaging. The kernel module still reports version 0.3. Choose one method to manage it.

- [DKMS](docs/dkms.md) builds for new kernels on distributions with DKMS hooks. Installation, automatic rebuild and removal have been tested in Debian 13 and Ubuntu 24.04 containers.
- [Gentoo and OpenRC](docs/openrc.md) provides the reader, automatic startup, rollback and a dedicated kernel rebuild hook.

The two methods manage the same module. Keep only one active. See the [changelog](CHANGELOG.md) for release details.

## Interpreting readings

- On the X570 UD, CPU_FAN, SYS_FAN1, SYS_FAN2, PCH_FAN and CPU_OPT follow the [community map for SIV 0x40050607](https://github.com/frankcrawford/it87/blob/894c4107d329563d8871cbab5709bc9b267e7711/Sensors%20configs/Gigabyte/configs/gigabyte-it87-amd.conf#L554-L588). Check physical connections before relying on a label.
- Zero RPM can mean a stopped fan, a disconnected header or no tachometer signal. The conversion assumes two pulses per revolution.
- In automatic mode the PWM register can contain a curve setting. Its percentage of 255 does not tell you the live duty cycle. The three temperature columns describe the stop, start and full-speed settings.
- A [known conversion error](https://github.com/hramrach/lm-sensors/commit/62a955319152ce0595932789d10e955304213beb) in some libsensors builds can inflate percentages. The Python reader calculates them from the raw values.

See [contributing](CONTRIBUTING.md) to report results without sharing firmware. Licensed under [GPL-2.0-only](LICENSE).
