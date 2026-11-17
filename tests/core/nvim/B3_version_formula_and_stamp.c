/* B3: the palette's version is the first 16 hex digits of sha256 over
** scheme_json(schemes) then nvimdata_digest(); the same schemes give the
** same one, schemes that differ (theme, accent, pair order) give others;
** tier1 doesn't change it; the stamp, written last, is it and a newline.
** core/nvim/CONTRACT.md */
#include "nvim_test.h"

/* our version of s (tier1 as given) into v; 1 when the render, the formula
** and the stamp all agree */
static int	version(const t_schemes *s, bool tier1, char v[17],
		const char *what)
{
	static t_config	cfg;
	t_render		out;
	char			want[17];
	char			msg[512];
	int				ok;

	v[0] = '\0';
	nt_config(&cfg, ACCENT_BLUE, tier1);
	if (nt_render(s, &cfg, &out, what) != ERR_OK || out.nfiles != 3)
	{
		snprintf(msg, sizeof(msg), "%s: renders 3 files", what);
		HW_CHECK(0, msg);
		return (0);
	}
	ok = 1;
	if (!nt_version_of(render_data(&out, 0), out.file[0].len, v))
	{
		snprintf(msg, sizeof(msg), "%s: the palette has a 16-digit version",
			what);
		HW_CHECK(0, msg);
		return (0);
	}
	nt_formula(s, want);
	snprintf(msg, sizeof(msg), "%s: version %s, want the formula's %s", what,
		v, want);
	HW_CHECK(strcmp(v, want) == 0, msg);
	ok &= strcmp(v, want) == 0;
	snprintf(msg, sizeof(msg), "%s: the stamp (file 2) is '%s\\n'", what, v);
	HW_CHECK(out.file[2].len == 17
		&& memcmp(render_data(&out, 2), v, 16) == 0
		&& render_data(&out, 2)[16] == '\n', msg);
	snprintf(msg, sizeof(msg), "%s: the last file is the stamp", what);
	HW_CHECK(strstr(render_path(&out, out.nfiles - 1), NT_STAMP) != NULL, msg);
	return (ok);
}

static void	differ(const char *a, const char *b, const char *what)
{
	char	msg[256];

	snprintf(msg, sizeof(msg), "%s: versions %s and %s differ", what, a, b);
	HW_CHECK(a[0] != '\0' && strcmp(a, b) != 0, msg);
}

int	main(void)
{
	static t_schemes	a;
	static t_schemes	a2;
	static t_schemes	b;
	static t_schemes	ared;
	static t_schemes	ab;
	static t_schemes	ba;
	char				va[17];
	char				va2[17];
	char				vacopy[17];
	char				va_off[17];
	char				vb[17];
	char				vred[17];
	char				vab[17];
	char				vba[17];
	const char			*d;
	char				msg[128];
	int					i;

	hw_session_begin();
	nt_load_themes();
	if (g_nt_nthemes < 2)
		return (2);
	d = nvimdata_digest();
	snprintf(msg, sizeof(msg), "nvimdata_digest() is 16 hex digits");
	HW_CHECK(d != NULL && strlen(d) == 16, msg);
	if (!nt_single(g_nt_theme[0], ACCENT_BLUE, &a)
		|| !nt_single(g_nt_theme[0], ACCENT_BLUE, &a2)
		|| !nt_single(g_nt_theme[1], ACCENT_BLUE, &b)
		|| !nt_single(g_nt_theme[0], ACCENT_RED, &ared)
		|| !nt_pair(g_nt_theme[0], g_nt_theme[1], ACCENT_BLUE, &ab)
		|| !nt_pair(g_nt_theme[1], g_nt_theme[0], ACCENT_BLUE, &ba))
		return (2);
	version(&a, true, va, "theme 0");
	version(&a, true, vacopy, "theme 0 again");
	version(&a2, true, va2, "theme 0 built again");
	version(&a, false, va_off, "theme 0, tier1 off");
	version(&b, true, vb, "theme 1");
	version(&ared, true, vred, "theme 0, accent red");
	version(&ab, true, vab, "pair 0, 1");
	version(&ba, true, vba, "pair 1, 0");
	for (i = 0; i < 16; i++)
		if (!((va[i] >= '0' && va[i] <= '9') || (va[i] >= 'a' && va[i] <= 'f')))
			break ;
	HW_CHECK(va[0] != '\0' && i == 16, "the version is lower-case hex");
	HW_CHECK(va[0] != '\0' && strcmp(va, vacopy) == 0,
		"the same schemes, the same version");
	HW_CHECK(va[0] != '\0' && strcmp(va, va2) == 0,
		"equal schemes built twice, the same version");
	HW_CHECK(va[0] != '\0' && strcmp(va, va_off) == 0,
		"tier1 doesn't change the version");
	differ(va, vb, "two themes");
	differ(va, vred, "two accents");
	differ(va, vab, "a theme and a pair");
	differ(vab, vba, "a pair and its sides swapped");
	return (hw_done());
}
