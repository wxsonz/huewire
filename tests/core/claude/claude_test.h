/* tests/core/claude/claude_test.h: helpers for core/claude's tests: schemes
** from $HW_THEMES files, a t_config of accounts made in the session, and
** gcs's claude render (gcs_ref.py render claude) to compare with.
** core/claude/CONTRACT.md */
#ifndef CLAUDE_TEST_H
# define CLAUDE_TEST_H

# include "hwtest.h"
# include <dirent.h>
# include <errno.h>
# include <sys/wait.h>
# include <unistd.h>
# include "../../../core/claude/claude.h"
# include "../../../core/render/render.h"
# include "../../../core/scheme/scheme.h"
# include "../../../core/theme/theme.h"

# define CT_BUF (1 << 20)
# define CT_PATH (2 * PATH_MAX_LEN + 256)
# define CT_THEMES_MAX 4096
# define CT_MAX_FAILS 5

static const char	*g_ct_accents[ACCENT_COUNT] = {
	"red", "green", "yellow", "blue", "magenta", "cyan"
};

static const char	*g_ct_errs[ERR_COUNT] = {
	"ERR_OK", "ERR_NOT_BUILT", "ERR_BAD_INPUT", "ERR_NOT_FOUND",
	"ERR_NO_SPACE", "ERR_IO"
};

static char	g_ct_buf[CT_BUF];
static char	*g_ct_theme[CT_THEMES_MAX];
static int	g_ct_nthemes;

static inline const char	*ct_err(t_err e)
{
	if ((unsigned)e < ERR_COUNT)
		return (g_ct_errs[e]);
	return ("(not a t_err)");
}

static inline const char	*ct_env(const char *name, const char *dflt)
{
	const char	*v;

	v = getenv(name);
	if (v == NULL || v[0] == '\0')
		return (dflt);
	return (v);
}

/* skips unless $HW_GCS/gcs/ is there (hw_need_gcs) */
static inline void	ct_need_gcs(void)
{
	char		path[CT_PATH];
	struct stat	st;

	snprintf(path, sizeof(path), "%s/gcs", ct_env("HW_GCS", ""));
	if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode))
		hw_skip("no gcs at $HW_GCS");
}

/* a whole file into malloc'd memory, NUL after it; NULL when unreadable */
static inline char	*ct_slurp(const char *path, size_t *len)
{
	FILE	*f;
	char	*s;
	long	n;

	f = fopen(path, "rb");
	if (f == NULL)
		return (NULL);
	fseek(f, 0, SEEK_END);
	n = ftell(f);
	rewind(f);
	s = malloc((size_t)n + 1);
	if (s == NULL || fread(s, 1, (size_t)n, f) != (size_t)n)
	{
		fclose(f);
		free(s);
		return (NULL);
	}
	fclose(f);
	s[n] = '\0';
	*len = (size_t)n;
	return (s);
}

static inline int	ct_write(const char *path, const char *text)
{
	FILE	*f;

	f = fopen(path, "w");
	if (f == NULL)
		return (0);
	fputs(text, f);
	return (fclose(f) == 0);
}

static inline int	ct_is_file(const struct dirent *d)
{
	char		path[CT_PATH];
	struct stat	st;

	snprintf(path, sizeof(path), "%s/%s",
		ct_env("HW_THEMES", "/usr/share/ghostty/themes"), d->d_name);
	return (stat(path, &st) == 0 && S_ISREG(st.st_mode));
}

/* every theme file in $HW_THEMES, sorted; exits 2 when there is none */
static inline void	ct_load_themes(void)
{
	struct dirent	**list;
	int				n;
	int				i;

	n = scandir(ct_env("HW_THEMES", "/usr/share/ghostty/themes"), &list,
			ct_is_file, alphasort);
	if (n <= 0)
	{
		fprintf(stderr, "claude_test: no themes in $HW_THEMES\n");
		exit(2);
	}
	for (i = 0; i < n; i++)
	{
		if (g_ct_nthemes < CT_THEMES_MAX)
			g_ct_theme[g_ct_nthemes++] = strdup(list[i]->d_name);
		free(list[i]);
	}
	free(list);
}

