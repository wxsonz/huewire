/* tests/sys/apply/apply_test.h: shared helpers for the sys/apply tests
** (sys/apply/CONTRACT.md). Schemes are made by hand: no gcs needed. */
#ifndef APPLY_TEST_H
# define APPLY_TEST_H

# include "tests/lib/hwtest.h"
# include "sys/apply/apply.h"
# include "core/render/render.h"
# include "core/tmux/tmux.h"
# include "core/ghostty/ghostty.h"
# include "core/mako/mako.h"
# include "core/fuzzel/fuzzel.h"
# include "core/yazi/yazi.h"
# include "core/claude/claude.h"
# include "sys/config/sysconfig.h"
# include <fcntl.h>
# include <sys/stat.h>
# include <time.h>

# define AT_OUT_CAP 16384
# define AT_ERR_CAP 4096
# define AT_RENDER_CAP (4u << 20)

/* a log over buffers this test owns */
typedef struct s_tlog
{
	char		out[AT_OUT_CAP];
	char		err[AT_ERR_CAP];
	t_apply_log	log;
}	t_tlog;

static inline void	at_log_init(t_tlog *t)
{
	memset(t->out, 0, sizeof(t->out));
	memset(t->err, 0, sizeof(t->err));
	t->log.out = (t_text){t->out, sizeof(t->out), 0, false};
	t->log.err = (t_text){t->err, sizeof(t->err), 0, false};
	t->log.reload_failed = false;
}

/* one scheme whose every colour comes from seed */
static inline void	at_scheme(t_scheme *s, unsigned seed, bool dark)
{
	unsigned	i;

	memset(s, 0, sizeof(*s));
	snprintf(s->theme_name, sizeof(s->theme_name), "Test %u", seed);
	snprintf(s->source, sizeof(s->source), "/nonexistent/test-%u", seed);
	s->is_dark = dark;
	for (i = 0; i < ANSI_COUNT; i++)
		s->ansi[i] = (t_rgb){(uint8_t)(seed * 31 + i * 7),
			(uint8_t)(seed * 17 + i * 13), (uint8_t)(seed * 5 + i * 29)};
	for (i = 0; i < ROLE_COUNT; i++)
		s->role[i] = (t_rgb){(uint8_t)(seed * 11 + i * 3),
			(uint8_t)(seed * 23 + i * 19), (uint8_t)(seed * 7 + i * 37)};
}

static inline t_schemes	at_single(unsigned seed)
{
	t_schemes	s;

	memset(&s, 0, sizeof(s));
	s.count = 1;
	s.side[0] = SIDE_SINGLE;
	at_scheme(&s.scheme[0], seed, true);
	return (s);
}

static inline t_schemes	at_pair(unsigned light, unsigned dark)
{
	t_schemes	s;

	memset(&s, 0, sizeof(s));
	s.count = 2;
	s.side[0] = SIDE_LIGHT;
	s.side[1] = SIDE_DARK;
	at_scheme(&s.scheme[0], light, false);
	at_scheme(&s.scheme[1], dark, true);
	return (s);
}

static inline t_target	at_tmux(void)
{
	t_target	t;

	t = TARGET_COUNT;
	if (!apply_target_named("tmux", &t))
		HW_CHECK(0, "apply_target_named(\"tmux\") is false (sys/apply)");
	HW_CHECK(t == TARGET_TMUX, "apply_target_named(\"tmux\") is not TARGET_TMUX");
	return (TARGET_TMUX);
}

/* $XDG_CONFIG_HOME/tmux/<name> */
static inline void	at_path(char *buf, size_t cap, const char *name)
{
	snprintf(buf, cap, "%s/tmux/%s", getenv("XDG_CONFIG_HOME"), name);
}

