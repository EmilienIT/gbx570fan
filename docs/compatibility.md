# Firmware compatibility

## What the module checks

The driver first checks the DMI board vendor and product. It requires a single matching GSWApp SSDT, validates its header, length and checksum, then works on a private copy. The X570 UD is the only board enabled by default.

## X570 UD

The current implementation recognizes the observed forms of the GGGA package, the GGGB date and the GGGT system-memory declaration. It checks bounds, field types, the board name, firmware family and the I/O declaration. Only designated bytes are normalized before hashing the whole table.

| Field | Allowed variation |
| --- | --- |
| Header | Checksum byte, after verifying the original checksum |
| GGGA | BIOS identifier and optional AGESA string with validated format and existing length |
| GGGB | Eight decimal date characters |
| GGGT | Firmware image placeholder or boot-time address with the observed region size |

The module never maps GGGT. It preserves the remaining AML bytes and compares the SHA-256 digest with four reviewed layouts. This check is intentionally conservative. A change to unrelated AML or to the encoded string length may require another fingerprint. Matching a few marker strings alone is insufficient. The fingerprint checks compatibility. It cannot authenticate firmware.

## Experimental boards

The X570 AORUS ELITE, X570 AORUS ELITE WIFI and X570 GAMING X require `allow_untested=1`. Each product has two reviewed fingerprints for the F40 and F41d image tables. After checksum and layout validation, only the checksum byte and GGGT relocation fields are normalized. The date and BIOS metadata remain part of the digest. A different product or even a change to the date fails the match. The option never bypasses the X570 UD rules.

A matching table allows the module to continue checking ACPI objects. It does not confirm the physical wiring or runtime behavior. The module warns and exposes generic labels on these boards. [Testing instructions](../README.md) include a temporary load and clean unload.

## ACPI namespace

After the table check, the module verifies the required method and field types under the GSA1 device. SIO4 reads the counters. SIO7 and SIO5 supply the first two temperatures. The remaining temperatures, PWM settings and mode bits come from indexed ACPI fields. The sixth counter is excluded. Its high byte is handled differently and the board mapping exposes five channels.

## Firmware samples

The [firmware inventory](firmware.csv) lists the offline result for the indicated board with the parameter off and on. It identifies the official archives, ZIP and image SHA-256 values, vendor checksums and raw table fingerprints. Sources were the manufacturer support pages for [X570 UD](https://www.gigabyte.com/us/Motherboard/X570-UD-rev-10/support), [AORUS ELITE](https://www.gigabyte.com/Motherboard/X570-AORUS-ELITE-rev-10/support), [AORUS ELITE WIFI](https://www.gigabyte.com/Motherboard/X570-AORUS-ELITE-WIFI-rev-1x/support) and [GAMING X](https://www.gigabyte.com/Motherboard/X570-GAMING-X-rev-10/support).

Images were checked using the sum of their bytes modulo 65536. The GSWApp SSDTs were extracted using [UEFIExtract A78](https://github.com/LongSoft/UEFITool/releases/tag/A78) and inspected with ACPICA iASL. No firmware is distributed here. The runtime table can differ from the on-disk image because the BIOS fills in a memory region and updates the checksum at boot.

## Limits of the comparison

The indexed register definitions and SIO0, SIO4, SIO5 and SIO7 method bytes matched across all twelve samples. These blocks total 1,079 bytes. The table comparator deliberately ignores other functions. The module still checks the entire normalized table. Matching reader code does not establish that board wiring, fan population, namespace resolution or control sources are identical.

Before promoting a board to default support, review its DMI identity, table and ACPI namespace. Check the physical headers against firmware readings and measure at least one fan outside the CPU header. Keep unknown boards disabled until those checks can be repeated.
