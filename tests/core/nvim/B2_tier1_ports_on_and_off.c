/* B2: each of the 19 tier-1 themes (nvimdata_ports), alone and as a side of
** a pair: tier1 on, it gets its port (tier1_name and the tier1 function
** with the port's activate code) exactly when gcs's checks give it; tier1
** off, no port at all. A theme with no port gets none either way.
** core/nvim/CONTRACT.md */
#include "nvim_test.h"

#define NPORTS 19

/* the line "P.variants[<side>].tier1 = function() ... end" of text, or NULL;
** its length into len */
static const char	*tier1_line(const char *text, size_t tlen,
		const char *side, size_t *len)
{
	char		key[64];
	const char	*at;

	snprintf(key, sizeof(key), "\nP.variants[\"%s\"].tier1 = function() ", side);
	at = strstr(text, key);
	if (at == NULL || (size_t)(at - text) >= tlen)
		return (NULL);
	at++;
	*len = strcspn(at, "\n");
	return (at);
}

static int	count_of(const char *text, const char *what)
{
	int	n;

	n = 0;
	while ((text = strstr(text, what)) != NULL)
	{
		n++;
		text += strlen(what);
	}
	return (n);
}

/* ours (out) against gcs's text for one side; port is the side's tier-1
** entry (or NULL) */
static int	side_is(const t_render *out, const char *gcs, size_t glen,
		const char *side, const t_nv_port *port, int tier1,
		const char *label)
{
	const char	*mine;
	const char	*theirs;
	size_t		mlen;
	size_t		tlen;
	char		want[4096];
	int			ok;

	ok = 1;
	mine = tier1_line(render_data(out, 0), out->file[0].len, side, &mlen);
	theirs = tier1_line(gcs, glen, side, &tlen);
	if (!tier1 && mine != NULL)
	{
		fprintf(stderr, "%s: side %s: tier1 off, yet a port: %.*s\n", label,
			side, (int)mlen, mine);
		return (0);
	}
	if ((mine == NULL) != (theirs == NULL)
		|| (mine != NULL && (mlen != tlen || memcmp(mine, theirs, mlen) != 0)))
	{
		fprintf(stderr, "%s: side %s: ours '%.*s'\n  gcs's '%.*s'\n", label,
			side, mine ? (int)mlen : 6, mine ? mine : "(none)",
			theirs ? (int)tlen : 6, theirs ? theirs : "(none)");
		ok = 0;
	}
	if (theirs != NULL && port == NULL)
	{
		fprintf(stderr, "%s: side %s: gcs gives a port to a theme with none\n",
			label, side);
		ok = 0;
	}
	if (mine != NULL && port != NULL)
	{
		snprintf(want, sizeof(want), "P.variants[\"%s\"].tier1 = function() "
			"%s end", side, port->activate);
		if (mlen != strlen(want) || memcmp(mine, want, mlen) != 0)
		{
			fprintf(stderr, "%s: side %s: '%.*s'\n  want '%s'\n", label, side,
				(int)mlen, mine, want);
			ok = 0;
		}
		snprintf(want, sizeof(want), "tier1_name = \"%s\",", port->nvim);
		if (strstr(render_data(out, 0), want) == NULL)
		{
			fprintf(stderr, "%s: side %s: no '%s'\n", label, side, want);
			ok = 0;
		}
	}
	return (ok);
}

/* theme (or the pair light, dark) with tier1 on and off against gcs */
static int	one(const char *light, const t_nv_port *lport, const char *dark,
		const t_nv_port *dport, int *given)
{
	static t_schemes	s;
	static t_config		cfg;
	t_render			out;
	char				theme[2 * NAME_MAX_LEN + 16];
	char				label[sizeof(theme) + 64];
	char				*gcs;
	size_t				glen;
	size_t				skip;
	int					tier1;
	int					ok;

	ok = 1;
	if (dark == NULL)
		snprintf(theme, sizeof(theme), "%s", light);
	else
		snprintf(theme, sizeof(theme), "light:%s,dark:%s", light, dark);
	for (tier1 = 1; tier1 >= 0; tier1--)
	{
		snprintf(label, sizeof(label), "%s, tier1 %s", theme,
			tier1 ? "on" : "off");
		nt_config(&cfg, ACCENT_BLUE, tier1);
		gcs = nt_gcs_palette(theme, ACCENT_BLUE, tier1, &glen, label);
		if (gcs == NULL || !(dark == NULL ? nt_single(light, ACCENT_BLUE, &s)
				: nt_pair(light, dark, ACCENT_BLUE, &s))
			|| nt_render(&s, &cfg, &out, label) != ERR_OK
			|| out.nfiles < 1)
		{
			free(gcs);
			ok = 0;
			continue ;
		}
		if (dark == NULL)
		{
			ok &= side_is(&out, gcs, glen, "single", lport, tier1, label);
			if (tier1 && given != NULL
				&& tier1_line(gcs, glen, "single", &skip) != NULL)
				(*given)++;
		}
		else
		{
			ok &= side_is(&out, gcs, glen, "light", lport, tier1, label);
			ok &= side_is(&out, gcs, glen, "dark", dport, tier1, label);
		}
		if (!tier1 && count_of(render_data(&out, 0), "tier1_name") != 0)
		{
			fprintf(stderr, "%s: tier1 off, yet a tier1_name\n", label);
			ok = 0;
		}
		free(gcs);
	}
	return (ok);
}

int	main(void)
{
	const t_nv_port	*ports;
	uint32_t		n;
	uint32_t		k;
	int				given;
	int				i;
	char			msg[512];

	hw_session_begin();
	nt_need_gcs();
	nt_load_themes();
	n = 0;
	ports = nvimdata_ports(&n);
	snprintf(msg, sizeof(msg), "nvimdata_ports gives %u ports, want %d", n,
		NPORTS);
	HW_CHECK(ports != NULL && n == NPORTS, msg);
	if (ports == NULL)
		n = 0;
	given = 0;
	for (k = 0; k < n; k++)
	{
		snprintf(msg, sizeof(msg), "tier-1 theme '%s' is in $HW_THEMES",
			ports[k].theme);
		HW_CHECK(nt_have_theme(ports[k].theme), msg);
		if (!nt_have_theme(ports[k].theme))
			continue ;
		snprintf(msg, sizeof(msg), "%s alone", ports[k].theme);
		HW_CHECK(one(ports[k].theme, &ports[k], NULL, NULL, &given), msg);
		if (nt_have_theme(ports[(k + 1) % n].theme))
		{
			snprintf(msg, sizeof(msg), "%s with %s", ports[k].theme,
				ports[(k + 1) % n].theme);
			HW_CHECK(one(ports[k].theme, &ports[k], ports[(k + 1) % n].theme,
					&ports[(k + 1) % n], NULL), msg);
		}
	}
	fprintf(stderr, "gcs's checks give %d of %u tier-1 themes their port\n",
		given, n);
	for (i = 0; i < g_nt_nthemes; i++)
	{
		for (k = 0; k < n && strcmp(ports[k].theme, g_nt_theme[i]) != 0; k++)
			;
		if (k == n)
			break ;
	}
	HW_CHECK(i < g_nt_nthemes, "a theme with no port");
	if (i < g_nt_nthemes)
	{
		snprintf(msg, sizeof(msg), "%s (no port)", g_nt_theme[i]);
		HW_CHECK(one(g_nt_theme[i], NULL, NULL, NULL, NULL), msg);
	}
	return (hw_done());
}
