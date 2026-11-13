/* B2: lengths 55, 56, 63, 64 and 65 bytes (the padding edges) match
** sha256sum of the same bytes. Digests computed with sha256sum when the
** test was written; byte i of the message is (i * 7 + 3) & 255.
** tests/core/sha256/, core/sha256/CONTRACT.md */
#include "hwtest.h"
#include "../../../core/sha256/sha256.h"

static const struct
{
	size_t		len;
	const char	*want;
}	g_cases[] = {
	{55, "e7313d333c272e639f790978283f9eb392e843d0f29b7016828bb1daa4aac70b"},
	{56, "4324d65f3c103567f5589c710bc08f8523f929a9272e3af36fc968e52abc6c27"},
	{63, "81c80242132f230c3bd41b3e63bbcff16107339549214a99614ff26664625055"},
	{64, "39e3d7b6b5d075d37d053ad89b24b41bef4f3c29760c84447cab3f3be1882241"},
	{65, "aacca6ff74fdbb296d165a45cecfa04e5127bc008770fbbdd48006f2d2fae95e"},
};

/* the digest of len bytes at data, as hex; says when it looks unbuilt */
static void	digest_hex(const uint8_t *data, size_t len, char hex[65])
{
	uint8_t	out[32];
	size_t	i;
	int		zero;

	memset(out, 0, sizeof(out));
	sha256(data, len, out);
	zero = 1;
	for (i = 0; i < 32; i++)
	{
		snprintf(hex + 2 * i, 3, "%02x", out[i]);
		zero &= (out[i] == 0);
	}
	if (zero)
		fprintf(stderr, "sha256: not built (all-zero digest)\n");
}

int	main(void)
{
	uint8_t	buf[1 + 65];
	char	hex[65];
	size_t	i;
	size_t	k;
	char	msg[96];

	hw_session_begin();
	for (k = 0; k < sizeof(g_cases) / sizeof(g_cases[0]); k++)
	{
		/* aligned, then one byte off: the input needs no alignment */
		for (i = 0; i < g_cases[k].len; i++)
			buf[i] = (uint8_t)((i * 7 + 3) & 255);
		digest_hex(buf, g_cases[k].len, hex);
		snprintf(msg, sizeof(msg), "B2 length %zu: got %s",
			g_cases[k].len, hex);
		HW_CHECK(strcmp(hex, g_cases[k].want) == 0, msg);
		for (i = 0; i < g_cases[k].len; i++)
			buf[1 + i] = (uint8_t)((i * 7 + 3) & 255);
		digest_hex(buf + 1, g_cases[k].len, hex);
		snprintf(msg, sizeof(msg), "B2 length %zu, unaligned: got %s",
			g_cases[k].len, hex);
		HW_CHECK(strcmp(hex, g_cases[k].want) == 0, msg);
	}
	/* only len bytes count: a different byte past the end changes nothing */
	for (i = 0; i < 64; i++)
		buf[i] = (uint8_t)((i * 7 + 3) & 255);
	buf[63] ^= 0xff;
	digest_hex(buf, 63, hex);
	HW_CHECK(strcmp(hex, g_cases[2].want) == 0,
		"B2 length 63 ignores the byte after it");
	return (hw_done());
}
