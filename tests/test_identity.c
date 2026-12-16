// SPDX-License-Identifier: GPL-2.0-only
#include <assert.h>
#include <stdlib.h>
#include "firmware.h"

int main(void)
{
	static const unsigned char valid[] =
		"\x08GGGA\x12\x2f\x06\rF00x\0\rX570 UD\0\rX570UD\0\r8AMTS008\0"
		"\x0c\x00\x00\x00\x01\r12000";
	unsigned char copy[sizeof(valid)];
	size_t n, i;

	for (n = 0; n < sizeof(valid); ++n) {
		unsigned char *shortened = malloc(n ? n : 1);

		assert(shortened);
		memcpy(shortened, valid, n);
		assert(!gb_identity(shortened, n));
		free(shortened);
	}
	memcpy(copy, valid, sizeof(copy));
	assert(gb_identity(copy, sizeof(copy)));
	for (i = 0; i < 256; ++i) {
		memcpy(copy, valid, sizeof(copy));
		copy[6] = i;
		assert(gb_identity(copy, sizeof(copy)) == (i == valid[6]));
	}
	memcpy(copy, valid, sizeof(copy));
	assert(!gb_reviewed(copy, sizeof(copy), GB_UD));
	assert(gb_board(NULL, true) == GB_UNKNOWN);
	assert(gb_board("X570 UD", false) == GB_UD);
	assert(gb_board("X570 UD", true) == GB_UD);
	assert(gb_board("X570 AORUS ELITE", false) == GB_UNKNOWN);
	assert(gb_board("X570 AORUS ELITE", true) == GB_ELITE);
	assert(gb_board("X570 AORUS ELITE WIFI", false) == GB_UNKNOWN);
	assert(gb_board("X570 AORUS ELITE WIFI", true) == GB_WIFI);
	assert(gb_board("X570 GAMING X", false) == GB_UNKNOWN);
	assert(gb_board("X570 GAMING X", true) == GB_GAMING);
	assert(gb_board("X570 GAMING X V2", true) == GB_UNKNOWN);
	return 0;
}
