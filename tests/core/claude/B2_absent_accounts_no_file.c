/* B2: accounts whose exists is false get no file (the others keep config
** order); none existing, or none at all, gives no file and ERR_OK.
** core/claude/CONTRACT.md */
#include "claude_test.h"

static void	none(const t_schemes *s, int n, const char *what)
{
	static t_config	cfg;
	t_accent		colour[ACCENT_COUNT] = {ACCENT_RED, ACCENT_GREEN,
		ACCENT_YELLOW, ACCENT_BLUE, ACCENT_MAGENTA, ACCENT_CYAN};
	bool			made[ACCENT_COUNT] = {false};
	t_target_in		in;
	t_render		out;
	t_err			e;

	ct_config(&cfg, ACCENT_BLUE, SIDE_DARK, n, colour, made);
	in = ct_in(s, &cfg);
	out = render_init(g_ct_buf, sizeof(g_ct_buf));
	e = claude_render(&in, &out);
	if (e != ERR_OK)
		fprintf(stderr, "%s: claude_render returns %s\n", what, ct_err(e));
	HW_CHECK(e == ERR_OK, what);
	HW_CHECK(out.err == ERR_OK, what);
	HW_CHECK(out.nfiles == 0, what);
	HW_CHECK(out.nactions == 0, what);
	HW_CHECK(!out.open, what);
}

int	main(void)
{
	static t_schemes	s;
	static t_config		cfg;
	t_accent			colour[5] = {ACCENT_CYAN, ACCENT_RED, ACCENT_GREEN,
		ACCENT_MAGENTA, ACCENT_YELLOW};
	bool				made[5] = {false, true, false, true, false};
	t_target_in			in;
	t_render			out;
	t_err				e;
	char				want[CT_PATH];

	hw_session_begin();
	ct_load_themes();
	if (!ct_single(g_ct_theme[0], ACCENT_BLUE, &s))
		return (1);
	ct_config(&cfg, ACCENT_BLUE, SIDE_DARK, 5, colour, made);
	in = ct_in(&s, &cfg);
	out = render_init(g_ct_buf, sizeof(g_ct_buf));
	e = claude_render(&in, &out);
	if (e != ERR_OK)
		fprintf(stderr, "claude_render returns %s, want ERR_OK\n", ct_err(e));
	HW_CHECK(e == ERR_OK, "two of five accounts exist: ERR_OK");
	HW_CHECK(out.nfiles == 2, "two of five accounts exist: two files");
	HW_CHECK(out.nactions == 0, "no action");
	if (out.nfiles == 2)
	{
		snprintf(want, sizeof(want), "%s/themes/huewire.json",
			cfg.account[1].dir);
		HW_CHECK(strcmp(render_path(&out, 0), want) == 0,
			"file 0 is account 1's");
		snprintf(want, sizeof(want), "%s/themes/huewire.json",
			cfg.account[3].dir);
		HW_CHECK(strcmp(render_path(&out, 1), want) == 0,
			"file 1 is account 3's");
	}
	none(&s, 3, "three accounts, none exists");
	none(&s, 0, "no accounts");
	if (ct_pair(g_ct_theme[0], g_ct_theme[1], ACCENT_BLUE, &s))
		none(&s, 2, "a pair, two accounts, none exists");
	return (hw_done());
}