/* one theme file of $HW_THEMES as our scheme, built with accent */
static inline int	ct_scheme(const char *theme, t_accent accent, t_scheme *out)
{
	char	path[CT_PATH];
	char	*text;
	size_t	len;
	t_raw	*raw;
	t_err	e;

	snprintf(path, sizeof(path), "%s/%s",
		ct_env("HW_THEMES", "/usr/share/ghostty/themes"), theme);
	text = ct_slurp(path, &len);
	if (text == NULL)
	{
		fprintf(stderr, "claude_test: cannot read %s\n", path);
		return (0);
	}
	raw = calloc(1, sizeof(*raw));
	e = theme_parse(text, len, raw);
	if (e == ERR_OK)
		e = scheme_build(raw, accent, out);
	free(raw);
	free(text);
	if (e != ERR_OK)
		fprintf(stderr, "claude_test: %s: theme/scheme gives %s\n",
			theme, ct_err(e));
	return (e == ERR_OK);
}

static inline int	ct_single(const char *theme, t_accent accent, t_schemes *s)
{
	memset(s, 0, sizeof(*s));
	s->count = 1;
	s->side[0] = SIDE_SINGLE;
	return (ct_scheme(theme, accent, &s->scheme[0]));
}

static inline int	ct_pair(const char *light, const char *dark, t_accent accent,
		t_schemes *s)
{
	memset(s, 0, sizeof(*s));
	s->count = 2;
	s->side[0] = SIDE_LIGHT;
	s->side[1] = SIDE_DARK;
	return (ct_scheme(light, accent, &s->scheme[0])
		&& ct_scheme(dark, accent, &s->scheme[1]));
}

/* account k's folder name under HOME */
static inline void	ct_account_rel(int k, char *out, size_t cap)
{
	if (k == 0)
		snprintf(out, cap, ".claude");
	else
		snprintf(out, cap, ".claude-%d", k);
}

/* a config of n accounts, $HOME/<ct_account_rel(k)> wearing colour[k]; the
** folder is made (and exists set) when made[k] */
static inline void	ct_config(t_config *cfg, t_accent accent, t_side side,
		int n, const t_accent *colour, const bool *made)
{
	char	rel[64];
	int		k;

	memset(cfg, 0, sizeof(*cfg));
	cfg->accent = accent;
	cfg->kde_side = SIDE_DARK;
	cfg->claude_side = side;
	cfg->naccounts = (uint32_t)n;
	for (k = 0; k < n; k++)
	{
		ct_account_rel(k, rel, sizeof(rel));
		snprintf(cfg->account[k].dir, PATH_MAX_LEN, "%s/%s",
			getenv("HOME"), rel);
		cfg->account[k].colour = colour[k];
		cfg->account[k].exists = made[k];
		if (made[k])
			mkdir(cfg->account[k].dir, 0755);
		else
			rmdir(cfg->account[k].dir);
	}
}

/* the in every test passes: the session's folders, the config */
static inline t_target_in	ct_in(const t_schemes *s, const t_config *cfg)
{
	t_target_in	in;

	memset(&in, 0, sizeof(in));
	in.schemes = s;
	in.dir[BASE_HOME] = getenv("HOME");
	in.dir[BASE_CONFIG] = getenv("XDG_CONFIG_HOME");
	in.dir[BASE_DATA] = getenv("XDG_DATA_HOME");
	in.dir[BASE_STATE] = getenv("XDG_STATE_HOME");
	in.dir[BASE_CACHE] = getenv("XDG_CACHE_HOME");
	in.pair_side = SIDE_DARK;
	in.cfg = cfg;
	return (in);
}

/* gcs's config.toml for cfg: accent, claude_side, claude_accounts in order */
static inline int	ct_gcs_config(const t_config *cfg, const char *path)
{
	FILE		*f;
	uint32_t	k;

	f = fopen(path, "w");
	if (f == NULL)
		return (0);
	fprintf(f, "accent = \"%s\"\n", g_ct_accents[cfg->accent]);
	fprintf(f, "claude_side = \"%s\"\n",
		cfg->claude_side == SIDE_LIGHT ? "light" : "dark");
	fprintf(f, "\n[claude_accounts]\n");
	for (k = 0; k < cfg->naccounts; k++)
		fprintf(f, "\"%s\" = \"%s\"\n", cfg->account[k].dir,
			g_ct_accents[cfg->account[k].colour]);
	return (fclose(f) == 0);
}

