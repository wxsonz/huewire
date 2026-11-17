/* B5: nvim_group_fg equals the palette's highlight fg for every group in
** nvimdata_groups, every theme in $HW_THEMES and every accent; a group in
** the mapping with no fg, or a group the mapping lacks, gives the scheme's
** fg role. core/nvim/CONTRACT.md */
#include "nvim_test.h"

#define HL_MAX 1024

typedef struct s_hl_entry
{
	char	name[128];
	bool	has_fg;
	t_rgb	fg;
}	t_hl_entry;

static int	hex_val(char c)
{
	if (c >= '0' && c <= '9')
		return (c - '0');
	if (c >= 'a' && c <= 'f')
		return (c - 'a' + 10);
	if (c >= 'A' && c <= 'F')
		return (c - 'A' + 10);
	return (-1);
}

static int	parse_hex_rgb(const char *s, t_rgb *out)
{
	int	d[6];
	int	i;

	for (i = 0; i < 6; i++)
	{
		d[i] = hex_val(s[i]);
		if (d[i] < 0)
			return (0);
	}
	out->r = (uint8_t)(d[0] * 16 + d[1]);
	out->g = (uint8_t)(d[2] * 16 + d[3]);
	out->b = (uint8_t)(d[4] * 16 + d[5]);
	return (1);
}

static const char	*next_line(const char *p, const char *end, size_t *len)
{
	const char	*nl;

	if (p >= end)
		return (NULL);
	nl = memchr(p, '\n', (size_t)(end - p));
	if (nl == NULL)
		*len = (size_t)(end - p);
	else
		*len = (size_t)(nl - p);
	return (nl == NULL ? end : nl + 1);
}

static void	trim_ws(const char **p, size_t *len)
{
	while (*len > 0 && (**p == ' ' || **p == '\t'))
	{
		(*p)++;
		(*len)--;
	}
	while (*len > 0 && ((*p)[*len - 1] == ' ' || (*p)[*len - 1] == '\t'
			|| (*p)[*len - 1] == '\r'))
		(*len)--;
}

static int	parse_group_key(const char *line, size_t len, char *name, size_t cap)
{
	const char	*eq;
	size_t		nlen;

	if (len >= 6 && memcmp(line, "[\"", 2) == 0)
	{
		eq = memchr(line + 2, '"', len - 2);
		if (eq == NULL || (size_t)(eq - line) + 5 > len
			|| memcmp(eq, "\"] = {", 5) != 0)
			return (0);
		nlen = (size_t)(eq - (line + 2));
		if (nlen == 0 || nlen >= cap)
			return (0);
		memcpy(name, line + 2, nlen);
		name[nlen] = '\0';
		return (1);
	}
	if (len < 5 || memcmp(line + len - 4, " = {", 4) != 0)
		return (0);
	nlen = len - 4;
	if (nlen == 0 || nlen >= cap)
		return (0);
	memcpy(name, line, nlen);
	name[nlen] = '\0';
	return (1);
}

static int	parse_hl_table(const char *text, size_t tlen, t_hl_entry *entries,
		uint32_t *count, const char *label)
{
	const char	*hl_key = "\n      hl = {\n";
	const char	*end_key = "\n      },";
	const char	*p;
	const char	*end;
	const char	*next;
	const char	*line;
	size_t		llen;
	int			in_group;
	t_hl_entry	*cur;

	*count = 0;
	p = NULL;
	for (line = text; line + strlen(hl_key) <= text + tlen; line++)
	{
		if (memcmp(line, hl_key, strlen(hl_key)) == 0)
		{
			p = line + strlen(hl_key);
			break ;
		}
	}
	if (p == NULL)
	{
		fprintf(stderr, "%s: palette has no hl table\n", label);
		return (0);
	}
	end = NULL;
	for (line = p; line + strlen(end_key) <= text + tlen; line++)
	{
		if (memcmp(line, end_key, strlen(end_key)) == 0)
		{
			end = line + 1;
			break ;
		}
	}
	if (end == NULL)
	{
		fprintf(stderr, "%s: hl table has no closing brace\n", label);
		return (0);
	}
	in_group = 0;
	cur = NULL;
	while ((next = next_line(p, end, &llen)) != NULL)
	{
		line = p;
		p = next;
		trim_ws(&line, &llen);
		if (llen == 0)
			continue ;
		if (!in_group)
		{
			if (*count >= HL_MAX)
			{
				fprintf(stderr, "%s: more than %d hl groups\n", label, HL_MAX);
				return (0);
			}
			cur = &entries[*count];
			memset(cur, 0, sizeof(*cur));
			if (!parse_group_key(line, llen, cur->name, sizeof(cur->name)))
			{
				fprintf(stderr, "%s: bad hl key line: %.*s\n", label,
					(int)llen, line);
				return (0);
			}
			(*count)++;
			in_group = 1;
		}
		else if (line[0] == '}')
		{
			in_group = 0;
			cur = NULL;
		}
		else if (llen >= 14 && memcmp(line, "fg = \"#", 7) == 0
			&& line[13] == '"')
		{
			if (cur->has_fg || !parse_hex_rgb(line + 7, &cur->fg))
			{
				fprintf(stderr, "%s: bad fg line in %s: %.*s\n", label,
					cur->name, (int)llen, line);
				return (0);
			}
			cur->has_fg = true;
		}
	}
	if (in_group)
	{
		fprintf(stderr, "%s: unclosed hl group\n", label);
		return (0);
	}
	return (1);
}

