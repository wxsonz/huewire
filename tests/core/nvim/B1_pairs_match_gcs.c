/* B1: 100 pairs light:A,dark:B (the first ones built from the tier-1
** themes), tier1 on and off: the palette equals gcs's render of that pair
** but for its first line and version value. core/nvim/CONTRACT.md */
#include "nvim_test.h"

#define NPAIRS 100

static const char	*pick(int i, int salt, const t_nv_port *ports,
		uint32_t nports)
{
	const char	*t;

	if ((uint32_t)i < nports)
	{
		t = ports[((uint32_t)i + (uint32_t)salt) % nports].theme;
		if (nt_have_theme(t))
			return (t);
	}
	if (salt == 0)
		return (g_nt_theme[(i * 7919) % g_nt_nthemes]);
	return (g_nt_theme[(i * 104729 + 13) % g_nt_nthemes]);
}

int	main(void)
{
	static t_schemes	s;
	static t_config		cfg;
	const t_nv_port		*ports;
	uint32_t			nports;
	t_render			out;
	char				theme[2 * NAME_MAX_LEN + 16];
	char				label[sizeof(theme) + 64];
	const char			*light;
	const char			*dark;
	char				*gcs;
	size_t				glen;
	t_accent			accent;
	int					i;
	int					tier1;
	int					fails;

	hw_session_begin();
	nt_need_gcs();
	nt_load_themes();
	nports = 0;
	ports = nvimdata_ports(&nports);
	if (ports == NULL)
		nports = 0;
	fails = 0;
	for (i = 0; i < NPAIRS && fails < NT_MAX_FAILS; i++)
	{
		light = pick(i, 0, ports, nports);
		dark = pick(i, 1, ports, nports);
		accent = (t_accent)(i % ACCENT_COUNT);
		snprintf(theme, sizeof(theme), "light:%s,dark:%s", light, dark);
		for (tier1 = 1; tier1 >= 0; tier1--)
		{
			snprintf(label, sizeof(label), "%s, accent %s, tier1 %s", theme,
				g_nt_accents[accent], tier1 ? "on" : "off");
			nt_config(&cfg, accent, tier1);
			gcs = nt_gcs_palette(theme, accent, tier1, &glen, label);
			if (gcs == NULL || !nt_pair(light, dark, accent, &s)
				|| nt_render(&s, &cfg, &out, label) != ERR_OK
				|| !nt_layout(&out, label)
				|| !nt_palette_is(&out, gcs, glen, label))
			{
				HW_CHECK(0, label);
				fails++;
			}
			free(gcs);
		}
	}
	if (fails >= NT_MAX_FAILS)
		fprintf(stderr, "stopped after %d failing pairs\n", fails);
	return (hw_done());
}
