/* B3: sha256_hex is the hex form of sha256, lower case.
** tests/core/sha256/, core/sha256/CONTRACT.md */
#include "hwtest.h"
#include "../../../core/sha256/sha256.h"

/* checks sha256_hex against sha256 for len bytes of data */
static void	check_len(const uint8_t *data, size_t len)
{
	uint8_t	out[32];
	char	want[65];
	char	got[65 + 8];
	char	msg[160];
	size_t	i;

	sha256(data, len, out);
	for (i = 0; i < 32; i++)
		snprintf(want + 2 * i, 3, "%02x", out[i]);
	memset(got, '#', sizeof(got));
	sha256_hex(data, len, got);
	if (got[0] == '\0')
		fprintf(stderr, "sha256_hex: not built (empty string)\n");
	snprintf(msg, sizeof(msg), "B3 length %zu: got \"%.65s\", want \"%s\"",
		len, got, want);
	HW_CHECK(memcmp(got, want, 64) == 0, msg);
	snprintf(msg, sizeof(msg), "B3 length %zu: NUL after 64 digits", len);
	HW_CHECK(got[64] == '\0', msg);
	for (i = 0; i < 64; i++)
		if (!((got[i] >= '0' && got[i] <= '9')
				|| (got[i] >= 'a' && got[i] <= 'f')))
			break ;
	snprintf(msg, sizeof(msg), "B3 length %zu: only 0-9 a-f", len);
	HW_CHECK(i == 64, msg);
	for (i = 65; i < sizeof(got); i++)
		if (got[i] != '#')
			break ;
	snprintf(msg, sizeof(msg), "B3 length %zu: nothing past out[64]", len);
	HW_CHECK(i == sizeof(got), msg);
}

int	main(void)
{
	static uint8_t	data[200];
	size_t			i;
	char			hex[65];

	hw_session_begin();
	for (i = 0; i < sizeof(data); i++)
		data[i] = (uint8_t)(255 - i);
	check_len(data, 0);
	check_len(data, 1);
	check_len(data, 64);
	check_len(data, sizeof(data));
	/* a known digest with letters a-f in it: "abc" */
	memset(hex, 0, sizeof(hex));
	sha256_hex("abc", 3, hex);
	HW_CHECK(strcmp(hex, "ba7816bf8f01cfea414140de5dae2223"
			"b00361a396177a9cb410ff61f20015ad") == 0,
		"B3 \"abc\" in lower-case hex");
	return (hw_done());
}
