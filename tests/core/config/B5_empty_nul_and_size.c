/* B5: empty text gives the defaults and ERR_OK; a NUL byte or more than
** 1 MiB is ERR_BAD_INPUT (out then holds the defaults).
** core/config/CONTRACT.md */
#include "config_test.h"

#define MIB (1024 * 1024)

static char	g_big[MIB + 2];

static t_err	parse_n(const char *s, size_t n, t_config *out)
{
	memset(out, 0xab, sizeof(*out));
	g_err = text_init(g_errbuf, sizeof(g_errbuf));
	return (config_parse(s, n, out, &g_err));
}

/* n bytes: accent = "red", then comment lines, the last one ending at n */
static void	fill(size_t n)
{
	size_t	i;
	size_t	head;

	head = strlen("accent = \"red\"\n");
	memcpy(g_big, "accent = \"red\"\n", head);
	for (i = head; i < n; i++)
		g_big[i] = ((i - head) % 64 == 0) ? '#' : 'x';
	for (i = head + 63; i < n; i += 64)
		g_big[i] = '\n';
	g_big[n - 1] = '\n';
	g_big[n] = '\0';
}

int	main(void)
{
	t_config	c;
	t_err		e;

	hw_session_begin();
	e = parse_n("", 0, &c);
	HW_CHECK(e == ERR_OK, "empty text is ERR_OK");
	HW_CHECK(cfg_is_defaults(&c), "empty text gives the defaults");
	e = parse_n("accent = \"red\"", 0, &c);
	HW_CHECK(e == ERR_OK && cfg_is_defaults(&c),
		"len 0 reads nothing of the text");
	HW_CHECK(cfg_ok("\n\n  \n\t\n", &c, "blank lines")
		&& cfg_is_defaults(&c), "blank lines give the defaults");
	/* len, not the NUL, ends the text */
	e = parse_n("accent = \"red\"\naccent = \"green\"\n", 15, &c);
	HW_CHECK(e == ERR_OK && c.accent == ACCENT_RED,
		"only len bytes are read");
	/* a NUL byte inside len */
	e = parse_n("accent = \"red\"\n\0", 16, &c);
	HW_CHECK(e == ERR_BAD_INPUT, "a NUL after the last line is bad");
	HW_CHECK(cfg_is_defaults(&c), "after a NUL: defaults");
	e = parse_n("x = \"a\0b\"\n", 10, &c);
	HW_CHECK(e == ERR_BAD_INPUT, "a NUL in a string is bad");
	e = parse_n("# a\0comment\n", 12, &c);
	HW_CHECK(e == ERR_BAD_INPUT, "a NUL in a comment is bad");
	HW_CHECK(cfg_is_defaults(&c), "after a NUL: defaults");
	/* size: 1 MiB is fine, one byte more is not */
	fill(MIB);
	e = parse_n(g_big, MIB, &c);
	HW_CHECK(e == ERR_OK && c.accent == ACCENT_RED, "exactly 1 MiB parses");
	fill(MIB + 1);
	e = parse_n(g_big, MIB + 1, &c);
	HW_CHECK(e == ERR_BAD_INPUT, "1 MiB + 1 byte is ERR_BAD_INPUT");
	HW_CHECK(cfg_is_defaults(&c), "over 1 MiB: defaults");
	return (hw_done());
}
