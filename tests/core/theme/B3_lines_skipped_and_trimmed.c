/* B3: lines are trimmed; empty, '#', no '=', unknown keys and refused
** values are skipped; the value's '"' are dropped; lines end where
** Python's splitlines ends them (ASCII); strip trims ASCII whitespace. */
#include "theme_test.h"

static void	trimmed(void)
{
	t_raw	raw;

	HW_CHECK(tt_parse("   background   =   #123456   \n"
		"\t foreground=#abcdef\t\n"
		"cursor-color\t=\t#0f0f0f\n", &raw) == ERR_OK, "trim: not ERR_OK");
	TT_SLOT(&raw, SLOT_BG, 0x123456, "spaces around key and value");
	TT_SLOT(&raw, SLOT_FG, 0xabcdef, "tabs, no spaces around '='");
	TT_SLOT(&raw, SLOT_CURSOR, 0x0f0f0f, "tabs around '='");
	HW_CHECK(tt_count_set(&raw) == 3, "trim: something else set");
}

static void	skipped(void)
{
	t_raw	raw;

	HW_CHECK(tt_parse("\n"
		"   \n"
		"# background = #ffffff\n"
		"  # foreground = #ffffff\n"
		"background #ffffff\n"
		"palette\n"
		"=\n"
		"= #ffffff\n"
		"backgrounds = #ffffff\n"
		"Background = #ffffff\n"
		"font-family = #ffffff\n"
		"cursor-color = cell-foreground\n"
		"cursor-text = cell-background\n"
		"selection-background = red\n"
		"selection-foreground = #12345\n"
		"foreground = #1234567\n"
		"foreground = #gggggg\n"
		"foreground =\n"
		"palette = 1\n"
		"palette = 1=\n"
		"palette = 1=cell-foreground\n"
		"palette = x=#ffffff\n"
		"palette = -1=#ffffff\n"
		"palette = +1=#ffffff\n"
		"palette = =#ffffff\n", &raw) == ERR_OK, "skipped: not ERR_OK");
	HW_CHECK(tt_count_set(&raw) == 0, "a line that must be skipped set something");
	HW_CHECK(tt_kept_name(&raw), "skipped: name or source changed");
}

static void	quotes_and_short(void)
{
	t_raw	raw;

	HW_CHECK(tt_parse("background = \"#102030\"\n"
		"foreground = \"#405060\n"
		"cursor-color = #708090\"\n"
		"cursor-text = #abc\n"
		"selection-background = ABCDEF\n"
		"palette = 4=\"#0a0b0c\"\n", &raw) == ERR_OK, "quotes: not ERR_OK");
	TT_SLOT(&raw, SLOT_BG, 0x102030, "surrounding '\"' dropped");
	TT_SLOT(&raw, SLOT_FG, 0x405060, "a leading '\"' dropped");
	TT_SLOT(&raw, SLOT_CURSOR, 0x708090, "a trailing '\"' dropped");
	TT_SLOT(&raw, SLOT_CURSOR_TEXT, 0xaabbcc, "#abc as colour_parse reads it");
	TT_SLOT(&raw, SLOT_SEL_BG, 0xabcdef, "no '#', capitals");
	TT_ANSI(&raw, 4, 0x0a0b0c, "palette value in '\"'");
	HW_CHECK(tt_count_set(&raw) == 6, "quotes: something else set");
}

/* every ASCII line end splitlines knows; no '\n' at the very end */
static void	line_ends(void)
{
	static const char	text[] = "background = #000001\r\n"
		"foreground = #000002\r"
		"cursor-color = #000003\v"
		"cursor-text = #000004\f"
		"selection-background = #000005\x1c"
		"selection-foreground = #000006\x1d"
		"palette = 0=#000007\x1e"
		"palette = 1=#000008\n"
		"palette = 2=#000009";
	t_raw				raw;

	HW_CHECK(tt_parse(text, &raw) == ERR_OK, "line ends: not ERR_OK");
	TT_SLOT(&raw, SLOT_BG, 0x000001, "\\r\\n ends a line");
	TT_SLOT(&raw, SLOT_FG, 0x000002, "\\r ends a line");
	TT_SLOT(&raw, SLOT_CURSOR, 0x000003, "\\v ends a line");
	TT_SLOT(&raw, SLOT_CURSOR_TEXT, 0x000004, "\\f ends a line");
	TT_SLOT(&raw, SLOT_SEL_BG, 0x000005, "0x1c ends a line");
	TT_SLOT(&raw, SLOT_SEL_FG, 0x000006, "0x1d ends a line");
	TT_ANSI(&raw, 0, 0x000007, "0x1e ends a line");
	TT_ANSI(&raw, 1, 0x000008, "\\n ends a line");
	TT_ANSI(&raw, 2, 0x000009, "the last line needs no line end");
	HW_CHECK(tt_count_set(&raw) == 9, "line ends: something else set");
}

/* a "# comment" after a line end that is not '\n' is still a comment */
static void	comment_after_cr(void)
{
	t_raw	raw;

	HW_CHECK(tt_parse("background = #111111\r# background = #222222\r",
		&raw) == ERR_OK, "comment after \\r: not ERR_OK");
	TT_SLOT(&raw, SLOT_BG, 0x111111, "a comment after \\r is skipped");
	HW_CHECK(tt_count_set(&raw) == 1, "comment after \\r: something else set");
}

/* the text ends at len: no NUL needed, nothing past it read */
static void	ends_at_len(void)
{
	static const char	text[] = "foreground = #abcdefXX\nbackground = #111111";
	t_raw				raw;
	t_err				rc;

	tt_fresh(&raw);
	rc = theme_parse(text, strlen("foreground = #abcdef"), &raw);
	if (rc == ERR_NOT_BUILT)
		fprintf(stderr, "theme_parse: not built (ERR_NOT_BUILT)\n");
	HW_CHECK(rc == ERR_OK, "ends at len: not ERR_OK");
	TT_SLOT(&raw, SLOT_FG, 0xabcdef, "the value ends at len");
	HW_CHECK(tt_count_set(&raw) == 1, "a byte past len was read");
}

int	main(void)
{
	hw_session_begin();
	trimmed();
	skipped();
	quotes_and_short();
	line_ends();
	comment_after_cr();
	ends_at_len();
	return (hw_done());
}