/* $PYTHON3 -I $HW_TESTLIB/gcs_ref.py render claude <accent> $HOME <outdir>
** <theme>, with HW_GCS_CONFIG; its exit status (77: skip) */
static inline int	ct_gcs_render(const t_config *cfg, const char *theme,
		const char *outdir)
{
	char		script[CT_PATH];
	char		conf[CT_PATH];
	const char	*py;
	pid_t		pid;
	int			st;

	snprintf(conf, sizeof(conf), "%s/gcs_config.toml", g_hw_session);
	if (!ct_gcs_config(cfg, conf))
		return (2);
	setenv("HW_GCS_CONFIG", conf, 1);
	snprintf(script, sizeof(script), "%s/gcs_ref.py",
		ct_env("HW_TESTLIB", "tests/lib"));
	py = ct_env("PYTHON3", "python3");
	fflush(NULL);
	pid = fork();
	if (pid < 0)
		return (2);
	if (pid == 0)
	{
		execlp(py, py, "-I", script, "render", "claude",
			g_ct_accents[cfg->accent], getenv("HOME"), outdir, theme,
			(char *)NULL);
		_exit(127);
	}
	if (waitpid(pid, &st, 0) < 0 || !WIFEXITED(st))
		return (2);
	return (WEXITSTATUS(st));
}

/* gcs's text with our name line: ours is "huewire (`huewire set` rewrites
** this file)"; malloc'd, NULL when gcs's name line isn't there */
static inline char	*ct_as_ours(const char *gcs, size_t *len)
{
	static const char	*theirs
		= "\"name\": \"Ghostty (ghostty_colour_sync; `gcs sync` rewrites this file)\"";
	static const char	*ours
		= "\"name\": \"huewire (`huewire set` rewrites this file)\"";
	const char			*at;
	char				*s;
	size_t				head;

	at = strstr(gcs, theirs);
	if (at == NULL)
		return (NULL);
	head = (size_t)(at - gcs);
	*len = strlen(gcs) - strlen(theirs) + strlen(ours);
	s = malloc(*len + 1);
	memcpy(s, gcs, head);
	strcpy(s + head, ours);
	strcat(s, at + strlen(theirs));
	return (s);
}

/* 1 when got equals want; else prints the first differing line of both */
static inline int	ct_same(const char *what, const char *got, size_t glen,
		const char *want, size_t wlen)
{
	size_t	i;
	size_t	line;
	size_t	ls;

	line = 1;
	ls = 0;
	for (i = 0; i < glen && i < wlen && got[i] == want[i]; i++)
	{
		if (got[i] == '\n')
		{
			line++;
			ls = i + 1;
		}
	}
	if (i == glen && i == wlen)
		return (1);
	fprintf(stderr, "%s: differs at line %zu\n  got:  %.*s\n  want: %.*s\n",
		what, line,
		(int)(strcspn(got + ls, "\n") < glen - ls ? strcspn(got + ls, "\n")
			: glen - ls), got + ls,
		(int)strcspn(want + ls, "\n"), want + ls);
	return (0);
}

/* gcs_ref.py renders claude <accent> $HOME, with HW_GCS_CONFIG=conf: the
** folder holding gcs's render of every theme, into dir; its exit status
** (77: skip) */
static inline int	ct_gcs_renders(const t_config *cfg, const char *conf,
		char *dir, size_t cap)
{
	char		script[CT_PATH];
	const char	*py;
	pid_t		pid;
	ssize_t		got;
	size_t		len;
	int			fd[2];
	int			st;

	snprintf(script, sizeof(script), "%s/gcs_ref.py",
		ct_env("HW_TESTLIB", "tests/lib"));
	py = ct_env("PYTHON3", "python3");
	dir[0] = '\0';
	if (pipe(fd) != 0)
		return (2);
	fflush(NULL);
	pid = fork();
	if (pid < 0)
		return (2);
	if (pid == 0)
	{
		setenv("HW_GCS_CONFIG", conf, 1);
		dup2(fd[1], STDOUT_FILENO);
		close(fd[0]);
		close(fd[1]);
		execlp(py, py, "-I", script, "renders", "claude",
			g_ct_accents[cfg->accent], getenv("HOME"), (char *)NULL);
		_exit(127);
	}
	close(fd[1]);
	len = 0;
	while (len + 1 < cap && (got = read(fd[0], dir + len, cap - 1 - len)) > 0)
		len += (size_t)got;
	close(fd[0]);
	dir[len] = '\0';
	dir[strcspn(dir, "\n")] = '\0';
	if (waitpid(pid, &st, 0) < 0 || !WIFEXITED(st))
		return (2);
	return (WEXITSTATUS(st));
}

