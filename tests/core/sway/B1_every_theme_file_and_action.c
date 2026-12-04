/* B1: every theme in $HW_THEMES: one file at <config>/sway/huewire.conf,
** the header, the theme's name, the 15 commands with the scheme's colours;
** one action, swaymsg and those commands joined by "; ".
** core/sway/CONTRACT.md */
#include "sway_test.h"
#include <dirent.h>

static char	g_buf[TT_BUF];

static int	one(const char *dir, const char *name)
{
	static t_raw		raw;
	static t_schemes	s;
	static char			text[65536];
	char				path[PATH_MAX_LEN];
	t_target_in			in;
	t_render			r;
	FILE				*f;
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
	if (sway_render(&in, &r) != ERR_OK || !tt_is(&r, &s.scheme[0]))
		return (fprintf(stderr, "%s: file or action wrong\n", name), 0);
	return (!r.open);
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
