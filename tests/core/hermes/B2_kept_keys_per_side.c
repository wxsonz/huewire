/* B2: a kept key keeps the skin's own value for each side: from
** <side>_colors, else from colors for the dark side; a kept key the skin
** doesn't have takes the palette's value; a key not kept takes the
** palette's. For a dark theme, a light one and a pair.
** core/hermes/CONTRACT.md */
#include "hermes_test.h"

static const char	g_sides[]
	= "name: sides\n"
	"colors:\n"
	"  ui_accent: \"#111111\"\n"
	"  prompt: \"#121212\"\n"
	"  background: \"#131313\"\n"
	"dark_colors:\n"
	"  ui_accent: \"#222222\"\n"
	"  banner_title: \"#232323\"\n"
	"  background: \"#242424\"\n"
	"light_colors:\n"
	"  ui_accent: \"#333333\"\n"
	"  ui_ok: \"#343434\"\n"
	"  background: \"#353535\"\n";

static const char	g_only[]
	= "name: only\n"
	"colors:\n"
	"  ui_accent: \"#444444\"\n"
	"  shell_dollar: \"#454545\"\n"
	"  background: \"#464646\"\n";

static const t_ht_skin	g_skins[3] = {
	{"hermes-a", "sides",
		{"ui_accent", "banner_title", "ui_ok", "prompt", "not_there", NULL},
		g_sides},
	{"hermes-a", "only", {"ui_accent", "shell_dollar", "banner_dim", NULL},
		g_only},
	{"hermes-b", "plain", {NULL}, NULL},
};

static t_render	g_out;
static char		g_label[600];

/* skin k's block `block`: key is want, or (want NULL) the palette's value,
** read from the plain skin (file 2) */
static void	is(uint32_t k, const char *block, const char *key,
		const char *want)
{
	char	got[64];
	char	pal[64];
	char	msg[900];

	if (want == NULL)
	{
		if (!ht_value(render_data(&g_out, 2), g_out.file[2].len, block, key,
				pal, sizeof(pal)))
		{
			snprintf(msg, sizeof(msg), "%s: the plain skin's %s has no %s",
				g_label, block, key);
			HW_CHECK(0, msg);
			return ;
		}
		want = pal;
	}
	if (!ht_value(render_data(&g_out, k), g_out.file[k].len, block, key,
			got, sizeof(got)))
		snprintf(got, sizeof(got), "(none)");
	snprintf(msg, sizeof(msg), "%s: %s's %s.%s is %s, want %s", g_label,
		g_skins[k].name, block, key, got, want);
	HW_CHECK(strcmp(got, want) == 0, msg);
}

static void	absent(uint32_t k, const char *block, const char *key)
{
	char	got[64];
	char	msg[900];

	snprintf(msg, sizeof(msg), "%s: %s's %s has %s, which is no skin key",
		g_label, g_skins[k].name, block, key);
	HW_CHECK(!ht_value(render_data(&g_out, k), g_out.file[k].len, block, key,
			got, sizeof(got)), msg);
}

/* the expectations of one side for both skins; base: also for colors */
static void	side(const char *block, int dark)
{
	is(0, block, "ui_accent", dark ? "#222222" : "#333333");
	is(0, block, "banner_title", dark ? "#232323" : NULL);
	is(0, block, "ui_ok", dark ? NULL : "#343434");
	is(0, block, "prompt", NULL);
	is(0, block, "background", NULL);
	absent(0, block, "not_there");
	is(1, block, "ui_accent", dark ? "#444444" : NULL);
	is(1, block, "shell_dollar", dark ? "#454545" : NULL);
	is(1, block, "banner_dim", NULL);
	is(1, block, "background", NULL);
}

static void	run(const t_schemes *s, const char *what, int base_dark)
{
	static t_config	cfg;
	const char		*prev[HERMES_SKINS_MAX];
	t_target_in		in;

	snprintf(g_label, sizeof(g_label), "%s", what);
	if (!ht_config(&cfg, ACCENT_BLUE, g_skins, 3, prev))
		exit(2);
	in = ht_in(s, &cfg, prev, NULL);
	if (ht_render(&in, &g_out, g_label) != ERR_OK
		|| !ht_layout(&g_out, &cfg, g_label))
	{
		HW_CHECK(0, g_label);
		return ;
	}
	side("dark_colors", 1);
	side("light_colors", 0);
	snprintf(g_label, sizeof(g_label), "%s, colors (the %s side)", what,
		base_dark ? "dark" : "light");
	side("colors", base_dark);
}

int	main(void)
{
	static t_schemes	s;
	const char			*dark;
	const char			*light;
	char				what[600];

	hw_session_begin();
	ht_load_themes();
	dark = ht_find(1, 0);
	light = ht_find(0, 0);
	if (dark == NULL || light == NULL)
	{
		fprintf(stderr, "no dark or no light theme in $HW_THEMES\n");
		return (2);
	}
	snprintf(what, sizeof(what), "dark theme %s", dark);
	if (!ht_single(dark, ACCENT_BLUE, &s))
		return (2);
	run(&s, what, 1);
	snprintf(what, sizeof(what), "light theme %s", light);
	if (!ht_single(light, ACCENT_BLUE, &s))
		return (2);
	run(&s, what, 0);
	snprintf(what, sizeof(what), "pair light:%s,dark:%s", light, dark);
	if (!ht_pair(light, dark, ACCENT_BLUE, &s))
		return (2);
	run(&s, what, 1);
	return (hw_done());
}
