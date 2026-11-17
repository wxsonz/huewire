/* B3: one scheme with companion set (built from a real theme): each skin
** equals gcs's render with hermes_<other side>_theme naming that theme;
** dark themes with light companions and light with dark, every accent,
** from the four prior skins. core/hermes/CONTRACT.md */
#include "hermes_test.h"

#define NTRIES 24

int	main(void)
{
	static t_schemes	s;
	static t_scheme		c;
	static t_config		cfg;
	const char			*prev[HERMES_SKINS_MAX];
	t_target_in			in;
	char				label[700];
	const char			*theme;
	const char			*comp;
	t_accent			accent;
	int					dark;
	int					i;
	int					fails;

	hw_session_begin();
	ht_need_gcs();
	ht_load_themes();
	fails = 0;
	for (i = 0; i < NTRIES && fails < HT_MAX_FAILS; i++)
	{
		dark = i % 2 == 0;
		accent = (t_accent)(i % ACCENT_COUNT);
		theme = ht_find(dark, i * 53);
		comp = ht_find(!dark, i * 89 + 11);
		if (theme == NULL || comp == NULL)
		{
			fprintf(stderr, "no dark or no light theme in $HW_THEMES\n");
			return (2);
		}
		if (!ht_config(&cfg, accent, g_ht_b1, 4, prev)
			|| !ht_single(theme, accent, &s) || !ht_scheme(comp, accent, &c))
			return (2);
		snprintf(dark ? cfg.hermes_light_theme : cfg.hermes_dark_theme,
			NAME_MAX_LEN, "%s", comp);
		snprintf(label, sizeof(label), "%s (%s), companion %s, accent %s",
			theme, dark ? "dark" : "light", comp, g_ht_accents[accent]);
		in = ht_in(&s, &cfg, prev, &c);
		if (!ht_against_gcs(&in, dark ? "light" : "dark", comp, theme, label))
		{
			HW_CHECK(0, label);
			fails++;
		}
	}
	if (fails >= HT_MAX_FAILS)
		fprintf(stderr, "stopped after %d failing themes\n", fails);
	return (hw_done());
}
