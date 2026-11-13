/* B1: the FIPS 180-4 / NIST test vectors give their digests.
** tests/core/sha256/, core/sha256/CONTRACT.md */
#include "hwtest.h"
#include "../../../core/sha256/sha256.h"

static char	g_million[1000000];

/* 1 when sha256 of data gives the digest whose hex is want */
static int	digest_is(const void *data, size_t len, const char *want)
{
	uint8_t	out[32];
	char	hex[65];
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
	if (strcmp(hex, want) != 0)
	{
		fprintf(stderr, "len %zu: got %s\n           want %s\n", len, hex,
			want);
		return (0);
	}
	return (1);
}

int	main(void)
{
	const char	*m448;
	const char	*m896;

	m448 = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
	m896 = "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmn"
		"hijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu";
	hw_session_begin();
	HW_CHECK(digest_is("", 0, "e3b0c44298fc1c149afbf4c8996fb924"
			"27ae41e4649b934ca495991b7852b855"), "B1 empty message");
	HW_CHECK(digest_is(NULL, 0, "e3b0c44298fc1c149afbf4c8996fb924"
			"27ae41e4649b934ca495991b7852b855"), "B1 NULL, length 0");
	HW_CHECK(digest_is("abc", 3, "ba7816bf8f01cfea414140de5dae2223"
			"b00361a396177a9cb410ff61f20015ad"), "B1 \"abc\"");
	HW_CHECK(strlen(m448) == 56, "B1 448-bit message is 56 bytes");
	HW_CHECK(digest_is(m448, 56, "248d6a61d20638b8e5c026930c3e6039"
			"a33ce45964ff2167f6ecedd419db06c1"), "B1 448-bit message");
	HW_CHECK(strlen(m896) == 112, "B1 896-bit message is 112 bytes");
	HW_CHECK(digest_is(m896, 112, "cf5b16a778af8380036ce59e7b049237"
			"0b249b11e8f07a51afac45037afee9d1"), "B1 896-bit message");
	memset(g_million, 'a', sizeof(g_million));
	HW_CHECK(digest_is(g_million, sizeof(g_million),
			"cdc76e5c9914fb9281a1c7e284d73e67"
			"f1809a48a497200e046d39ccc7112cd0"), "B1 one million \"a\"");
	return (hw_done());
}
