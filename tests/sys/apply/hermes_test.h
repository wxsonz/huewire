/* tests/sys/apply/hermes_test.h: helpers for the sys/apply hermes tests
** (sys/apply/CONTRACT.md B1, B6, B8). Skins and themes are made here. */
#ifndef HERMES_TEST_H
# define HERMES_TEST_H

# include "apply_test.h"
# include "core/hermes/hermes.h"
# include "core/theme/theme.h"
# include "core/scheme/scheme.h"
# include <stdarg.h>

# define AH_PREV_CAP (1u << 20)

/* snprintf into buf + *len, advancing *len; a test-setup text that does
** not fit skips the test (vsnprintf: never a silently cut path) */
__attribute__((format(printf, 4, 5)))
static inline void	ah_fmt_at(char *buf, size_t cap, size_t *len,
	const char *fmt, ...)
{
	va_list	ap;
	int		n;

	va_start(ap, fmt);
	n = vsnprintf(buf + *len, cap - *len, fmt, ap);
	va_end(ap);
	if (n < 0 || (size_t)n >= cap - *len)
		hw_skip("test setup: a path or text does not fit its buffer");
	*len += (size_t)n;
}

# define AH_FMT(buf, cap, ...) do { size_t ah_l_ = 0; \
	ah_fmt_at((buf), (cap), &ah_l_, __VA_ARGS__); } while (0)

static inline t_target	at_hermes(void)
{
	return (at_named("hermes", TARGET_HERMES));
}

/* $HOME/<rel> is the Hermes home of skin i: <HOME>/hh<i> */
static inline void	ah_home(char *buf, size_t cap, uint32_t i)
{
	AH_FMT(buf, cap, "%s/hh%u", getenv("HOME"), (unsigned)i);
}

/* <home i>/skins/<name>.yaml */
static inline void	ah_skin_path(char *buf, size_t cap, uint32_t i,
	const char *name)
{
	char	home[PATH_MAX_LEN];

	ah_home(home, sizeof(home), i);
	AH_FMT(buf, cap, "%s/skins/%s.yaml", home, name);
}

/* makes <home i>/skins and writes text there as <name>.yaml (n bytes) */
static inline void	ah_put_skin(uint32_t i, const char *name, const char *text,
	size_t n)
{
	char	home[PATH_MAX_LEN];
	char	path[PATH_MAX_LEN];
	FILE	*f;

	ah_home(home, sizeof(home), i);
	mkdir(home, 0755);
	AH_FMT(path, sizeof(path), "%s/skins", home);
	mkdir(path, 0755);
	ah_skin_path(path, sizeof(path), i, name);
	f = fopen(path, "wb");
	if (f == NULL)
		hw_skip("test setup: could not write a skin file");
	fwrite(text, 1, n, f);
	fclose(f);
}

/* config.toml and the t_config config_load must give for it: accent blue,
** kde_side dark, n skins named names[i] in <home i>; extra is appended to
** the top-level keys (before the tables) */
static inline void	ah_config(t_config *c, uint32_t n, const char *const *names,
	const char *extra)
{
	char		text[8192];
	char		home[PATH_MAX_LEN];
	size_t		len;
	uint32_t	i;

	memset(c, 0, sizeof(*c));
	c->accent = ACCENT_BLUE;
	c->kde_side = SIDE_DARK;
	c->claude_side = SIDE_DARK;
	c->nvim_tier1 = true;
	c->nskins = n;
	ah_home(home, sizeof(home), 0);
	len = 0;
	ah_fmt_at(text, sizeof(text), &len, "hermes_home = \"%s\"\n"
		"hermes_skin = \"%s\"\n%s", home, names[0], extra);
	for (i = 0; i < n; i++)
	{
		ah_home(c->skin[i].home, sizeof(c->skin[i].home), i);
		AH_FMT(c->skin[i].skin, sizeof(c->skin[i].skin), "%s", names[i]);
		if (i == 0)
			continue ;
		ah_fmt_at(text, sizeof(text), &len,
			"[[hermes_skins]]\nhome = \"%s\"\nskin = \"%s\"\n",
			c->skin[i].home, names[i]);
	}
	at_write_config(text);
}

