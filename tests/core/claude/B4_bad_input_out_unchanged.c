/* B4: a NULL schemes or cfg, a count other than 1 or 2, or an account path
** too long for PATH_MAX_LEN: ERR_BAD_INPUT, out unchanged.
** core/claude/CONTRACT.md */
#include "claude_test.h"

static char	g_snap_buf[4096];

static void	bad(const t_target_in *in, const char *what)
{
	t_render	out;
	t_render	snap;
	t_err		e;
	char		msg[256];

	memset(g_ct_buf, 'x', sizeof(g_snap_buf));
	out = render_init(g_ct_buf, sizeof(g_snap_buf));
	memcpy(&snap, &out, sizeof(out));
	memcpy(g_snap_buf, g_ct_buf, sizeof(g_snap_buf));
	e = claude_render(in, &out);
	snprintf(msg, sizeof(msg), "%s: returns %s, want ERR_BAD_INPUT", what,
		ct_err(e));
	HW_CHECK(e == ERR_BAD_INPUT, msg);
	snprintf(msg, sizeof(msg), "%s: out changed", what);
	HW_CHECK(memcmp(&snap, &out, sizeof(out)) == 0, msg);
	HW_CHECK(memcmp(g_snap_buf, g_ct_buf, sizeof(g_snap_buf)) == 0, msg);
}

/* account 0's dir made so its file path is len characters long */
static void	long_dir(t_config *cfg, size_t len)
{
	static const char	*tail = "/themes/huewire.json";
	size_t				n;

	n = len - strlen(tail);
	memset(cfg->account[0].dir, 0, PATH_MAX_LEN);
	cfg->account[0].dir[0] = '/';
	memset(cfg->account[0].dir + 1, 'd', n - 1);
	cfg->account[0].exists = true;
}

int	main(void)
{
	static t_schemes	s;
	static t_schemes	s2;
	static t_config		cfg;
	static t_config		c2;
	t_accent			colour[2] = {ACCENT_RED, ACCENT_BLUE};
	bool				made[2] = {true, true};
	t_target_in			in;
	t_render			out;
	t_err				e;
	uint32_t			counts[3] = {0, 3, 0xffffffffu};
	int					i;
	char				msg[128];

	hw_session_begin();
	ct_load_themes();
	if (!ct_single(g_ct_theme[0], ACCENT_BLUE, &s))
		return (1);
	ct_config(&cfg, ACCENT_BLUE, SIDE_DARK, 2, colour, made);
	in = ct_in(NULL, &cfg);
	bad(&in, "NULL schemes");
	in = ct_in(&s, NULL);
	bad(&in, "NULL cfg");
	for (i = 0; i < 3; i++)
	{
		s2 = s;
		s2.count = counts[i];
		in = ct_in(&s2, &cfg);
		snprintf(msg, sizeof(msg), "count %u", counts[i]);
		bad(&in, msg);
	}
	c2 = cfg;
	memset(c2.account[0].dir, 'd', PATH_MAX_LEN - 1);
	c2.account[0].dir[0] = '/';
	c2.account[0].dir[PATH_MAX_LEN - 1] = '\0';
	in = ct_in(&s, &c2);
	bad(&in, "an account dir of PATH_MAX_LEN - 1 characters");
	c2 = cfg;
	long_dir(&c2, PATH_MAX_LEN);
	in = ct_in(&s, &c2);
	bad(&in, "an account file path of PATH_MAX_LEN characters");
	c2 = cfg;
	long_dir(&c2, PATH_MAX_LEN - 1);
	in = ct_in(&s, &c2);
	out = render_init(g_ct_buf, sizeof(g_ct_buf));
	e = claude_render(&in, &out);
	snprintf(msg, sizeof(msg), "a file path of PATH_MAX_LEN - 1 characters"
		" fits: %s, want ERR_OK", ct_err(e));
	HW_CHECK(e == ERR_OK && out.nfiles == 2, msg);
	return (hw_done());
}