/* our render of (s, cfg) against gcs's files under gdir (laid out as
** gcs_ref.py lays them): every account that exists has its file, in config
** order, equal to gcs's with our file name and name; with clean, each file
** and folder of gcs's is removed once read; 1 when all is the same */
static inline int	ct_compare(const t_schemes *s, const t_config *cfg,
		const char *gdir, const char *label, int clean)
{
	char		gpath[3 * CT_PATH];
	char		want_path[CT_PATH];
	char		rel[64];
	char		what[2 * CT_PATH];
	t_target_in	in;
	t_render	out;
	t_err		e;
	uint32_t	k;
	uint32_t	nf;
	int			ok;
	char		*gcs;
	char		*want;
	size_t		glen;
	size_t		wlen;

	in = ct_in(s, cfg);
	out = render_init(g_ct_buf, sizeof(g_ct_buf));
	e = claude_render(&in, &out);
	if (e != ERR_OK)
	{
		fprintf(stderr, "%s: claude_render returns %s, want ERR_OK\n",
			label, ct_err(e));
		return (0);
	}
	ok = 1;
	if (out.nactions != 0)
	{
		fprintf(stderr, "%s: %u actions, want none\n", label, out.nactions);
		ok = 0;
	}
	nf = 0;
	for (k = 0; k < cfg->naccounts; k++)
	{
		if (!cfg->account[k].exists)
			continue ;
		ct_account_rel((int)k, rel, sizeof(rel));
		snprintf(gpath, sizeof(gpath), "%s/%s/themes/ghostty.json", gdir, rel);
		snprintf(want_path, sizeof(want_path), "%s/themes/huewire.json",
			cfg->account[k].dir);
		gcs = ct_slurp(gpath, &glen);
		if (gcs == NULL)
		{
			fprintf(stderr, "%s: gcs gave no file for %s\n", label, rel);
			ok = 0;
			continue ;
		}
		want = ct_as_ours(gcs, &wlen);
		free(gcs);
		if (clean)
			unlink(gpath);
		if (want == NULL)
		{
			fprintf(stderr, "%s: gcs's %s has no name line\n", label, rel);
			free(want);
			ok = 0;
			continue ;
		}
		if (nf >= out.nfiles)
		{
			fprintf(stderr, "%s: no file %u (%s), want it\n", label, nf,
				want_path);
			free(want);
			ok = 0;
			nf++;
			continue ;
		}
		if (strcmp(render_path(&out, nf), want_path) != 0)
		{
			fprintf(stderr, "%s: file %u is '%s', want '%s'\n", label, nf,
				render_path(&out, nf), want_path);
			ok = 0;
		}
		snprintf(what, sizeof(what), "%s: %s", label, want_path);
		if (!ct_same(what, render_data(&out, nf), out.file[nf].len, want, wlen))
			ok = 0;
		free(want);
		nf++;
		if (!clean)
			continue ;
		snprintf(gpath, sizeof(gpath), "%s/%s/themes", gdir, rel);
		rmdir(gpath);
		snprintf(gpath, sizeof(gpath), "%s/%s", gdir, rel);
		rmdir(gpath);
	}
	if (out.nfiles != nf)
	{
		fprintf(stderr, "%s: %u files, want %u\n", label, out.nfiles, nf);
		ok = 0;
	}
	return (ok);
}

/* our render of (s, cfg) against gcs's for theme (gcs's spelling), as
** ct_compare, from a render made for this one theme; 1 when all is the same */
static inline int	ct_against_gcs(const t_schemes *s, const t_config *cfg,
		const char *theme, const char *label)
{
	static int	run;
	char		outdir[600];
	int			rc;
	int			ok;

	snprintf(outdir, sizeof(outdir), "%s/gcs_out_%d", g_hw_session, run++);
	rc = ct_gcs_render(cfg, theme, outdir);
	if (rc == 77)
		hw_skip("gcs_ref.py: no gcs");
	if (rc != 0)
	{
		fprintf(stderr, "%s: gcs_ref.py render claude exits %d\n", label, rc);
		return (0);
	}
	ok = ct_compare(s, cfg, outdir, label, 1);
	rmdir(outdir);
	return (ok);
}

