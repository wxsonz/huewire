/* B3: one scheme with companion set uses it for the other side (the skin's
** side blocks equal the pair's); with NULL, the derived side (not the
** companion's); a pair ignores companion. colors mirrors the active
** theme's side for one scheme, the dark side for a pair.
** core/hermes/CONTRACT.md */
#include "hermes_test.h"

#define NTRIES 6

static const t_ht_skin	g_skins[2] = {
	{"hermes-a", "fresh", {NULL}, NULL},
	{"hermes-b", "branded", {"ui_accent", "banner_title", NULL},
		g_ht_branded},
};

static char	g_bufs[3][HT_BUF / 4];

/* our render of s (companion c) into buffer b; 1 when ERR_OK, laid out */
static int	render_to(int b, const t_schemes *s, const t_scheme *c,
		t_render *out, const char *label)
{
	static t_config	cfg;
	const char		*prev[HERMES_SKINS_MAX];
	t_target_in		in;
	t_err			e;

	if (!ht_config(&cfg, ACCENT_GREEN, g_skins, 2, prev))
		exit(2);
	in = ht_in(s, &cfg, prev, c);
	*out = render_init(g_bufs[b], sizeof(g_bufs[b]));
	e = hermes_render(&in, out);
	if (e != ERR_OK)
	{
		fprintf(stderr, "%s: hermes_render returns %s, want ERR_OK\n",
			label, ht_err(e));
		return (0);
	}
	return (ht_layout(out, &cfg, label));
}

/* block `name` of file k of a, against block `other` of file k of b:
** same (want 1) or not (want 0) */
static void	blocks(const t_render *a, const char *name, const t_render *b,
		const char *other, int want, const char *label)
{
	const char	*x;
	const char	*y;
	size_t		xl;
	size_t		yl;
	uint32_t	k;
	int			same;
	char		msg[900];

	for (k = 0; k < 2; k++)
	{
		if (!ht_block(render_data(a, k), a->file[k].len, name, &x, &xl)
			|| !ht_block(render_data(b, k), b->file[k].len, other, &y, &yl))
		{
			snprintf(msg, sizeof(msg), "%s: skin %u has no %s or no %s",
				label, k, name, other);
			HW_CHECK(0, msg);
			continue ;
		}
		same = xl == yl && memcmp(x, y, xl) == 0;
		snprintf(msg, sizeof(msg), "%s: skin %u: %s %s %s, want %s", label,
			k, name, same ? "equals" : "differs from", other,
			want ? "equal" : "different");
		HW_CHECK(same == want, msg);
	}
}

/* one theme (dark or light), its companion of the other side */
static void	one(const char *theme, const char *comp, int dark)
{
	static t_schemes	single;
	static t_schemes	pair;
	static t_scheme		c;
	t_render			with;
	t_render			without;
	t_render			p;
	char				label[700];
	const char			*own;
	const char			*other;

	own = dark ? "dark_colors" : "light_colors";
	other = dark ? "light_colors" : "dark_colors";
	if (!ht_single(theme, ACCENT_GREEN, &single)
		|| !ht_scheme(comp, ACCENT_GREEN, &c)
		|| !(dark ? ht_pair(comp, theme, ACCENT_GREEN, &pair)
			: ht_pair(theme, comp, ACCENT_GREEN, &pair)))
		exit(2);
	snprintf(label, sizeof(label), "%s %s, companion %s",
		dark ? "dark" : "light", theme, comp);
	if (!render_to(0, &single, &c, &with, label)
		|| !render_to(1, &single, NULL, &without, label)
		|| !render_to(2, &pair, NULL, &p, label))
	{
		HW_CHECK(0, label);
		return ;
	}
	blocks(&with, "light_colors", &p, "light_colors", 1, label);
	blocks(&with, "dark_colors", &p, "dark_colors", 1, label);
	blocks(&with, "colors", &with, own, 1, label);
	blocks(&with, "colors", &with, other, 0, label);
	snprintf(label, sizeof(label), "%s %s, companion NULL",
		dark ? "dark" : "light", theme);
	blocks(&without, own, &p, own, 1, label);
	blocks(&without, other, &p, other, 0, label);
	blocks(&without, "colors", &without, own, 1, label);
	snprintf(label, sizeof(label), "pair light:%s,dark:%s",
		dark ? comp : theme, dark ? theme : comp);
	blocks(&p, "colors", &p, "dark_colors", 1, label);
	if (!render_to(1, &pair, &c, &without, label))
	{
		HW_CHECK(0, label);
		return ;
	}
	snprintf(label, sizeof(label), "pair light:%s,dark:%s with companion %s",
		dark ? comp : theme, dark ? theme : comp, comp);
	blocks(&without, "colors", &p, "colors", 1, label);
	blocks(&without, "light_colors", &p, "light_colors", 1, label);
	blocks(&without, "dark_colors", &p, "dark_colors", 1, label);
}

int	main(void)
{
	const char	*dark;
	const char	*light;
	int			i;

	hw_session_begin();
	ht_load_themes();
	for (i = 0; i < NTRIES; i++)
	{
		dark = ht_find(1, i * 131);
		light = ht_find(0, i * 197 + 7);
		if (dark == NULL || light == NULL)
		{
			fprintf(stderr, "no dark or no light theme in $HW_THEMES\n");
			return (2);
		}
		one(dark, light, 1);
		one(light, dark, 0);
	}
	return (hw_done());
}
