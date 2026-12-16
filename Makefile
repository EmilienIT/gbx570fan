# SPDX-License-Identifier: GPL-2.0-only
ifneq ($(KERNELRELEASE),)
obj-m := gbx570fan.o
else
KDIR ?= /lib/modules/$(shell uname -r)/build
TEST_CFLAGS := -std=c11 -O2 -Wall -Wextra -Werror -I.
.PHONY: all clean test
all:
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)" modules
tests/test_count: tests/test_count.c count.h
	$(CC) $(TEST_CFLAGS) $< -o $@
tests/test_identity: tests/test_identity.c firmware.h
	$(CC) $(TEST_CFLAGS) $< -o $@ -lcrypto
tests/check_table: tests/check_table.c firmware.h
	$(CC) $(TEST_CFLAGS) $< -o $@ -lcrypto
test: tests/test_count tests/test_identity tests/check_table
	./tests/test_count
	./tests/test_identity
	python3 -B tests/test_firmware.py
	python3 -B tests/test_reader.py
clean:
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)" clean
	$(RM) tests/test_count tests/test_identity tests/check_table
endif
