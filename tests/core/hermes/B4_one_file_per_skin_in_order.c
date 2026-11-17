/* B4: several skins: one file each, in cfg order (not sorted), each from
** its own prev[] (the file of a skin with no prev is a new skin's); up to
** HERMES_SKINS_MAX; nskins 0: no file, no action, ERR_OK.
** core/hermes/CONTRACT.md */
#include "hermes_test.h"

static const char	g_mine[]
	= "name: zebra\n"
	"description: mine\n"
	"colors:\n"
	"  ui_accent: \"#123456\"\n"
	"\n"
	"branding:\n"
	"  agent_name: \"Zebra\"\n";

static const t_ht_skin	g_skins[HERMES_SKINS_MAX] = {
	{"h-zz", "zebra", {"ui_accent", NULL}, g_mine},
	{"h-aa", "apple", {NULL}, NULL},
	{"h-mm", "mango", {NULL}, NULL},
	{"h-aa", "banana", {NULL}, NULL},
	{"h-zz", "cherry", {NULL}, NULL},
	{"h-bb", "date", {NULL}, NULL},
	{"h-cc", "elder", {NULL}, NULL},
	{"h-aa", "fig", {NULL}, NULL},
};

/* file k starts as a new skin named n does: the tag, a blank, "name: n" */
static int	starts_new(const t_render *out, uint32_t k, const char *n)
{
	char	want[256];

	snprintf(want, sizeof(want), HT_TAG "\n\nname: %s\n", n);
	return (out->file[k].len >= strlen(want)
		&& memcmp(render_data(out, k), want, strlen(want)) == 0);
}

static void	check(const t_schemes *s, uint32_t n, const char *what)
{
	static t_config	cfg;
	const char		*prev[HERMES_SKINS_MAX];
	t_target_in		in;
	t_render		out;
	char			msg[300];
	uint32_t		k;

	if (!ht_config(&cfg, ACCENT_RED, g_skins, n, prev))
		exit(2);
	in = ht_in(s, &cfg, prev, NULL);
	snprintf(msg, sizeof(msg), "%s, %u skins", what, n);
	if (ht_render(&in, &out, msg) != ERR_OK || !ht_layout(&out, &cfg, msg))
	{
		HW_CHECK(0, msg);
		return ;
	}
	for (k = 1; k < n; k++)
	{
		snprintf(msg, sizeof(msg), "%s, %u skins: file %u is not a new skin "
			"named %s", what, n, k, g_skins[k].name);
		HW_CHECK(starts_new(&out, k, g_skins[k].name), msg);
	}
	snprintf(msg, sizeof(msg), "%s, %u skins: file 0 lost its branding",
		what, n);
	HW_CHECK(strstr(render_data(&out, 0), "\n  agent_name: \"Zebra\"\n")
		!= NULL, msg);
	snprintf(msg, sizeof(msg), "%s, %u skins: file 0 lost its kept accent",
		what, n);
	HW_CHECK(strstr(render_data(&out, 0), "\n  ui_accent: \"#123456\"\n")
		!= NULL, msg);
}

int	main(void)
{
	static t_schemes	s;
	static t_schemes	p;
	static t_config		cfg;
	t_target_in			in;
	t_render			out;
	t_err				e;
	char				msg[200];
	uint32_t			n;

	hw_session_begin();
	ht_load_themes();
	if (!ht_single(g_ht_theme[0], ACCENT_RED, &s)
		|| !ht_pair(g_ht_theme[1 % g_ht_nthemes], g_ht_theme[0], ACCENT_RED,
			&p))
		return (2);
	for (n = 1; n <= HERMES_SKINS_MAX; n++)
	{
		check(&s, n, "one scheme");
		check(&p, n, "a pair");
	}
	memset(&cfg, 0, sizeof(cfg));
	cfg.accent = ACCENT_RED;
	in = ht_in(&s, &cfg, NULL, NULL);
	out = render_init(g_ht_buf, sizeof(g_ht_buf));
	e = hermes_render(&in, &out);
	snprintf(msg, sizeof(msg), "nskins 0: %s, %u files, %u actions, open %d;"
		" want ERR_OK, 0, 0, 0", ht_err(e), out.nfiles, out.nactions,
		out.open);
	HW_CHECK(e == ERR_OK && out.nfiles == 0 && out.nactions == 0
		&& !out.open && out.err == ERR_OK, msg);
	return (hw_done());
}
