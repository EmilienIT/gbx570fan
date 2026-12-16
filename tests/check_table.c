// SPDX-License-Identifier: GPL-2.0-only
/* Userspace runner for the exact same table checks used by the module. */
#include <stdio.h>
#include "firmware.h"

int main(void)
{
	static unsigned char image[GB_MAX_TABLE + 1];
	size_t n = fread(image, 1, sizeof(image), stdin);

	if (ferror(stdin))
		return 2;
	return gb_reviewed(image, n) ? 0 : 1;
}
