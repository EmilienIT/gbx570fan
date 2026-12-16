# Contributing

Start with an offline test and include the board model and revision, BIOS version, kernel release, module version and the observed behavior. Distinguish a table check from loading the module. Include a small sanitized excerpt of the readings and whether the same header was checked in firmware.

Please keep machine identifiers, access information, personal details, complete logs and raw firmware private. For public firmware refer to the manufacturer's support page and the file checksum. Do not attach BIOS archives or ACPI dumps.

Run `make test` and build with `make W=1`. Changes to a firmware check should include positive and negative cases, including a changed sensor operation. Preserve the read-only design, retain licensing information and describe any assumptions about hardware. Avoid adding blanket overrides or reducing system-wide ACPI protections.
