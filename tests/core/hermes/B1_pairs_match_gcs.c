/* B1: 120 pairs light:A,dark:B, every accent in turn, from no file, a
** branded skin, a first sync and a previous run: each skin equals gcs's
** render of that pair with huewire's tag and block comment.
** core/hermes/CONTRACT.md */
#include "hermes_test.h"

#define NPAIRS 120

int	main(void)
{
	static t_schemes	s;
	static t_config		cfg;
	const char			*prev[HERMES_SKINS_MAX];
	t_target_in			in;
	char				theme[2 * NAME_MAX_LEN + 16];
	char				label[sizeof(theme) + 64];
	const char			*light;
	const char			*dark;
	t_accent			accent;
	int					i;
	int					fails;

	hw_session_begin();
	ht_need_gcs();
	ht_load_themes();
	fails = 0;
	for (i = 0; i < NPAIRS && fails < HT_MAX_FAILS; i++)
	{
		light = g_ht_theme[(i * 7919) % g_ht_nthemes];
		dark = g_ht_theme[(i * 104729 + 13) % g_ht_nthemes];
		accent = (t_accent)(i % ACCENT_COUNT);
		snprintf(theme, sizeof(theme), "light:%s,dark:%s", light, dark);
		snprintf(label, sizeof(label), "%s, accent %s", theme,
			g_ht_accents[accent]);
		if (!ht_config(&cfg, accent, g_ht_b1, 4, prev)
			|| !ht_pair(light, dark, accent, &s))
			return (2);
		in = ht_in(&s, &cfg, prev, NULL);
		if (!ht_against_gcs(&in, NULL, NULL, theme, label))
		{
			HW_CHECK(0, label);
			fails++;
		}
	}
	if (fails >= HT_MAX_FAILS)
		fprintf(stderr, "stopped after %d failing pairs\n", fails);
	return (hw_done());
}
