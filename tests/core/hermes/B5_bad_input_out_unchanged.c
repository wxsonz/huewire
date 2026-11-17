/* B5: a NULL schemes or cfg, a count other than 1 or 2, nskins over
** HERMES_SKINS_MAX, a skin's nkeep over HERMES_KEEP_MAX (the first skin or
** a later one), or a skin path (<home>/skins/<skin>.yaml) too long for
** PATH_MAX_LEN, the first skin or a later one: ERR_BAD_INPUT, out
** unchanged. HERMES_SKINS_MAX skins, a nkeep of HERMES_KEEP_MAX and a path
** of PATH_MAX_LEN - 1 still fit. core/hermes/CONTRACT.md */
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

/* the keep[] of t_hermes_skin holds HERMES_KEEP_MAX keys */
_Static_assert(sizeof(((t_config *)0)->skin[0].keep)
	/ sizeof(((t_config *)0)->skin[0].keep[0]) >= HERMES_KEEP_MAX,
	"keep[] smaller than HERMES_KEEP_MAX");

/* HERMES_SKINS_MAX skins: the first branded, the rest new */
static int	max_config(t_config *cfg, const char **prev)
{
	static char		names[HERMES_SKINS_MAX][16];
	static t_ht_skin	sk[HERMES_SKINS_MAX];
	uint32_t		k;

	for (k = 0; k < HERMES_SKINS_MAX; k++)
	{
		snprintf(names[k], sizeof(names[k]), "max%02u", k);
		sk[k].home = (k % 2) ? "hermes-b" : "hermes-a";
		sk[k].name = names[k];
		sk[k].keep[0] = NULL;
		sk[k].text = NULL;
	}
	sk[0].keep[0] = "ui_accent";
	sk[0].keep[1] = NULL;
	sk[0].text = g_ht_branded;
	return (ht_config(cfg, ACCENT_BLUE, sk, HERMES_SKINS_MAX, prev));
}

/* skin k keeps n keys (none of them in the skin or the palette) */
static void	many_keys(t_config *cfg, uint32_t k, uint32_t n)
{
	uint32_t	j;

	for (j = 0; j < n && j < HERMES_KEEP_MAX; j++)
		snprintf(cfg->skin[k].keep[j], HERMES_KEY_LEN, "kept_%02u", j);
	cfg->skin[k].nkeep = n;
}

static void	limits(const t_schemes *s)
{
	static t_config	cmax;
	static t_config	c2;
	const char		*prev[HERMES_SKINS_MAX];
	uint32_t		over[2] = {HERMES_SKINS_MAX + 1, 0xffffffffu};
	t_target_in		in;
	uint32_t		k;
	int				i;
	char			msg[128];

	if (!max_config(&cmax, prev))
		exit(2);
	in = ht_in(s, &cmax, prev, NULL);
	fits(&in, HERMES_SKINS_MAX, "nskins HERMES_SKINS_MAX");
	for (i = 0; i < 2; i++)
	{
		c2 = cmax;
		c2.nskins = over[i];
		in = ht_in(s, &c2, prev, NULL);
		snprintf(msg, sizeof(msg), "nskins %u (HERMES_SKINS_MAX %u)",
			over[i], HERMES_SKINS_MAX);
		bad(&in, msg);
	}
	for (k = 0; k < HERMES_SKINS_MAX; k += HERMES_SKINS_MAX - 1)
	{
		c2 = cmax;
		many_keys(&c2, k, HERMES_KEEP_MAX);
		in = ht_in(s, &c2, prev, NULL);
		snprintf(msg, sizeof(msg), "skin %u's nkeep HERMES_KEEP_MAX", k);
		fits(&in, HERMES_SKINS_MAX, msg);
		c2 = cmax;
		many_keys(&c2, k, HERMES_KEEP_MAX + 1);
		in = ht_in(s, &c2, prev, NULL);
		snprintf(msg, sizeof(msg), "skin %u's nkeep HERMES_KEEP_MAX + 1", k);
		bad(&in, msg);
		c2 = cmax;
		many_keys(&c2, k, 0xffffffffu);
		in = ht_in(s, &c2, prev, NULL);
		snprintf(msg, sizeof(msg), "skin %u's nkeep 0xffffffff", k);
		bad(&in, msg);
	}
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
	limits(&s);
	return (hw_done());
}
