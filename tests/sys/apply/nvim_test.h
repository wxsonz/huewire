/* tests/sys/apply/nvim_test.h: helpers for the sys/apply nvim tests. */
#ifndef NVIM_TEST_H
# define NVIM_TEST_H

# include "apply_test.h"
# include "core/nvim/nvim.h"
# include "core/theme/theme.h"
# include "core/scheme/scheme.h"

static inline t_target	at_nvim(void)
{
	return (at_named("nvim", TARGET_NVIM));
}

/* defaults matching core/config/CONTRACT.md */
static inline t_config	at_nvim_cfg(bool tier1)
{
	t_config	c;

	memset(&c, 0, sizeof(c));
	c.accent = ACCENT_BLUE;
	c.kde_side = SIDE_DARK;
	c.claude_side = SIDE_DARK;
	c.nvim_tier1 = tier1;
	c.naccounts = 1;
	at_hpath(c.account[0].dir, sizeof(c.account[0].dir), ".claude");
	c.account[0].colour = ACCENT_BLUE;
	return (c);
}

static inline void	at_npath_cfg(char *buf, size_t cap, const char *rel)
{
	snprintf(buf, cap, "%s/%s", getenv("XDG_CONFIG_HOME"), rel);
}

static inline void	at_npath_cache(char *buf, size_t cap, const char *rel)
{
	snprintf(buf, cap, "%s/%s", getenv("XDG_CACHE_HOME"), rel);
}

/* one theme file of $HW_THEMES as a single scheme, built with accent blue
** (theme_parse, scheme_build, name and source set, as tests/core/nvim does);
** skips when the file is not there, fails the test when it does not build */
static inline t_schemes	at_nvim_theme(const char *theme)
{
	t_schemes	s;
	char		path[PATH_MAX_LEN];
	const char	*dir;
	char		*text;
	size_t		len;
	t_raw		*raw;
	t_err		e;

	memset(&s, 0, sizeof(s));
	s.count = 1;
	s.side[0] = SIDE_SINGLE;
	dir = getenv("HW_THEMES");
	if (dir == NULL || dir[0] == '\0')
		dir = "/usr/share/ghostty/themes";
	if (snprintf(path, sizeof(path), "%s/%s", dir, theme) >= (int)sizeof(path)
		|| strlen(theme) >= NAME_MAX_LEN)
		hw_skip("test setup: theme path too long");
	text = at_read(path, &len);
	if (text == NULL)
		hw_skip("test setup: theme file not in $HW_THEMES");
	raw = calloc(1, sizeof(*raw));
	e = raw == NULL ? ERR_NO_SPACE : theme_parse(text, len, raw);
	if (e == ERR_OK)
	{
		memcpy(raw->name, theme, strlen(theme) + 1);
		memcpy(raw->source, path, strlen(path) + 1);
		e = scheme_build(raw, ACCENT_BLUE, &s.scheme[0]);
	}
	free(raw);
	free(text);
	if (e != ERR_OK)
	{
		fprintf(stderr, "%s: theme_parse/scheme_build gives %d\n", theme, (int)e);
		HW_CHECK(0, "test setup: the tier-1 theme did not build (core/theme, "
			"core/scheme)");
	}
	return (s);
}

#endif
