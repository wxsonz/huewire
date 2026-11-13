/* B4: empty text gives ERR_OK and nothing set; a NUL byte inside the text,
** or len over 1 MiB, gives ERR_BAD_INPUT and out unchanged. */
#include "theme_test.h"

#define MIB (1024 * 1024)

static char	g_big[MIB + 2];

/* out holds this before each call, so "unchanged" can be checked */
static void	filled(t_raw *raw)
{
	memset(raw, 0x5a, sizeof(*raw));
	snprintf(raw->name, sizeof(raw->name), "keep-name");
	snprintf(raw->source, sizeof(raw->source), "keep-source");
}

static t_err	call(const char *text, size_t len, t_raw *raw)
{
	t_err	rc;

	rc = theme_parse(text, len, raw);
	if (rc == ERR_NOT_BUILT)
		fprintf(stderr, "theme_parse: not built (ERR_NOT_BUILT)\n");
	return (rc);
}

static void	empty(void)
{
	t_raw	raw;

	tt_fresh(&raw);
	HW_CHECK(call("", 0, &raw) == ERR_OK, "empty text: not ERR_OK");
	HW_CHECK(tt_count_set(&raw) == 0, "empty text: something set");
	HW_CHECK(tt_kept_name(&raw), "empty text: name or source changed");
	tt_fresh(&raw);
	HW_CHECK(call("background = #ffffff", 0, &raw) == ERR_OK,
		"len 0: not ERR_OK");
	HW_CHECK(tt_count_set(&raw) == 0, "len 0: a byte was read");
	HW_CHECK(tt_parse("\n\n  \n# only a comment\n", &raw) == ERR_OK,
		"blank text: not ERR_OK");
	HW_CHECK(tt_count_set(&raw) == 0, "blank text: something set");
}

static void	bad(const char *text, size_t len, const char *msg)
{
	t_raw	raw;
	t_raw	before;

	filled(&raw);
	before = raw;
	HW_CHECK(call(text, len, &raw) == ERR_BAD_INPUT, msg);
	HW_CHECK(memcmp(&raw, &before, sizeof(raw)) == 0, msg);
}

static void	nul_inside(void)
{
	static const char	mid[] = "background = #111111\n\0foreground = #222222\n";
	static const char	first[] = "\0background = #111111\n";
	static const char	last[] = "background = #111111\n\0";
	static const char	in_value[] = "background = #11\0" "1111\n";

	bad(mid, sizeof(mid) - 1, "NUL between lines: ERR_BAD_INPUT, out unchanged");
	bad(first, sizeof(first) - 1, "NUL first: ERR_BAD_INPUT, out unchanged");
	bad(last, sizeof(last) - 1, "NUL last: ERR_BAD_INPUT, out unchanged");
	bad(in_value, sizeof(in_value) - 1, "NUL in a value: ERR_BAD_INPUT, out unchanged");
}

static void	size_limit(void)
{
	t_raw	raw;
	t_err	rc;

	memset(g_big, '\n', sizeof(g_big));
	memcpy(g_big, "background = #123456\n", 21);
	bad(g_big, MIB + 1, "len 1 MiB + 1: ERR_BAD_INPUT, out unchanged");
	bad(g_big, (size_t)-1, "len SIZE_MAX: ERR_BAD_INPUT, out unchanged");
	tt_fresh(&raw);
	rc = call(g_big, MIB, &raw);
	HW_CHECK(rc == ERR_OK, "len exactly 1 MiB: not ERR_OK");
	TT_SLOT(&raw, SLOT_BG, 0x123456, "len exactly 1 MiB: parsed");
	HW_CHECK(tt_count_set(&raw) == 1, "len exactly 1 MiB: something else set");
}

int	main(void)
{
	hw_session_begin();
	empty();
	nul_inside();
	size_limit();
	return (hw_done());
}
