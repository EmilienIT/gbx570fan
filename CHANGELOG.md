# Changelog

## v0.3.1 (2026-12-16)

- Added [DKMS support](docs/dkms.md) for the existing 0.3 module, with CI coverage of installation, automatic rebuild and removal on Debian and Ubuntu. Firmware checks and the default board selection are unchanged.
- Documented how to choose between DKMS and the existing OpenRC installer. Working OpenRC installations need no changes for this release.

## v0.3.0 (2026-12-16)

- The X570 UD now uses reviewed ACPI table layouts instead of a fixed BIOS version. Six manufacturer images passed offline checks. Only F41e has been tested on hardware.
- Added opt-in experiments for X570 AORUS ELITE, X570 AORUS ELITE WIFI and X570 GAMING X with reviewed F40 and F41d tables. The new `allow_untested` parameter defaults to off. Experimental loads emit a warning and use generic fan labels.
- Added optional [OpenRC installation, update, rollback and removal](docs/openrc.md) with a kernel rebuild hook and target checks.
- Added CI builds against Linux headers, a simulated service lifecycle and tests for product and firmware mismatches.
- Kept the five fan channels read-only. Automatic-mode PWM values are curve settings. Verify physical connections before relying on labels.

See the [hardware and offline test results](docs/verification.md) for the scope of validation.
