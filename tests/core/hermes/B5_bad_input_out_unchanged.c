/* B5: a NULL schemes or cfg, a count other than 1 or 2, or a skin path
** (<home>/skins/<skin>.yaml) too long for PATH_MAX_LEN, the first skin or a
** later one: ERR_BAD_INPUT, out unchanged. A path of PATH_MAX_LEN - 1
** still fits. core/hermes/CONTRACT.md */
#include "hermes_test.h"

#define SNAP (1 << 20)

static char	g_snap_buf[SNAP];

static void	bad(const t_target_in *in, const char *what)
{
	t_render	out;
	t_render	snap;
	t_err		e;
	char		msg[256];

	memset(g_ht_buf, 'x', SNAP);
	out = render_init(g_ht_buf, SNAP);
	memcpy(&snap, &out, sizeof(out));
	memcpy(g_snap_buf, g_ht_buf, SNAP);
	e = hermes_render(in, &out);
	snprintf(msg, sizeof(msg), "%s: returns %s, want ERR_BAD_INPUT", what,
		ht_err(e));
	HW_CHECK(e == ERR_BAD_INPUT, msg);
	snprintf(msg, sizeof(msg), "%s: out changed", what);
	HW_CHECK(memcmp(&snap, &out, sizeof(out)) == 0, msg);
	HW_CHECK(memcmp(g_snap_buf, g_ht_buf, SNAP) == 0, msg);
}

static void	fits(const t_target_in *in, uint32_t n, const char *what)
{
	t_render	out;
	t_err		e;
	char		msg[256];

	out = render_init(g_ht_buf, sizeof(g_ht_buf));
	e = hermes_render(in, &out);
	snprintf(msg, sizeof(msg), "%s fits: %s, %u files; want ERR_OK, %u",
		what, ht_err(e), out.nfiles, n);
	HW_CHECK(e == ERR_OK && out.nfiles == n, msg);
}

/* skin k's home: an absolute folder whose skin path is len characters */
static void	long_home(t_config *cfg, uint32_t k, size_t len)
{
	size_t	n;

	n = len - strlen("/skins/") - strlen(cfg->skin[k].skin)
		- strlen(".yaml");
	memset(cfg->skin[k].home, 0, PATH_MAX_LEN);
	cfg->skin[k].home[0] = '/';
	memset(cfg->skin[k].home + 1, 'd', n - 1);
}

int	main(void)
{
	static t_schemes	s;
	static t_schemes	s2;
	static t_config		cfg;
	static t_config		c2;
	const char			*prev[HERMES_SKINS_MAX];
	t_target_in			in;
	uint32_t			counts[3] = {0, 3, 0xffffffffu};
	uint32_t			k;
	int					i;
	char				msg[128];

	hw_session_begin();
	ht_load_themes();
	if (!ht_single(g_ht_theme[0], ACCENT_BLUE, &s)
		|| !ht_config(&cfg, ACCENT_BLUE, g_ht_b1, 4, prev))
		return (2);
	in = ht_in(NULL, &cfg, prev, NULL);
	bad(&in, "NULL schemes");
	in = ht_in(&s, NULL, prev, NULL);
	bad(&in, "NULL cfg");
	for (i = 0; i < 3; i++)
	{
		s2 = s;
		s2.count = counts[i];
		in = ht_in(&s2, &cfg, prev, NULL);
		snprintf(msg, sizeof(msg), "count %u", counts[i]);
		bad(&in, msg);
	}
	for (k = 0; k < 4; k += 3)
	{
		c2 = cfg;
		long_home(&c2, k, PATH_MAX_LEN);
		in = ht_in(&s, &c2, NULL, NULL);
		snprintf(msg, sizeof(msg), "skin %u's path of PATH_MAX_LEN characters",
			k);
		bad(&in, msg);
		c2 = cfg;
		long_home(&c2, k, PATH_MAX_LEN - 1);
		in = ht_in(&s, &c2, NULL, NULL);
		snprintf(msg, sizeof(msg), "skin %u's path of PATH_MAX_LEN - 1 "
			"characters", k);
		fits(&in, 4, msg);
	}
	return (hw_done());
}
