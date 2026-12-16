/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef GBX570_FIRMWARE_H
#define GBX570_FIRMWARE_H

#ifdef __KERNEL__
#include <crypto/sha2.h>
#include <linux/string.h>
#include <linux/array_size.h>
#else
#include <openssl/sha.h>
#include <stdbool.h>
#include <string.h>
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif

#define GB_MAX_TABLE 65536U

enum gb_model {
	GB_UNKNOWN, GB_UD, GB_ELITE, GB_WIFI, GB_GAMING,
};

static enum gb_model gb_board(const char *name, bool opt_in)
{
	if (!name)
		return GB_UNKNOWN;
	if (!strcmp(name, "X570 UD"))
		return GB_UD;
	if (!opt_in)
		return GB_UNKNOWN;
	if (!strcmp(name, "X570 AORUS ELITE"))
		return GB_ELITE;
	if (!strcmp(name, "X570 AORUS ELITE WIFI"))
		return GB_WIFI;
	if (!strcmp(name, "X570 GAMING X"))
		return GB_GAMING;
	return GB_UNKNOWN;
}

/* Offline only. Bind each full-table digest to a single DMI product. */
static const struct {
	enum gb_model model;
	unsigned char digest[32];
} gb_experimental[] = {
	{ GB_ELITE, { /* F40 */
		0x0b, 0x4e, 0x7d, 0x7e, 0xb5, 0x59, 0x43, 0xf1,
		0x52, 0x91, 0x38, 0x43, 0x11, 0x62, 0x55, 0xad,
		0x96, 0x03, 0x84, 0xf5, 0x2f, 0xed, 0x92, 0xb5,
		0xd8, 0xdf, 0xb4, 0x68, 0x90, 0x46, 0x55, 0xb5,
	} },
	{ GB_ELITE, { /* F41d */
		0x9e, 0x5f, 0xd2, 0x3d, 0x65, 0xa0, 0xc9, 0xef,
		0x06, 0xca, 0x61, 0xd6, 0x20, 0xcf, 0x4a, 0x93,
		0x26, 0x21, 0xbc, 0xa1, 0x27, 0x54, 0x86, 0xd3,
		0x9c, 0x70, 0x44, 0xf2, 0x4a, 0x3c, 0xb8, 0x7c,
	} },
	{ GB_WIFI, { /* F40 */
		0xe9, 0x64, 0x38, 0x89, 0x0e, 0x56, 0x5e, 0xd8,
		0x3f, 0xbb, 0x48, 0x67, 0x07, 0xe5, 0x4c, 0xfd,
		0x42, 0x54, 0x22, 0x6c, 0x62, 0xb4, 0x18, 0x3f,
		0xd4, 0x81, 0x8a, 0x4f, 0xe8, 0xcd, 0xe5, 0x4d,
	} },
	{ GB_WIFI, { /* F41d */
		0x60, 0x7d, 0xb3, 0x5e, 0xd7, 0x7c, 0xe9, 0x01,
		0x5e, 0xda, 0xf5, 0x1c, 0x0b, 0x3a, 0x7a, 0x71,
		0x28, 0x31, 0xd0, 0xbb, 0x12, 0x99, 0x81, 0x08,
		0xe1, 0xe4, 0xdc, 0xc7, 0x13, 0x09, 0x52, 0x8a,
	} },
	{ GB_GAMING, { /* F40 */
		0xa5, 0xe2, 0x78, 0x6d, 0x74, 0xf3, 0xf2, 0x0b,
		0xc9, 0x45, 0x11, 0xed, 0x0f, 0x2f, 0x5d, 0x98,
		0x5b, 0x41, 0x81, 0x1a, 0x6a, 0xaa, 0xd9, 0xbe,
		0x46, 0xa6, 0x20, 0xd4, 0x6c, 0x05, 0xf8, 0xc9,
	} },
	{ GB_GAMING, { /* F41d */
		0xa6, 0xdc, 0xd0, 0x3d, 0x53, 0x51, 0x2d, 0x7f,
		0x4b, 0x36, 0x8c, 0xd4, 0x3a, 0xa9, 0x26, 0x9c,
		0x1a, 0xc0, 0xf8, 0x3b, 0xde, 0x40, 0x0a, 0x4c,
		0x4a, 0x9a, 0xbf, 0x86, 0x3f, 0x79, 0x37, 0x1f,
	} },
};

