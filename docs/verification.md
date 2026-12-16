# Version 0.3 verification

## Hardware

A temporary load on a Gigabyte X570 UD, BIOS F41e, IT8688E revision 1 and Linux 7.3.8 passed. The previous monitor was stopped for the trial. Its service was restored after unloading 0.3. The test did not change firmware settings or fan curves.

The test read 35 attributes per sample at one-second intervals. All attributes had read-only permissions. The CPU fan reported a minimum of 1,534 RPM, a median of 1,573 RPM and a maximum of 1,580 RPM across 15 samples. A separate spot check gave 1,577 RPM in both the Python reader and lm-sensors.

| Header | Raw PWM register | Mode | Stop / start / full speed (°C) |
| --- | ---: | --- | --- |
| CPU_FAN | 70 | Automatic | 0 / 20 / 65 |
| SYS_FAN1 | 70 | Automatic | 0 / 20 / 60 |
| SYS_FAN2 | 70 | Automatic | 0 / 20 / 60 |
| PCH_FAN | 42 | Automatic | 49 / 50 / 90 |
| CPU_OPT | 70 | Automatic | 0 / 20 / 65 |

The four other headers reported zero at the spot checks. Their physical wiring and tachometer accuracy have not been independently verified. These numbers illustrate the settings observed on this board.

## Offline validation

- Built the module against Linux 6.18.65 and 7.3.8 headers with extra compiler warnings enabled. Only 7.3.8 was used for the load test.
- Tested every 16-bit counter and all 256 signed temperature encodings, plus 132,608 control and duty combinations and invalid inputs.
- Checked the identity parser under AddressSanitizer and UndefinedBehaviorSanitizer, including short inputs and changes to the package length.
- Checked six X570 UD image tables, the live F41e table and six other-board tables with the userspace build of the same layout checker. All seven intended positives were accepted and the six other-board fixtures were rejected.
- Tested changes to metadata, fields, opcodes, I/O addresses, checksums and board identifiers. See [the fixture tests](../tests/test_firmware.py) and [the firmware inventory](firmware.csv).
- Compared the indexed register declarations and four read methods across all 13 tables. See [compatibility](compatibility.md).

The final source formatting was checked by rebuilding on the same kernel. The load-tested module and the rebuild matched byte for byte after stripping debug information and the build ID.

## Scope

Version 0.3 has not been tested across a reboot, suspend and resume, a kernel upgrade or an actual BIOS change. Other firmware images were inspected offline. The public test workflow uses synthetic inputs and skips the two fixture-dependent tests. Firmware files are excluded.
