/* B1: every theme in $HW_THEMES: one file at <config>/vesktop/themes/
** huewire.theme.css, Vencord's meta comment first, one rule with all four
** selectors, every variable line well formed, the key roles in place, no
** action. core/vesktop/CONTRACT.md */
#include "vesktop_test.h"
#include <ctype.h>
#include <dirent.h>

#define SEL_ALL ".theme-light,\n.theme-dark,\n.theme-darker,\n.theme-midnight"

static char	g_buf[TT_BUF];

/* every line between "{" and "}" is "  --<name>: #<6|8 hex> !important;" */
static int	lines_ok(const char *rule)
{
	const char	*p;
	const char	*nl;
	size_t		h;

	p = strchr(strchr(rule, '{'), '\n') + 1;
	while (*p != '}' && *p != '\0')
	{
		nl = strchr(p, '\n');
		if (nl == NULL || strncmp(p, "  --", 4) != 0)
			return (0);
		p = strstr(p, ": #");
		if (p == NULL || p > nl)
			return (0);
		for (p += 3, h = 0; isxdigit((unsigned char)p[h]); h++)
			;
		if ((h != 6 && h != 8) || strncmp(p + h, " !important;\n", 13) != 0)
			return (0);
		p = nl + 1;
	}
	return (*p == '}');
}

static int	one(const char *dir, const char *name)
{
	static t_raw		raw;
	static t_schemes	s;
	char				path[PATH_MAX_LEN];
	t_target_in			in;
	t_render			r;
	const char			*d;
	const char			*rule;
	FILE				*f;
	static char			text[65536];
	size_t				n;

	snprintf(path, sizeof(path), "%s/%s", dir, name);
	f = fopen(path, "rb");
	if (f == NULL)
		return (1);
	n = fread(text, 1, sizeof(text) - 1, f);
	fclose(f);
	if (theme_parse(text, n, &raw) != ERR_OK)
		return (1);
	memset(&s, 0, sizeof(s));
	s.count = 1;
	if (scheme_build(&raw, ACCENT_GREEN, &s.scheme[0]) != ERR_OK)
		return (1);
	in = tt_in(&s, TT_CONFIG);
	r = render_init(g_buf, sizeof(g_buf));
	if (vesktop_render(&in, &r) != ERR_OK || r.nfiles != 1
		|| r.nactions != 0 || strcmp(render_path(&r, 0), TT_PATH) != 0)
		return (fprintf(stderr, "%s: not one file at the path\n", name), 0);
	d = render_data(&r, 0);
	rule = tt_rule(d, SEL_ALL);
	if (strncmp(d, "/**\n * @name huewire\n", 21) != 0 || rule == NULL
		|| strstr(strchr(rule, '{'), " {\n") != NULL || !lines_ok(rule))
		return (fprintf(stderr, "%s: meta, rule or lines wrong\n", name), 0);
	if (!tt_var_is(rule, "text-default", s.scheme[0].role[ROLE_FG])
		|| !tt_var_is(rule, "background-base-lowest", s.scheme[0].role[ROLE_BG])
		|| !tt_var_is(rule, "brand-500", s.scheme[0].role[ROLE_ACCENT])
		|| !tt_var_is(rule, "ansi-red", s.scheme[0].ansi[1]))
		return (fprintf(stderr, "%s: a role is not in place\n", name), 0);
	return (1);
}

int	main(void)
{
	const char		*dir;
	DIR				*dp;
	struct dirent	*e;
	int				n;

	dir = getenv("HW_THEMES");
	if (dir == NULL || dir[0] == '\0')
		dir = "/usr/share/ghostty/themes";
	dp = opendir(dir);
	if (dp == NULL)
		hw_skip("no themes folder");
	n = 0;
	while ((e = readdir(dp)) != NULL)
	{
		if (e->d_name[0] == '.')
			continue ;
		n++;
		HW_CHECK(one(dir, e->d_name), e->d_name);
	}
	closedir(dp);
	HW_CHECK(n > 0, "at least one theme");
	return (hw_done());
}