/* SHA-256 of the entire reviewed SSDT after gb_normalize(). */
static const unsigned char gb_layouts[][32] = {
	/* F39 and F40 */
	{
		0xce, 0x0b, 0xd3, 0x84, 0x62, 0x85, 0x2a, 0x2c,
		0x6b, 0xd4, 0x88, 0x2d, 0x07, 0xda, 0x82, 0xa2,
		0xcc, 0xb8, 0xd3, 0x14, 0x3d, 0x58, 0x06, 0xbf,
		0x16, 0xc3, 0x3b, 0x56, 0xfe, 0x57, 0x37, 0x17,
	},
	/* F40d */
	{
		0x80, 0xc7, 0x1f, 0x3c, 0x15, 0xf5, 0xf9, 0x00,
		0x65, 0x9a, 0x5d, 0x4c, 0xe2, 0x1e, 0xea, 0xb9,
		0x29, 0xfc, 0x44, 0x60, 0x33, 0xe5, 0x4c, 0x89,
		0xc4, 0x81, 0x79, 0xf0, 0xa0, 0x75, 0x38, 0xba,
	},
	/* F41b and F41e */
	{
		0x38, 0x89, 0xed, 0x72, 0xe0, 0x99, 0x7f, 0x63,
		0x07, 0xa6, 0xe3, 0x20, 0x8a, 0x1d, 0xce, 0x95,
		0xc3, 0x7a, 0xa4, 0x5c, 0x2e, 0x72, 0xf4, 0x12,
		0x2a, 0xa9, 0xe0, 0xcf, 0x8a, 0x6b, 0x87, 0xc4,
	},
	/* F37a */
	{
		0xa6, 0x03, 0x56, 0x6a, 0xcc, 0xfd, 0x3d, 0x73,
		0x66, 0x6b, 0x40, 0x68, 0x42, 0xac, 0x7b, 0x0a,
		0xce, 0xed, 0xec, 0x2d, 0x66, 0xae, 0x32, 0x0a,
		0x0b, 0x4c, 0xa5, 0x6c, 0x9f, 0xa0, 0xaa, 0x94,
	},
};

/* A marker is only a candidate. The final hash verifies its exact context. */
static unsigned char *gb_unique(unsigned char *buf, size_t len,
				const char *tag, size_t n)
{
	unsigned char *found = NULL;
	size_t pos;

	if (!n || n > len)
		return NULL;
	for (pos = 36; pos <= len - n; ++pos) {
		if (buf[pos] != (unsigned char)tag[0] || memcmp(buf + pos, tag, n))
			continue;
		if (found)
			return NULL;
		found = buf + pos;
	}
	return found;
}

#define GB_TAG(b, n, s) gb_unique(b, n, s, sizeof(s) - 1)

static bool gb_digit(unsigned char v)
{
	return v >= '0' && v <= '9';
}

/*
 * Only the two observed GGGA package forms, with one-byte PkgLength.
 * Keep type tags, lengths, board names and the firmware family identifier.
 */