static const t_hl_entry	*find_hl(const t_hl_entry *entries, uint32_t count,
		const char *name)
{
	uint32_t	i;

	for (i = 0; i < count; i++)
	{
		if (strcmp(entries[i].name, name) == 0)
			return (&entries[i]);
	}
	return (NULL);
}

static int	rgb_eq(t_rgb a, t_rgb b)
{
	return (a.r == b.r && a.g == b.g && a.b == b.b);
}

static int	check_one(const char *theme, t_accent accent,
		const t_nv_group *groups, uint32_t ngroups, int *fails)
{
	static t_schemes	s;
	static t_config		cfg;
	static t_hl_entry	entries[HL_MAX];
	static const char	*unknown[] = {
		"NoSuchHighlightGroup", "", "NormalExtra", "Norm",
		"normal", "@no.such.group", "fg"
	};
	t_render			out;
	uint32_t			nentries;
	uint32_t			k;
	uint32_t			no_fg;
	const t_hl_entry	*ent;
	t_rgb				want;
	t_rgb				got;
	t_rgb				role_fg;
	char				label[512];
	char				msg[768];

	snprintf(label, sizeof(label), "%s, accent %s", theme,
		g_nt_accents[accent]);
	nt_config(&cfg, accent, false);
	if (!nt_single(theme, accent, &s)
		|| nt_render(&s, &cfg, &out, label) != ERR_OK || out.nfiles < 1
		|| !parse_hl_table(render_data(&out, 0), out.file[0].len, entries,
			&nentries, label))
	{
		snprintf(msg, sizeof(msg), "%s: render or hl parse failed", label);
		HW_CHECK(0, msg);
		(*fails)++;
		return (0);
	}
	if (nentries != ngroups)
	{
		snprintf(msg, sizeof(msg),
			"%s: parsed %u hl groups, want %u", label, nentries, ngroups);
		HW_CHECK(0, msg);
		(*fails)++;
		return (0);
	}
	role_fg = s.scheme[0].role[ROLE_FG];
	no_fg = 0;
	for (k = 0; k < ngroups && *fails < NT_MAX_FAILS; k++)
	{
		ent = find_hl(entries, nentries, groups[k].name);
		if (ent == NULL)
		{
			snprintf(msg, sizeof(msg), "%s: group '%s' missing from hl table",
				label, groups[k].name);
			HW_CHECK(0, msg);
			(*fails)++;
			continue ;
		}
		if (!ent->has_fg)
			no_fg++;
		want = ent->has_fg ? ent->fg : role_fg;
		got = nvim_group_fg(&s.scheme[0], groups[k].name);
		if (!rgb_eq(got, want))
		{
			snprintf(msg, sizeof(msg),
				"%s: group '%s' (%s): got #%02x%02x%02x, want #%02x%02x%02x",
				label, groups[k].name,
				ent->has_fg ? "palette fg" : "role fg",
				got.r, got.g, got.b, want.r, want.g, want.b);
			HW_CHECK(0, msg);
			(*fails)++;
		}
	}
	if (no_fg == 0 && *fails < NT_MAX_FAILS)
	{
		snprintf(msg, sizeof(msg), "%s: expected groups with no fg", label);
		HW_CHECK(0, msg);
		(*fails)++;
	}
	for (k = 0; k < sizeof(unknown) / sizeof(unknown[0])
		&& *fails < NT_MAX_FAILS; k++)
	{
		got = nvim_group_fg(&s.scheme[0], unknown[k]);
		if (!rgb_eq(got, role_fg))
		{
			snprintf(msg, sizeof(msg),
				"%s: unknown group '%s': got #%02x%02x%02x, want role fg #%02x%02x%02x",
				label, unknown[k], got.r, got.g, got.b,
				role_fg.r, role_fg.g, role_fg.b);
			HW_CHECK(0, msg);
			(*fails)++;
		}
	}
	return (1);
}

int	main(void)
{
	const t_nv_group	*groups;
	uint32_t			ngroups;
	int					i;
	int					a;
	int					fails;
	int					checked;

	hw_session_begin();
	nt_load_themes();
	ngroups = 0;
	groups = nvimdata_groups(&ngroups);
	HW_CHECK(groups != NULL && ngroups > 0, "nvimdata_groups is non-empty");
	if (groups == NULL || ngroups == 0)
		return (hw_done());
	fails = 0;
	checked = 0;
	for (a = 0; a < ACCENT_COUNT && fails < NT_MAX_FAILS; a++)
	{
		for (i = 0; i < g_nt_nthemes && fails < NT_MAX_FAILS; i++)
		{
			check_one(g_nt_theme[i], (t_accent)a, groups, ngroups, &fails);
			checked++;
		}
	}
	if (fails >= NT_MAX_FAILS)
		fprintf(stderr, "stopped after %d failures\n", fails);
	HW_CHECK(checked > 0 && fails == 0,
		"nvim_group_fg matches palette hl fg and role fg across all themes and accents");
	return (hw_done());
}
