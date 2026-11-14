/* B3: when out is too small (every size short of what the render needs,
** and 0): ERR_NO_SPACE, and no file is left open. core/claude/CONTRACT.md */
#include "claude_test.h"

static char	g_small[CT_BUF];

int	main(void)
{
	static t_schemes	s;
	static t_config		cfg;
	t_accent			colour[ACCENT_COUNT] = {ACCENT_RED, ACCENT_GREEN,
		ACCENT_YELLOW, ACCENT_BLUE, ACCENT_MAGENTA, ACCENT_CYAN};
	bool				made[ACCENT_COUNT] = {true, true, true, true, true,
		true};
	t_target_in			in;
	t_render			out;
	t_err				e;
	size_t				need;
	size_t				cap;
	char				msg[128];
	int					bad;

	hw_session_begin();
	ct_load_themes();
	if (!ct_single(g_ct_theme[0], ACCENT_BLUE, &s))
		return (1);
	ct_config(&cfg, ACCENT_BLUE, SIDE_DARK, ACCENT_COUNT, colour, made);
	in = ct_in(&s, &cfg);
	out = render_init(g_ct_buf, sizeof(g_ct_buf));
	e = claude_render(&in, &out);
	if (e != ERR_OK || out.nfiles != ACCENT_COUNT)
	{
		fprintf(stderr, "the full render: %s, %u files; want ERR_OK, %d\n",
			ct_err(e), out.nfiles, ACCENT_COUNT);
		HW_CHECK(0, "the full render works");
		return (hw_done());
	}
	need = out.text.len;
	bad = 0;
	for (cap = 0; cap <= need && bad < CT_MAX_FAILS; cap++)
	{
		out = render_init(g_small, cap);
		e = claude_render(&in, &out);
		if (e != ERR_NO_SPACE || out.err != ERR_NO_SPACE || out.open)
		{
			snprintf(msg, sizeof(msg), "cap %zu of %zu: %s, err %s, open %d",
				cap, need, ct_err(e), ct_err(out.err), out.open);
			HW_CHECK(0, msg);
			bad++;
		}
	}
	return (hw_done());
}
