/* tests/core/config/config_test.h: helpers for core/config's tests.
** core/config/CONTRACT.md */
#ifndef CONFIG_TEST_H
# define CONFIG_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/config/config.h"
# include "../../../core/text/text.h"

static char	g_errbuf[1024];
static t_text	g_err;

/* parses a NUL-terminated text into out (pre-filled with junk) */
static inline t_err	cfg_parse(const char *s, t_config *out)
{
	memset(out, 0xab, sizeof(*out));
	g_err = text_init(g_errbuf, sizeof(g_errbuf));
	return (config_parse(s, strlen(s), out, &g_err));
}

/* a bool's byte (0, 1, or junk such as 0xab when nothing set it), read
** without loading a bool that may not be 0 or 1 */
static inline int	cfg_byte(const bool *b)
{
	unsigned char	v;

	memcpy(&v, b, 1);
	return (v);
}

/* 1 when out holds gcs's defaults: blue, dark, dark, one "~/.claude" in blue,
** kde_panel_shadow true, kde_wallpaper false, default targets */
static inline int	cfg_is_defaults(const t_config *c)
{
	return (c->accent == ACCENT_BLUE && c->kde_side == SIDE_DARK
		&& c->claude_side == SIDE_DARK && c->naccounts == 1
		&& strcmp(c->account[0].dir, "~/.claude") == 0
		&& c->account[0].colour == ACCENT_BLUE
		&& cfg_byte(&c->kde_panel_shadow) == 1
		&& cfg_byte(&c->kde_wallpaper) == 0
		&& c->ntargets == 4
		&& strcmp(c->target[0], "ghostty") == 0
		&& strcmp(c->target[1], "tmux") == 0
		&& strcmp(c->target[2], "yazi") == 0
		&& strcmp(c->target[3], "nvim") == 0);
}

/* parses s, wants ERR_OK; prints what came back otherwise */
static inline int	cfg_ok(const char *s, t_config *out, const char *what)
{
	t_err	e;

	e = cfg_parse(s, out);
	if (e != ERR_OK)
	{
		fprintf(stderr, "%s: got err %d (%s), want ERR_OK\n", what, (int)e,
			g_err.data);
		return (0);
	}
	return (1);
}

/* parses s, wants ERR_BAD_INPUT, one line "config.toml:<line>: <what>"
** (line 0: any line number) that contains needle (NULL: anything), and
** the defaults in out */
static inline void	cfg_bad_at(const char *s, int line, const char *needle,
			const char *what, const char *file, int at)
{
	t_config	c;
	t_err		e;
	char		want[64];
	const char	*p;
	const char	*nl;
	int			ok;

	e = cfg_parse(s, &c);
	ok = 1;
	if (e != ERR_BAD_INPUT)
	{
		fprintf(stderr, "%s:%d: %s: got err %d, want ERR_BAD_INPUT\n",
			file, at, what, (int)e);
		ok = 0;
	}
	if (line > 0)
		snprintf(want, sizeof(want), "config.toml:%d: ", line);
	else
		snprintf(want, sizeof(want), "config.toml:");
	if (strncmp(g_err.data, want, strlen(want)) != 0)
	{
		fprintf(stderr, "%s:%d: %s: err \"%s\", want it to start \"%s\"\n",
			file, at, what, g_err.data, want);
		ok = 0;
	}
	else if (line == 0)
	{
		p = g_err.data + strlen(want);
		while (*p >= '0' && *p <= '9')
			p++;
		if (p == g_err.data + strlen(want) || strncmp(p, ": ", 2) != 0)
		{
			fprintf(stderr, "%s:%d: %s: err \"%s\" has no \"<line>: \"\n",
				file, at, what, g_err.data);
			ok = 0;
		}
	}
	nl = strchr(g_err.data, '\n');
	if (nl != NULL && nl[1] != '\0')
	{
		fprintf(stderr, "%s:%d: %s: err is more than one line: \"%s\"\n",
			file, at, what, g_err.data);
		ok = 0;
	}
	if (needle != NULL && strstr(g_err.data, needle) == NULL)
	{
		fprintf(stderr, "%s:%d: %s: err \"%s\" does not name \"%s\"\n",
			file, at, what, g_err.data, needle);
		ok = 0;
	}
	if (!cfg_is_defaults(&c))
	{
		fprintf(stderr, "%s:%d: %s: out is not the defaults\n",
			file, at, what);
		ok = 0;
	}
	if (!ok)
		g_hw_failed++;
}

# define CFG_BAD(s, line, needle) \
	cfg_bad_at((s), (line), (needle), #s, __FILE__, __LINE__)

#endif
