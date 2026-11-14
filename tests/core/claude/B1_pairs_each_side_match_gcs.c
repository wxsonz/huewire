/* B1: at least 100 pairs light:A,dark:B, each claude_side: each file equals
** gcs's render of that pair (gcs's claude.pick), file name and name read
** as ours. core/claude/CONTRACT.md */
#include "claude_test.h"

#define NPAIRS 100

int	main(void)
{
	static t_schemes	s;
	static t_config		cfg;
	t_accent			colour[ACCENT_COUNT];
	bool				made[ACCENT_COUNT];
	char				theme[2 * NAME_MAX_LEN + 16];
	char				label[sizeof(theme) + 64];
	const char			*light;
	const char			*dark;
	int					i;
	int					k;
	int					side;
	int					fails;

	hw_session_begin();
	ct_need_gcs();
	ct_load_themes();
	fails = 0;
	for (i = 0; i < NPAIRS && fails < CT_MAX_FAILS; i++)
	{
		light = g_ct_theme[(i * 7919) % g_ct_nthemes];
		dark = g_ct_theme[(i * 104729 + 13) % g_ct_nthemes];
		snprintf(theme, sizeof(theme), "light:%s,dark:%s", light, dark);
		for (side = 0; side < 2; side++)
		{
			for (k = 0; k < ACCENT_COUNT; k++)
			{
				colour[k] = (t_accent)((k + i) % ACCENT_COUNT);
				made[k] = true;
			}
			ct_config(&cfg, (t_accent)(i % ACCENT_COUNT),
				side ? SIDE_LIGHT : SIDE_DARK, ACCENT_COUNT, colour, made);
			snprintf(label, sizeof(label), "%s, claude_side %s", theme,
				side ? "light" : "dark");
			if (!ct_pair(light, dark, cfg.accent, &s)
				|| !ct_against_gcs(&s, &cfg, theme, label))
			{
				HW_CHECK(0, label);
				fails++;
			}
		}
	}
	if (fails >= CT_MAX_FAILS)
		fprintf(stderr, "stopped after %d failing pairs\n", fails);
	return (hw_done());
}
