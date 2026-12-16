// SPDX-License-Identifier: GPL-2.0-only
/* Userspace runner for the exact same table checks used by the module. */
#include <stdio.h>
#include "firmware.h"

int main(int argc, char **argv)
{
	static unsigned char image[GB_MAX_TABLE + 1];
	size_t n = fread(image, 1, sizeof(image), stdin);

	enum gb_model model = gb_board(argc > 1 ? argv[1] : "X570 UD",
				       argc == 3 && !strcmp(argv[2], "--allow-untested"));

	if (ferror(stdin) || argc > 3)
		return 2;
	return gb_reviewed(image, n, model) ? 0 : 1;
}