/* a small light theme file <XDG_DATA_HOME>/huewire/themes/<name>, in
** Ghostty's format, written here (never copied) */
static inline void	ah_put_theme(const char *name)
{
	char	path[PATH_MAX_LEN];
	FILE	*f;
	int		i;

	AH_FMT(path, sizeof(path), "%s/huewire", getenv("XDG_DATA_HOME"));
	mkdir(path, 0755);
	strncat(path, "/themes", sizeof(path) - strlen(path) - 1);
	mkdir(path, 0755);
	strncat(path, "/", sizeof(path) - strlen(path) - 1);
	strncat(path, name, sizeof(path) - strlen(path) - 1);
	f = fopen(path, "w");
	if (f == NULL)
		hw_skip("test setup: could not write a theme file");
	for (i = 0; i < 16; i++)
		fprintf(f, "palette = %d=#%02x%02x%02x\n", i, 40 + i * 9,
			200 - i * 7, 90 + i * 5);
	fputs("background = #f4f0e6\nforeground = #2a2a33\n"
		"cursor-color = #2a2a33\ncursor-text = #f4f0e6\n"
		"selection-background = #c9d3e6\nselection-foreground = #2a2a33\n", f);
	fclose(f);
}

/* the companion scheme library_load + scheme_build give for that theme,
** built with accent */
static inline int	ah_companion_accent(const char *name, t_accent accent,
	t_scheme *out)
{
	char	path[PATH_MAX_LEN];
	char	*text;
	size_t	len;
	t_raw	*raw;
	t_err	e;

	AH_FMT(path, sizeof(path), "%s/huewire/themes/%s",
		getenv("XDG_DATA_HOME"), name);
	text = at_read(path, &len);
	if (text == NULL)
		return (0);
	raw = calloc(1, sizeof(*raw));
	e = raw == NULL ? ERR_NO_SPACE : theme_parse(text, len, raw);
	if (e == ERR_OK)
	{
		AH_FMT(raw->name, sizeof(raw->name), "%s", name);
		AH_FMT(raw->source, sizeof(raw->source), "%s", path);
		e = scheme_build(raw, accent, out);
	}
	free(raw);
	free(text);
	HW_CHECK(e == ERR_OK, "test setup: the companion theme did not build");
	return (e == ERR_OK);
}

static inline int	ah_companion(const char *name, t_scheme *out)
{
	return (ah_companion_accent(name, ACCENT_BLUE, out));
}

/* the test's own hermes_render of s with c, prev[] and companion; NULL
** (and says why) on failure */
static inline char	*ah_render(const t_schemes *s, const t_config *c,
	const char *const *prev, const t_scheme *comp, t_render *r)
{
	t_target_in	in;
	char		*buf;
	t_err		e;
	uint32_t	i;

	buf = malloc(AT_RENDER_CAP);
	if (buf == NULL)
		return (NULL);
	memset(&in, 0, sizeof(in));
	in.schemes = s;
	in.dir[BASE_HOME] = getenv("HOME");
	in.dir[BASE_CONFIG] = getenv("XDG_CONFIG_HOME");
	in.dir[BASE_DATA] = getenv("XDG_DATA_HOME");
	in.dir[BASE_STATE] = getenv("XDG_STATE_HOME");
	in.dir[BASE_CACHE] = getenv("XDG_CACHE_HOME");
	in.pair_side = SIDE_DARK;
	in.cfg = c;
	in.companion = comp;
	for (i = 0; prev != NULL && i < c->nskins; i++)
		in.prev[i] = prev[i];
	*r = render_init(buf, AT_RENDER_CAP);
	e = hermes_render(&in, r);
	if (e != ERR_OK)
	{
		fprintf(stderr, "hermes_render is %d, not ERR_OK (core/hermes not "
			"built?)\n", (int)e);
		HW_CHECK(0, "the test's own hermes_render failed (core/hermes)");
		free(buf);
		return (NULL);
	}
	return (buf);
}

/* 1 when no skin file of c exists */
static inline int	ah_none_written(const t_config *c)
{
	char		path[PATH_MAX_LEN];
	uint32_t	i;
	int			ok;

	ok = 1;
	for (i = 0; i < c->nskins; i++)
	{
		AH_FMT(path, sizeof(path), "%s/skins/%s.yaml", c->skin[i].home,
			c->skin[i].skin);
		if (at_exists(path))
			ok = 0;
	}
	return (ok);
}

#endif
