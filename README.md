# gbx570fan

Read fan speeds on the **Gigabyte X570 UD** through the motherboard's ACPI interface. This experimental Linux hwmon module is intended for systems where the firmware already reserves the IT8688E sensor ports. The BIOS retains control of fan curves.

The driver reports five tachometers, five raw PWM registers, five modes and fifteen curve thresholds. It exposes read-only attributes and uses ACPI methods and locked fields. It contains no fan control commands, direct port access or voltage estimates.

## Compatibility

| Motherboard | Firmware samples | Result |
| --- | --- | --- |
| X570 UD | F37a, F39, F40, F40d, F41b, F41e | All six pass the offline layout check |
| X570 AORUS ELITE | F40, F41d | Similar reader code, loading blocked |
| X570 AORUS ELITE WIFI | F40, F41d | Similar reader code, loading blocked |
| X570 GAMING X | F40, F41d | Similar reader code, loading blocked |

Only the X570 UD with F41e has been available for hardware checks. See [test results](docs/verification.md) for the distinction between offline checks and hardware observations.

Version 0.3 checks the board, the ACPI namespace and a fingerprint of a reviewed table layout. It allows certain changes to version strings, build metadata and firmware relocation. An unfamiliar layout fails closed. A new BIOS may still need review. The [compatibility notes](docs/compatibility.md) explain the allowed changes.

## Build and test

Use Linux with a matching configured kernel build tree, a C compiler, Make, Python 3 and the OpenSSL development headers for the userspace tests. The module uses the kernel SHA-256 implementation. The user-space library is only linked into test binaries.

```sh
make test
make W=1
```

With no firmware fixtures, two optional tests are skipped. To test privately extracted GSWApp SSDTs, supply your own raw table files. Use the complete SSDT with its 36-byte ACPI header.

```sh
python3 tests/test_firmware.py --accept reviewed.aml --reject other-board.aml
python3 tools/compare_readers.py reviewed.aml other-board.aml
```

The second command compares only the reader blocks. Its output cannot establish hardware support. Neither tool executes AML.

## Temporary hardware check

Start with the offline checks. Loading an external module can destabilize the kernel. Use an appropriate signing process if required by the system. Keep firmware resource checks enabled. Avoid concurrent access with a direct Super I/O driver or another version of this module. If an existing module or service is active, leave it in place until you have a separate maintenance window.

For a **fresh test** on the supported board, run the following from the build directory with a trusted build. Administrative privileges are required for loading and unloading.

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

## Interpreting readings

- CPU_FAN, SYS_FAN1, SYS_FAN2, PCH_FAN and CPU_OPT follow the [community map for SIV 0x40050607](https://github.com/frankcrawford/it87/blob/894c4107d329563d8871cbab5709bc9b267e7711/Sensors%20configs/Gigabyte/configs/gigabyte-it87-amd.conf#L554-L588). Check physical connections before relying on a label.
- Zero RPM can mean a stopped fan, a disconnected header or no tachometer signal. The conversion assumes two pulses per revolution.
- In automatic mode the PWM register can contain a curve setting. Its percentage of 255 does not tell you the live duty cycle. The three temperature columns describe the stop, start and full-speed settings.
- A [known conversion error](https://github.com/hramrach/lm-sensors/commit/62a955319152ce0595932789d10e955304213beb) in some libsensors builds can inflate percentages. The Python reader calculates them from the raw values.

See [contributing](CONTRIBUTING.md) to report results without sharing firmware. Licensed under [GPL-2.0-only](LICENSE).