static bool gb_identity(unsigned char *p, size_t n)
{
	static const char board[] = "\rX570 UD\0\rX570UD\0\r8AMTS008\0\x0c\x00\x00\x00\x01";
	unsigned char *end, *q, *ver;
	size_t i;

	if (n < 10 || p[6] < 10 || p[6] >= 64 || n < 6U + p[6] ||
	    (p[7] != 5 && p[7] != 6) || p[8] != 0x0d)
		return false;
	end = p + 6 + p[6];
	ver = p + 9;
	if (end - ver < 4 || ver[0] != 'F' || !gb_digit(ver[1]) || !gb_digit(ver[2]))
		return false;
	q = ver + 3;
	if (*q >= 'a' && *q <= 'z')
		q++;
	if ((size_t)(end - q) < sizeof(board) || *q ||
	    memcmp(q + 1, board, sizeof(board) - 1))
		return false;
	memset(ver, 0, q - ver);
	q += sizeof(board);
	if (p[7] == 5)
		return q == end;
	if (end - q < 6 || end - q > 7 || *q++ != 0x0d || end[-1])
		return false;
	for (i = 0; i < (size_t)(end - q - 1); ++i) {
		if (!gb_digit(q[i]) && !(q[i] >= 'a' && q[i] <= 'z') &&
		    !(q[i] >= 'A' && q[i] <= 'Z'))
			return false;
	}
	memset(q, 0, end - q - 1);
	return true;
}

/* Mutate a private copy only. Never map GGGT or access its contents. */
static bool gb_normalize(unsigned char *b, size_t n, enum gb_model model)
{
	unsigned char *id, *date, *region;
	unsigned char sum = 0;
	size_t i;

	if (n < 36 || n > GB_MAX_TABLE || memcmp(b, "SSDT", 4) ||
	    b[4] != (n & 255) || b[5] != ((n >> 8) & 255) ||
	    b[6] != (n >> 16) || b[7] || b[8] != 2 ||
	    memcmp(b + 10, "GBT\0\0\0GSWApp\0\0", 14))
		return false;
	for (i = 0; i < n; ++i)
		sum += b[i];
	if (sum)
		return false;

	/* SystemIO 0xa45, two bytes, firmware-managed indexed access. */
	if (!GB_TAG(b, n, "\x08SIOG\x0b\x45\x0a\x5b\x80SIO1\x01SIOG\x0a\x02"))
		return false;
	id = GB_TAG(b, n, "\x08GGGA\x12");
	date = GB_TAG(b, n, "\x08GGGB\x0d");
	region = GB_TAG(b, n, "\x5b\x80GGGT\x00\x0c");
	if (!id || !date || !region || (size_t)(b + n - date) < 15 ||
	    (size_t)(b + n - region) < 15 || date[14] || region[12] != 0x0b)
		return false;
	if (model == GB_UD && !gb_identity(id, b + n - id))
		return false;
	for (i = 6; i < 14; ++i)
		if (!gb_digit(date[i]))
			return false;

	/*
	 * The image has a placeholder. Firmware relocates the unrelated
	 * system-memory region at boot. Its opcode and length type stay fixed.
	 */
	if (memcmp(region + 8, "\x00\x00\xff\xff\x0b\x55\xaa", 7) &&
	    (region[13] != 0 || region[14] != 1))
		return false;
	memset(region + 8, 0, 4);
	memset(region + 13, 0, 2);
	if (model == GB_UD)
		memset(date + 6, 0, 8);
	b[9] = 0;
	return true;
}

static bool gb_reviewed(unsigned char *copy, size_t len, enum gb_model model)
{
	unsigned char digest[32];
	size_t i;

	if (model == GB_UNKNOWN || !gb_normalize(copy, len, model))
		return false;
#ifdef __KERNEL__
	sha256(copy, len, digest);
#else
	if (!SHA256(copy, len, digest))
		return false;
#endif
	if (model != GB_UD) {
		for (i = 0; i < ARRAY_SIZE(gb_experimental); ++i)
			if (gb_experimental[i].model == model &&
			    !memcmp(digest, gb_experimental[i].digest, sizeof(digest)))
				return true;
		return false;
	}
	for (i = 0; i < ARRAY_SIZE(gb_layouts); ++i)
		if (!memcmp(digest, gb_layouts[i], sizeof(digest)))
			return true;
	return false;
}

#endif