/* appends arg as sys/exec B1 records it */
static inline void	at_quote(char *buf, size_t cap, const char *arg)
{
	size_t		n;
	const char	*p;
	int			plain;

	plain = arg[0] != '\0';
	for (p = arg; *p; p++)
		if (!((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')
				|| (*p >= '0' && *p <= '9') || strchr("_-./=:,@%+", *p)))
			plain = 0;
	n = strlen(buf);
	if (plain)
	{
		snprintf(buf + n, cap - n, "%s", arg);
		return ;
	}
	snprintf(buf + n, cap - n, "'");
	for (p = arg; *p; p++)
	{
		n = strlen(buf);
		if (*p == '\'')
			snprintf(buf + n, cap - n, "'\\''");
		else
			snprintf(buf + n, cap - n, "%c", *p);
	}
	n = strlen(buf);
	snprintf(buf + n, cap - n, "'");
}

/* tmux's one action, as sys/exec records it: "tmux source-file <conf>" */
static inline void	at_action(char *buf, size_t cap)
{
	char	conf[PATH_MAX_LEN];

	at_path(conf, sizeof(conf), "huewire.conf");
	buf[0] = '\0';
	at_quote(buf, cap, "tmux");
	strncat(buf, " ", cap - strlen(buf) - 1);
	at_quote(buf, cap, "source-file");
	strncat(buf, " ", cap - strlen(buf) - 1);
	at_quote(buf, cap, conf);
}

/* the whole file, NUL-terminated, or NULL when it can't be read */
static inline char	*at_read(const char *path, size_t *len)
{
	FILE	*f;
	char	*buf;
	long	n;

	*len = 0;
	f = fopen(path, "rb");
	if (f == NULL)
		return (NULL);
	fseek(f, 0, SEEK_END);
	n = ftell(f);
	rewind(f);
	buf = malloc((size_t)n + 1);
	if (buf == NULL || fread(buf, 1, (size_t)n, f) != (size_t)n)
	{
		fclose(f);
		free(buf);
		return (NULL);
	}
	fclose(f);
	buf[n] = '\0';
	*len = (size_t)n;
	return (buf);
}

static inline int	at_exists(const char *path)
{
	struct stat	st;

	return (lstat(path, &st) == 0);
}

/* sets path's mtime to 2001-01-01 so a rewrite can't keep it by chance */
static inline void	at_age(const char *path)
{
	struct timespec	ts[2];

	ts[0] = (struct timespec){978307200, 0};
	ts[1] = ts[0];
	if (utimensat(AT_FDCWD, path, ts, 0) != 0)
		HW_CHECK(0, "test setup: could not age a written file");
}

/* 1 when path is untouched since at_age: same mtime, same inode */
static inline int	at_untouched(const char *path, ino_t ino)
{
	struct stat	st;

	if (stat(path, &st) != 0)
		return (0);
	return (st.st_mtim.tv_sec == 978307200 && st.st_mtim.tv_nsec == 0
		&& st.st_ino == ino);
}

static inline int	at_same(const char *got, const char *want, const char *what)
{
	if (strcmp(got, want) == 0)
		return (1);
	fprintf(stderr, "%s:\n--- got ---\n%s\n--- want ---\n%s\n--- end ---\n",
		what, got, want);
	return (0);
}

/* the test's own tmux_render of s, for the bytes apply must write.
** Returns NULL (and says why) when core/tmux can't render. */
static inline char	*at_render(const t_schemes *s, t_render *r)
{
	t_target_in	in;
	char		*buf;
	t_err		e;

	buf = malloc(AT_RENDER_CAP);
	if (buf == NULL)
		return (NULL);
	memset(&in, 0, sizeof(in));
	in.schemes = s;
	in.dir[BASE_CONFIG] = getenv("XDG_CONFIG_HOME");
	in.dir[BASE_DATA] = getenv("XDG_DATA_HOME");
	in.dir[BASE_STATE] = getenv("XDG_STATE_HOME");
	in.dir[BASE_CACHE] = getenv("XDG_CACHE_HOME");
	*r = render_init(buf, AT_RENDER_CAP);
	e = tmux_render(&in, r);
	if (e != ERR_OK)
	{
		fprintf(stderr, "tmux_render is %d, not ERR_OK (core/tmux or "
			"core/render not built?)\n", (int)e);
		HW_CHECK(0, "the test's own tmux_render failed (core/tmux)");
		free(buf);
		return (NULL);
	}
	return (buf);
}

/* ---- ghostty (B6) ---- */

static inline t_target	at_ghostty(void)
{
	t_target	t;

	t = TARGET_COUNT;
	if (!apply_target_named("ghostty", &t))
		HW_CHECK(0, "apply_target_named(\"ghostty\") is false (sys/apply)");
	HW_CHECK(t == TARGET_GHOSTTY,
		"apply_target_named(\"ghostty\") is not TARGET_GHOSTTY");
	return (TARGET_GHOSTTY);
}

/* $XDG_CONFIG_HOME/ghostty/<name> */
static inline void	at_gpath(char *buf, size_t cap, const char *name)
{
	snprintf(buf, cap, "%s/ghostty/%s", getenv("XDG_CONFIG_HOME"), name);
}

/* ghostty's one action (core/ghostty), its 13 arguments */
static const char	*g_at_gargs[13] = {"gdbus", "call", "--session",
	"--dest", "com.mitchellh.ghostty", "--object-path",
	"/com/mitchellh/ghostty", "--method", "org.gtk.Actions.Activate",
	"reload-config", "[]", "{}", NULL};
# define AT_GARGC 12

/* ghostty's action as sys/exec records it */
static inline void	at_gaction(char *buf, size_t cap)
{
	int	i;

	buf[0] = '\0';
	for (i = 0; i < AT_GARGC; i++)
	{
		if (i > 0)
			strncat(buf, " ", cap - strlen(buf) - 1);
		at_quote(buf, cap, g_at_gargs[i]);
	}
}

/* the action's arguments after gdbus, joined by spaces, unquoted ("$*") */
static inline void	at_gargs_plain(char *buf, size_t cap)
{
	int	i;

	buf[0] = '\0';
	for (i = 1; i < AT_GARGC; i++)
	{
		if (i > 1)
			strncat(buf, " ", cap - strlen(buf) - 1);
		strncat(buf, g_at_gargs[i], cap - strlen(buf) - 1);
	}
}

/* the test's own ghostty_render of s; NULL (and says why) on failure */
static inline char	*at_grender(const t_schemes *s, t_render *r)
{
	t_target_in	in;
	char		*buf;
	t_err		e;

	buf = malloc(AT_RENDER_CAP);
	if (buf == NULL)
		return (NULL);
	memset(&in, 0, sizeof(in));
	in.schemes = s;
	in.dir[BASE_CONFIG] = getenv("XDG_CONFIG_HOME");
	in.dir[BASE_DATA] = getenv("XDG_DATA_HOME");
	in.dir[BASE_STATE] = getenv("XDG_STATE_HOME");
	in.dir[BASE_CACHE] = getenv("XDG_CACHE_HOME");
	*r = render_init(buf, AT_RENDER_CAP);
	e = ghostty_render(&in, r);
	if (e != ERR_OK)
	{
		fprintf(stderr, "ghostty_render is %d, not ERR_OK (core/ghostty "
			"not built?)\n", (int)e);
		HW_CHECK(0, "the test's own ghostty_render failed (core/ghostty)");
		free(buf);
		return (NULL);
	}
	return (buf);
}

/* ---- mako, fuzzel (B6): one file each under XDG_CONFIG_HOME/<app> ---- */

static inline t_target	at_named(const char *name, t_target want)
{
	t_target	t;

	t = TARGET_COUNT;
	if (!apply_target_named(name, &t))
	{
		fprintf(stderr, "apply_target_named(\"%s\") is false\n", name);
		HW_CHECK(0, "a target name is not known (sys/apply)");
	}
	HW_CHECK(t == want, "apply_target_named gave the wrong target");
	return (want);
}

static inline t_target	at_mako(void)
{
	return (at_named("mako", TARGET_MAKO));
}

static inline t_target	at_fuzzel(void)
{
	return (at_named("fuzzel", TARGET_FUZZEL));
}

/* $XDG_CONFIG_HOME/mako/huewire and $XDG_CONFIG_HOME/fuzzel/huewire.ini */
static inline void	at_mpath(char *buf, size_t cap)
{
	snprintf(buf, cap, "%s/mako/huewire", getenv("XDG_CONFIG_HOME"));
}

static inline void	at_fpath(char *buf, size_t cap)
{
	snprintf(buf, cap, "%s/fuzzel/huewire.ini", getenv("XDG_CONFIG_HOME"));
}

/* mako's one action as sys/exec records it */
# define AT_MACTION "makoctl reload"

typedef t_err	(*t_at_renderfn)(const t_target_in *in, t_render *out);

/* the test's own render of s by fn, pair_side dark (apply's until g-06);
** NULL (and says why) on failure */
static inline char	*at_trender(t_at_renderfn fn, const char *what,
	const t_schemes *s, t_render *r)
{
	t_target_in	in;
	char		*buf;
	t_err		e;

	buf = malloc(AT_RENDER_CAP);
	if (buf == NULL)
		return (NULL);
	memset(&in, 0, sizeof(in));
	in.schemes = s;
	in.dir[BASE_CONFIG] = getenv("XDG_CONFIG_HOME");
	in.dir[BASE_DATA] = getenv("XDG_DATA_HOME");
	in.dir[BASE_STATE] = getenv("XDG_STATE_HOME");
	in.dir[BASE_CACHE] = getenv("XDG_CACHE_HOME");
	in.pair_side = SIDE_DARK;
	*r = render_init(buf, AT_RENDER_CAP);
	e = fn(&in, r);
	if (e != ERR_OK)
	{
		fprintf(stderr, "%s is %d, not ERR_OK (not built?)\n", what, (int)e);
		HW_CHECK(0, "the test's own render failed");
		free(buf);
		return (NULL);
	}
	return (buf);
}

/* 1 when path holds exactly fn's one rendered file of s */
static inline int	at_is_render(t_at_renderfn fn, const char *what,
	const t_schemes *s, const char *path)
{
	t_render	r;
	char		*rbuf;
	char		*got;
	size_t		len;
	int			ok;

	rbuf = at_trender(fn, what, s, &r);
	if (rbuf == NULL)
		return (0);
	got = at_read(path, &len);
	ok = r.nfiles == 1 && got != NULL && strcmp(render_path(&r, 0), path) == 0
		&& len == r.file[0].len && memcmp(got, render_data(&r, 0), len) == 0;
	free(got);
	free(rbuf);
	return (ok);
}

/* a folder <session>/bin holding nothing, or one script <tool> that
** appends "$*" to <session>/<tool>-ran and exits code; PATH is only it,
** HUEWIRE_RECORD unset */
static inline void	at_fake_path(const char *tool, int code, char *ran,
	size_t cap)
{
	char	bin[600];
	char	script[700];
	FILE	*f;

	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	mkdir(bin, 0755);
	if (tool != NULL)
	{
		snprintf(script, sizeof(script), "%s/%s", bin, tool);
		snprintf(ran, cap, "%s/%s-ran", g_hw_session, tool);
		f = fopen(script, "w");
		if (f == NULL)
			hw_skip("test setup: could not write the fake tool");
		fprintf(f, "#!/bin/sh\nprintf '%%s\\n' \"$*\" >> '%s'\nexit %d\n",
			ran, code);
		fclose(f);
		chmod(script, 0755);
	}
	setenv("PATH", bin, 1);
	unsetenv("HUEWIRE_RECORD");
}

/* ---- config, yazi, claude (g-06: B1, B6, B7) ---- */

static inline t_target	at_yazi(void)
{
	return (at_named("yazi", TARGET_YAZI));
}

static inline t_target	at_claude(void)
{
	return (at_named("claude", TARGET_CLAUDE));
}

/* writes text to $XDG_CONFIG_HOME/huewire/config.toml */
static inline void	at_write_config(const char *text)
{
	char	path[PATH_MAX_LEN];
	FILE	*f;

	snprintf(path, sizeof(path), "%s/huewire", getenv("XDG_CONFIG_HOME"));
	mkdir(path, 0755);
	strncat(path, "/config.toml", sizeof(path) - strlen(path) - 1);
	f = fopen(path, "w");
	if (f == NULL)
		hw_skip("test setup: could not write config.toml");
	fputs(text, f);
	fclose(f);
}

/* $HOME/<rel> */
static inline void	at_hpath(char *buf, size_t cap, const char *rel)
{
	snprintf(buf, cap, "%s/%s", getenv("HOME"), rel);
}

static const char	*g_at_accents[ACCENT_COUNT] = {"red", "green", "yellow",
	"blue", "magenta", "cyan"};

/* config.toml with accent blue, kde_side dark, claude_side side and
** claude_accounts = { "~/<dir[i]>" = "<col[i]>", ... }; makes $HOME/<dir[i]>
** when mk[i]; fills c as config_load must give it (by hand) */
static inline void	at_claude_config(t_config *c, t_side side, uint32_t n,
	const char *const *dir, const t_accent *col, const bool *mk)
{
	char		text[4096];
	char		path[PATH_MAX_LEN];
	uint32_t	i;
	size_t		len;

	memset(c, 0, sizeof(*c));
	c->accent = ACCENT_BLUE;
	c->kde_side = SIDE_DARK;
	c->claude_side = side;
	c->naccounts = n;
	len = (size_t)snprintf(text, sizeof(text), "accent = \"blue\"\n"
		"kde_side = \"dark\"\nclaude_side = \"%s\"\nclaude_accounts = { ",
		side == SIDE_LIGHT ? "light" : "dark");
	for (i = 0; i < n; i++)
	{
		len += (size_t)snprintf(text + len, sizeof(text) - len,
			"%s\"~/%s\" = \"%s\"", i ? ", " : "", dir[i],
			g_at_accents[col[i]]);
		at_hpath(path, sizeof(path), dir[i]);
		if (mk[i])
			mkdir(path, 0755);
		snprintf(c->account[i].dir, sizeof(c->account[i].dir), "%s", path);
		c->account[i].colour = col[i];
		c->account[i].exists = mk[i];
	}
	snprintf(text + len, sizeof(text) - len, " }\n");
	at_write_config(text);
}

/* the test's own render of s by fn with cfg (pair_side its kde_side, dark
** when cfg is NULL), dir[] every base; NULL (and says why) on failure */
static inline char	*at_crender(t_at_renderfn fn, const char *what,
	const t_schemes *s, const t_config *cfg, t_render *r)
{
	t_target_in	in;
	char		*buf;
	t_err		e;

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
	in.pair_side = cfg && cfg->kde_side == SIDE_LIGHT ? SIDE_LIGHT : SIDE_DARK;
	in.cfg = cfg;
	*r = render_init(buf, AT_RENDER_CAP);
	e = fn(&in, r);
	if (e != ERR_OK)
	{
		fprintf(stderr, "%s is %d, not ERR_OK (not built?)\n", what, (int)e);
		HW_CHECK(0, "the test's own render failed");
		free(buf);
		return (NULL);
	}
	return (buf);
}

/* "wrote <path>\n" for each of r's files whose bit is set in mask */
static inline void	at_wrote_lines(const t_render *r, unsigned mask,
	char *buf, size_t cap)
{
	uint32_t	i;
	size_t		n;

	buf[0] = '\0';
	for (i = 0; i < r->nfiles; i++)
	{
		if (!(mask & (1u << i)))
			continue ;
		n = strlen(buf);
		snprintf(buf + n, cap - n, "wrote %s\n", render_path(r, i));
	}
}

/* 1 when every one of r's files is on disk with exactly its bytes */
static inline int	at_on_disk(const t_render *r)
{
	uint32_t	i;
	char		*got;
	size_t		len;
	int			ok;

	ok = 1;
	for (i = 0; i < r->nfiles; i++)
	{
		got = at_read(render_path(r, i), &len);
		if (got == NULL || len != r->file[i].len
			|| memcmp(got, render_data(r, i), len) != 0)
		{
			fprintf(stderr, "not the render's bytes: %s\n", render_path(r, i));
			ok = 0;
		}
		free(got);
	}
	return (ok);
}

/* inode of each of r's files, then ages them all (at_age) */
static inline void	at_age_all(const t_render *r, ino_t *ino)
{
	uint32_t	i;
	struct stat	st;

	for (i = 0; i < r->nfiles; i++)
	{
		ino[i] = 0;
		if (stat(render_path(r, i), &st) == 0)
			ino[i] = st.st_ino;
		at_age(render_path(r, i));
	}
}

/* 1 when err is exactly one line, ending in a newline */
static inline int	at_one_line(const t_text *err)
{
	return (err->len > 0 && err->data[err->len - 1] == '\n'
		&& strchr(err->data, '\n') == err->data + err->len - 1);
}

/* 1 when err holds word somewhere besides inside path (which also names it) */
static inline int	at_names_besides(const char *err, const char *word,
	const char *path)
{
	char	buf[AT_ERR_CAP];
	char	*p;
	size_t	n;

	snprintf(buf, sizeof(buf), "%s", err);
	n = strlen(path);
	while (n > 0 && (p = strstr(buf, path)) != NULL)
		memset(p, '#', n);
	return (strstr(buf, word) != NULL);
}

#endif
