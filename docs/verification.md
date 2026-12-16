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

The other four headers read zero at the spot checks. The stationary chipset fan was consistent with a 45–47 °C chipset temperature below the observed 50 °C start setting. A positive RPM reading on that header is still unverified. These values illustrate one board's settings. The physical assignments and tachometer calibration have not been independently verified.

## Installation and startup

The X570 UD ran three separate checks on Linux 7.3.8. Each series covered 15 samples of 35 read-only attributes. The last two also checked the labels of the five fan channels and six separate WMI temperatures through lm-sensors.

| Check | CPU fan minimum / median / maximum (RPM) | Result |
| --- | --- | --- |
| Temporary 0.3 load | 1,534 / 1,573 / 1,580 | Previous reader restored |
| After a reboot with the first 0.3 build | 1,603 / 1,622 / 1,626 | OpenRC started the service in the default runlevel |
| Final build with experimental support available | 1,577 / 1,580 / 1,607 | OpenRC reloaded the module and `allow_untested` read back as `N` |

The reboot preceded the addition of the opt-in parameter. The final update used a live service reload. The update verified the previous backup without performing a live downgrade. A separate staged test with real kernel builds and simulated service operations restored the preceding installation byte for byte.

## Offline validation

- Built the module against Linux 6.18.65 and 7.3.8 headers with extra compiler warnings enabled. Only 7.3.8 was used for the load test.
- Tested every 16-bit counter and all 256 signed temperature encodings, plus 132,608 control and duty combinations and invalid inputs.
- Checked the identity parser under AddressSanitizer and UndefinedBehaviorSanitizer, including short inputs and changes to the package length.
- Checked six X570 UD image tables, the live F41e table and six other-board tables with the userspace build of the same layout checker. The default accepted all seven X570 UD inputs and rejected the other six. With opt-in enabled, each of the six experimental inputs passed only with its matching product. Cross-product attempts, modified sensor operations and changes to experimental image dates were rejected.
- Tested changes to metadata, fields, opcodes, I/O addresses, checksums and board identifiers. See [the fixture tests](../tests/test_firmware.py) and [the firmware inventory](firmware.csv).
- Compared the indexed register declarations and four read methods across all 13 tables. See [compatibility](compatibility.md).
- Ran nine OpenRC installer tests, including failed installs, rollback, kernel selection, local file changes and the explicit opt-in requirement. Rebuilt from the installed sources against both kernel versions without switching kernels.

## DKMS testing after v0.3.0

The DKMS configuration was added after the release archive. It builds the same module sources. These tests checked installation and the kernel module metadata without loading the DKMS builds.

| Environment | DKMS | Kernel target | Test |
| --- | --- | --- | --- |
| Debian 13 container | 3.2.2 | 6.12.122+deb13-amd64 | Explicit install, automatic rebuild, removal |
| Ubuntu 24.04 container | 3.0.11 | 6.8.0-155-generic | Explicit install, automatic rebuild, removal |
| Isolated Gentoo filesystem | 3.5.1 | 6.18.65 and 7.3.8 | Explicit install for the first kernel, automatic build for the second, removal from both |

The [CI run](https://github.com/EmilienIT/gbx570fan/actions/runs/49843365867) checked name, version, kernel release, the opt-in parameter and removal. The isolated two-kernel test also compared source versions with the live OpenRC module. These checks do not cover a reboot into a DKMS-managed kernel, Secure Boot key enrollment or builds on other distributions.

## Scope

Testing did not cover suspend and resume, booting a newly upgraded kernel, changing the BIOS, or loading on an experimental board. Public CI builds a real kernel module against Debian kernel headers without loading it. It runs the synthetic tests and skips the three tests requiring private firmware tables. The separate offline run supplied all fixtures. No firmware files are distributed.
