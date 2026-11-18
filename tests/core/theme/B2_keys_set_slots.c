/* B2: the six keys set the six slots; palette = N=#rrggbb sets ansi[N] for
** N 0-15 (leading zeros allowed), N over 15 is ignored; a later line wins. */
#include "theme_test.h"

static const char	*g_slot_name[SLOT_COUNT] = {
	"background", "foreground", "cursor-color", "cursor-text",
	"selection-background", "selection-foreground"
};

static void	six_keys(void)
{
	t_raw	raw;
	t_err	rc;

	rc = tt_parse("background = #010203\n"
		"foreground = #040506\n"
		"cursor-color = #070809\n"
		"cursor-text = #0a0b0c\n"
		"selection-background = #0d0e0f\n"
		"selection-foreground = #102030\n", &raw);
	HW_CHECK(rc == ERR_OK, "six keys: not ERR_OK");
	TT_SLOT(&raw, SLOT_BG, 0x010203, "background -> SLOT_BG");
	TT_SLOT(&raw, SLOT_FG, 0x040506, "foreground -> SLOT_FG");
	TT_SLOT(&raw, SLOT_CURSOR, 0x070809, "cursor-color -> SLOT_CURSOR");
	TT_SLOT(&raw, SLOT_CURSOR_TEXT, 0x0a0b0c, "cursor-text -> SLOT_CURSOR_TEXT");
	TT_SLOT(&raw, SLOT_SEL_BG, 0x0d0e0f, "selection-background -> SLOT_SEL_BG");
	TT_SLOT(&raw, SLOT_SEL_FG, 0x102030, "selection-foreground -> SLOT_SEL_FG");
	HW_CHECK(tt_count_set(&raw) == SLOT_COUNT, "six keys: something else set");
	HW_CHECK(tt_kept_name(&raw), "six keys: name or source changed");
}

/* each key alone sets its slot and nothing else */
static void	one_key_each(void)
{
	char	text[128];
	t_raw	raw;
	int		s;

	for (s = 0; s < SLOT_COUNT; s++)
	{
		snprintf(text, sizeof(text), "%s = #a1b2c3\n", g_slot_name[s]);
		HW_CHECK(tt_parse(text, &raw) == ERR_OK, g_slot_name[s]);
		TT_SLOT(&raw, s, 0xa1b2c3, g_slot_name[s]);
		HW_CHECK(tt_count_set(&raw) == 1, g_slot_name[s]);
	}
}

static void	palette_all(void)
{
	char	text[1024];
	size_t	n;
	t_raw	raw;
	int		i;
	char	msg[64];

	n = 0;
	for (i = 0; i < ANSI_COUNT; i++)
		n += (size_t)snprintf(text + n, sizeof(text) - n,
			"palette = %d=#%02x%02x%02x\n", i, i, 0x40 + i, 0x80 + i);
	HW_CHECK(tt_parse(text, &raw) == ERR_OK, "palette 0-15: not ERR_OK");
	for (i = 0; i < ANSI_COUNT; i++)
	{
		snprintf(msg, sizeof(msg), "palette %d -> ansi[%d]", i, i);
		TT_ANSI(&raw, i, (unsigned)(i << 16 | (0x40 + i) << 8 | (0x80 + i)), msg);
	}
	HW_CHECK(tt_count_set(&raw) == ANSI_COUNT, "palette 0-15: a slot set");
}

static void	palette_leading_zeros(void)
{
	t_raw	raw;

	HW_CHECK(tt_parse("palette = 07=#112233\n"
		"palette = 0015=#445566\n"
		"palette = 00=#778899\n", &raw) == ERR_OK, "zeros: not ERR_OK");
	TT_ANSI(&raw, 7, 0x112233, "palette = 07 -> ansi[7]");
	TT_ANSI(&raw, 15, 0x445566, "palette = 0015 -> ansi[15]");
	TT_ANSI(&raw, 0, 0x778899, "palette = 00 -> ansi[0]");
	HW_CHECK(tt_count_set(&raw) == 3, "zeros: something else set");
}

/* N over 15 is ignored, however it is written, and breaks nothing else */
static void	palette_over_15(void)
{
	t_raw	raw;

	HW_CHECK(tt_parse("palette = 16=#010101\n"
		"palette = 016=#020202\n"
		"palette = 255=#030303\n"
		"palette = 256=#040404\n"
		"palette = 4294967297=#050505\n"
		"palette = 99999999999999999999999999=#060606\n"
		"palette = 3=#0a0b0c\n", &raw) == ERR_OK, "over 15: not ERR_OK");
	TT_ANSI(&raw, 3, 0x0a0b0c, "over 15: ansi[3] still set");
	HW_CHECK(tt_count_set(&raw) == 1, "N over 15 must be ignored (no wrap)");
	HW_CHECK(tt_kept_name(&raw), "over 15: name or source changed");
}

static void	later_wins(void)
{
	t_raw	raw;

	HW_CHECK(tt_parse("background = #111111\n"
		"palette = 2=#222222\n"
		"background = #333333\n"
		"palette = 02=#444444\n"
		"foreground = #555555\n"
		"foreground = cell-background\n", &raw) == ERR_OK, "later: not ERR_OK");
	TT_SLOT(&raw, SLOT_BG, 0x333333, "a later background wins");
	TT_ANSI(&raw, 2, 0x444444, "a later palette = 02 wins over 2");
	TT_SLOT(&raw, SLOT_FG, 0x555555, "a later refused value keeps the earlier one");
	HW_CHECK(tt_count_set(&raw) == 3, "later: something else set");
}

/* spaces round the inner '=' (and tabs): the number and the colour are each
** trimmed, as gcs does */
static void	palette_spaces_inner_eq(void)
{
	t_raw	raw;

	HW_CHECK(tt_parse("palette = 1 = #ffffff\n"
		"palette =  2\t=\t#010203  \n"
		"palette = 03 =#040506\n"
		"palette = 4= #070809\n"
		"palette = 5 = \"#0a0b0c\"\n"
		"palette = 16 = #111111\n", &raw) == ERR_OK, "inner '=': not ERR_OK");
	TT_ANSI(&raw, 1, 0xffffff, "palette = 1 = #ffffff");
	TT_ANSI(&raw, 2, 0x010203, "tabs round the inner '='");
	TT_ANSI(&raw, 3, 0x040506, "space before the inner '=' only");
	TT_ANSI(&raw, 4, 0x070809, "space after the inner '=' only");
	TT_ANSI(&raw, 5, 0x0a0b0c, "spaces round '=' and a quoted colour");
	HW_CHECK(tt_count_set(&raw) == 5, "inner '=': 16 was not ignored");
}

int	main(void)
{
	hw_session_begin();
	six_keys();
	one_key_each();
	palette_all();
	palette_leading_zeros();
	palette_over_15();
	palette_spaces_inner_eq();
	later_wins();
	return (hw_done());
}