/* mkdir -p path; 1 when the folder is there */
static inline int	ct_mkdirs(const char *path)
{
	char		part[CT_PATH];
	struct stat	st;
	size_t		i;

	snprintf(part, sizeof(part), "%s", path);
	for (i = 1; part[i] != '\0'; i++)
	{
		if (part[i] != '/')
			continue ;
		part[i] = '\0';
		mkdir(part, 0755);
		part[i] = '/';
	}
	mkdir(part, 0755);
	return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

/* B1's account colours for rotation r: account k wears colour (k + r) */
static inline void	ct_rotation(int r, t_accent *colour, bool *made)
{
	int	k;

	for (k = 0; k < ACCENT_COUNT; k++)
	{
		colour[k] = (t_accent)((k + r) % ACCENT_COUNT);
		made[k] = true;
	}
}

/* B1 for one accent: every theme, six accounts of every colour, in an order
** that turns with the theme (6 configs, one gcs_ref.py renders each; theme i
** is checked against the config of rotation i % 6). HOME is a fixed folder
** of $HW_REF for the accent, because renders' cache is kept for one home and
** keyed by the config, which names the accounts' folders. */
static inline int	ct_every_theme(t_accent accent)
{
	t_schemes	*s;
	t_config	*cfg;
	t_accent	colour[ACCENT_COUNT];
	bool		made[ACCENT_COUNT];
	char		home[CT_PATH];
	char		conf[CT_PATH];
	char		dir[ACCENT_COUNT][CT_PATH];
	char		gdir[2 * CT_PATH];
	char		label[512];
	int			i;
	int			r;
	int			rc;
	int			fails;

	hw_session_begin();
	ct_need_gcs();
	ct_load_themes();
	if (ct_env("HW_REF", NULL) == NULL)
	{
		fprintf(stderr, "claude_test: HW_REF is not set\n");
		return (2);
	}
	snprintf(home, sizeof(home), "%s/claude-home/%s", getenv("HW_REF"),
		g_ct_accents[accent]);
	if (!ct_mkdirs(home) || setenv("HOME", home, 1) != 0)
		return (2);
	s = malloc(sizeof(*s));
	cfg = malloc(sizeof(*cfg));
	for (r = 0; r < ACCENT_COUNT; r++)
	{
		ct_rotation(r, colour, made);
		ct_config(cfg, accent, SIDE_DARK, ACCENT_COUNT, colour, made);
		snprintf(conf, sizeof(conf), "%s/gcs_config_%d.toml", g_hw_session, r);
		if (!ct_gcs_config(cfg, conf))
			return (2);
		rc = ct_gcs_renders(cfg, conf, dir[r], sizeof(dir[r]));
		if (rc == 77)
			hw_skip("gcs_ref.py: no gcs");
		if (rc != 0 || dir[r][0] == '\0')
		{
			fprintf(stderr, "gcs_ref.py renders claude %s exits %d\n",
				g_ct_accents[accent], rc);
			return (1);
		}
	}
	fails = 0;
	for (i = 0; i < g_ct_nthemes && fails < CT_MAX_FAILS; i++)
	{
		ct_rotation(i % ACCENT_COUNT, colour, made);
		ct_config(cfg, accent, SIDE_DARK, ACCENT_COUNT, colour, made);
		snprintf(label, sizeof(label), "%s, accent %s", g_ct_theme[i],
			g_ct_accents[accent]);
		snprintf(gdir, sizeof(gdir), "%s/%s", dir[i % ACCENT_COUNT],
			g_ct_theme[i]);
		if (!ct_single(g_ct_theme[i], accent, s)
			|| !ct_compare(s, cfg, gdir, label, 0))
		{
			HW_CHECK(0, label);
			fails++;
		}
	}
	if (fails >= CT_MAX_FAILS)
		fprintf(stderr, "stopped after %d failing themes\n", fails);
	free(s);
	free(cfg);
	return (hw_done());
}

#endif
