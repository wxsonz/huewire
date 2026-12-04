/* sys/install/install.c: each configured app made to read huewire's files,
** recorded; and put back. sys/install/CONTRACT.md */
#define _POSIX_C_SOURCE 200809L

#include "install_internal.h"
#include "../../core/text/text.h"
#include "../apply/apply.h"
#include "../config/sysconfig.h"
#include "../paths/paths.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define INSTALL_PATHS_CAP 65536

static const t_xdg	BASE_XDG[BASE_COUNT] = {
	[BASE_CONFIG] = XDG_CONFIG,
	[BASE_DATA] = XDG_DATA,
	[BASE_STATE] = XDG_STATE,
	[BASE_CACHE] = XDG_CACHE,
};

/* one row per app (FLOW-4), indexed by t_target */
static const t_app	APPS[TARGET_COUNT] = {
	[TARGET_TMUX] = {TARGET_TMUX, install_includes, install_undo_includes,
		{{BASE_CONFIG, "tmux/tmux.conf"}, {BASE_HOME, ".tmux.conf"}},
		"tmux/huewire.conf", "source-file -q "},
	[TARGET_GHOSTTY] = {TARGET_GHOSTTY, install_includes,
		install_undo_includes,
		{{BASE_CONFIG, "ghostty/config"},
		{BASE_CONFIG, "ghostty/config.ghostty"}},
		"ghostty/huewire.conf", "config-file = ?"},
	[TARGET_MAKO] = {TARGET_MAKO, install_includes, install_undo_includes,
		{{BASE_CONFIG, "mako/config"}, {0, NULL}},
		"mako/huewire", "include="},
	[TARGET_FUZZEL] = {TARGET_FUZZEL, install_includes, install_undo_includes,
		{{BASE_CONFIG, "fuzzel/fuzzel.ini"}, {0, NULL}},
		"fuzzel/huewire.ini", "include="},
	[TARGET_YAZI] = {TARGET_YAZI, install_yazi, install_undo_yazi,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_CLAUDE] = {TARGET_CLAUDE, install_claude, install_undo_claude,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_NVIM] = {TARGET_NVIM, install_nvim, NULL,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_HERMES] = {TARGET_HERMES, install_hermes, install_undo_hermes,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_SPICETIFY] = {TARGET_SPICETIFY, install_spicetify,
			install_undo_spicetify,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_KDE] = {TARGET_KDE, install_kde, install_undo_kde,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_VESKTOP] = {TARGET_VESKTOP, install_vesktop, install_undo_vesktop,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_SWAY] = {TARGET_SWAY, install_includes, install_undo_includes,
		{{BASE_CONFIG, "sway/config"}, {BASE_HOME, ".sway/config"}},
		"sway/huewire.conf", "include "},
};

static void	ctx_close(t_ctx *ctx)
{
	free(ctx->buf[0]);
	free(ctx->buf[1]);
	free(ctx->buf[2]);
}

static t_err	ctx_open(t_ctx *ctx, t_apply_log *log)
{
	const char	*home;
	t_base		b;
	size_t		k;

	ctx->log = log;
	ctx->ndir = 0;
	memset(ctx->dir, 0, sizeof(ctx->dir));
	home = getenv("HOME");
	if (home != NULL && strlen(home) < PATH_MAX_LEN)
	{
		size_t	n;

		snprintf(ctx->dir[BASE_HOME], PATH_MAX_LEN, "%s", home);
		n = strlen(ctx->dir[BASE_HOME]);
		while (n > 1 && ctx->dir[BASE_HOME][n - 1] == '/')
			ctx->dir[BASE_HOME][--n] = '\0';
	}
	for (b = BASE_CONFIG; b < BASE_COUNT; b++)
	{
		t_text	t;
		t_err	e;

		t = text_init(ctx->dir[b], PATH_MAX_LEN);
		e = paths_dir(BASE_XDG[b], &t);
		if (e != ERR_OK && e != ERR_NOT_FOUND)
			return (e);
		if (e == ERR_NOT_FOUND)
			ctx->dir[b][0] = '\0';
	}
	for (k = 0; k < 3; k++)
		ctx->buf[k] = malloc(INSTALL_BUF_CAP);
	if (ctx->buf[0] != NULL && ctx->buf[1] != NULL && ctx->buf[2] != NULL)
		return (ERR_OK);
	ctx_close(ctx);
	return (ERR_NO_SPACE);
}

static bool	names_check(const t_config *cfg, t_target *order, uint32_t *n,
	t_text *err)
{
	bool		seen[TARGET_COUNT];
	t_target	t;
	uint32_t	i;

	memset(seen, 0, sizeof(seen));
	*n = 0;
	for (i = 0; i < cfg->ntargets; i++)
	{
		if (!apply_target_named(cfg->target[i], &t))
		{
			text_putf(err, "huewire: config: unknown target '%s'\n",
				cfg->target[i]);
			return (false);
		}
		if (!seen[t])
		{
			seen[t] = true;
			order[(*n)++] = t;
		}
	}
	return (true);
}

/* single and pair paths apply_run could write for t, NUL-separated */
static t_err	target_paths(t_target t, char *pbuf, size_t pcap,
	t_text *paths)
{
	t_schemes	s[2];
	t_err		e;

	memset(s, 0, sizeof(s));
	s[0].count = 1;
	s[0].side[0] = SIDE_SINGLE;
	snprintf(s[0].scheme[0].theme_name, NAME_MAX_LEN, "t");
	s[0].scheme[0].is_dark = true;
	s[1].count = 2;
	s[1].side[0] = SIDE_LIGHT;
	s[1].side[1] = SIDE_DARK;
	snprintf(s[1].scheme[0].theme_name, NAME_MAX_LEN, "l");
	snprintf(s[1].scheme[1].theme_name, NAME_MAX_LEN, "d");
	s[1].scheme[1].is_dark = true;
	*paths = text_init(pbuf, pcap);
	e = apply_paths(t, &s[0], paths);
	if (e == ERR_OK)
		e = apply_paths(t, &s[1], paths);
	return (e);
}

/* length of the deepest base dir (HOME or XDG_*) that contains path */
static size_t	base_prefix_len(const t_ctx *ctx, const char *path)
{
	size_t	best;
	t_base	b;

	best = 0;
	for (b = BASE_HOME; b < BASE_COUNT; b++)
	{
		size_t	n;

		n = strlen(ctx->dir[b]);
		if (n > 0 && n > best && strncmp(path, ctx->dir[b], n) == 0
			&& path[n] == '/')
			best = n;
	}
	return (best);
}

static bool	dir_seen(const t_ctx *ctx, const char *dir)
{
	uint32_t	i;

	for (i = 0; i < ctx->ndir; i++)
	{
		if (strcmp(ctx->dir_miss[i], dir) == 0)
			return (true);
	}
	return (false);
}

/* B7: record each missing folder above path, up to an XDG base or HOME */
static t_err	dirs_from_path(t_ctx *ctx, const char *path)
{
	char		dir[PATH_MAX_LEN];
	size_t		best;
	char		*slash;
	struct stat	st;

	best = base_prefix_len(ctx, path);
	snprintf(dir, sizeof(dir), "%s", path);
	slash = strrchr(dir, '/');
	while (slash != NULL && (size_t)(slash - dir) > best)
	{
		*slash = '\0';
		if (lstat(dir, &st) == 0 || (errno != ENOENT && errno != ENOTDIR))
			break ;
		if (!dir_seen(ctx, dir))
		{
			if (ctx->ndir >= RECORD_DIRS_MAX)
				return (ERR_NO_SPACE);
			snprintf(ctx->dir_miss[ctx->ndir++], PATH_MAX_LEN, "%s", dir);
		}
		slash = strrchr(dir, '/');
	}
	return (ERR_OK);
}

/* B7: before t's first install, find every missing dir under its paths */
static t_err	dirs_prepare(t_target t, t_ctx *ctx, char *pbuf, size_t pcap)
{
	t_record	rec;
	t_text		paths;
	size_t		at;
	t_err		e;

	ctx->ndir = 0;
	e = record_load(apply_target_name(t), &rec);
	if (e != ERR_OK)
	{
		install_fail(ctx, t, "cannot read record", "");
		return (e);
	}
	if (rec.count > 0)
		return (ERR_OK);
	e = target_paths(t, pbuf, pcap, &paths);
	if (e != ERR_OK)
	{
		install_fail(ctx, t, "cannot list generated files", "");
		return (e);
	}
	for (at = 0; at < paths.len; at += strlen(paths.data + at) + 1)
	{
		e = dirs_from_path(ctx, paths.data + at);
		if (e != ERR_OK)
		{
			install_fail(ctx, t, "too many missing folders", "");
			return (e);
		}
	}
	return (ERR_OK);
}

static size_t	path_depth(const char *p)
{
	size_t	d;

	d = 0;
	for (; *p != '\0'; p++)
	{
		if (*p == '/')
			d++;
	}
	return (d);
}

/* B7: rmdir each recorded missing folder, deepest first; non-empty stays */
static void	remove_dirs(const t_record *rec)
{
	bool		done[RECORD_DIRS_MAX];
	uint32_t	k;

	memset(done, 0, sizeof(done));
	for (k = 0; k < rec->ndir; k++)
	{
		int			best;
		size_t		best_d;
		size_t		best_len;
		uint32_t	j;

		best = -1;
		best_d = 0;
		best_len = 0;
		for (j = 0; j < rec->ndir; j++)
		{
			size_t	d;
			size_t	len;

			if (done[j])
				continue ;
			d = path_depth(rec->dir[j]);
			len = strlen(rec->dir[j]);
			if (best < 0 || d > best_d || (d == best_d && len > best_len))
			{
				best = (int)j;
				best_d = d;
				best_len = len;
			}
		}
		if (best < 0)
			break ;
		done[best] = true;
		(void)rmdir(rec->dir[best]);
	}
}

/* B6: delete every generated file (single and pair names) and huewire* dirs */
static t_err	remove_generated(t_target t, t_ctx *ctx, char *pbuf,
	size_t pcap)
{
	t_text	paths;
	t_err	e;
	t_err	first;
	size_t	at;

	e = target_paths(t, pbuf, pcap, &paths);
	if (e != ERR_OK)
	{
		install_fail(ctx, t, "cannot list generated files", "");
		return (e);
	}
	first = ERR_OK;
	for (at = 0; at < paths.len; at += strlen(paths.data + at) + 1)
	{
		const char	*p;
		bool		was;

		p = paths.data + at;
		e = install_unlink(p, &was);
		if (e != ERR_OK)
		{
			install_fail(ctx, t, "cannot remove", p);
			if (first == ERR_OK)
				first = e;
		}
		else if (was)
			install_say(ctx, t, "removed", p);
		install_prune_huewire(p, ctx);
	}
	return (first);
}

t_err	install_run(t_apply_log *log)
{
	t_ctx		ctx;
	t_target	order[TARGETS_MAX];
	uint32_t	n;
	uint32_t	i;
	t_err		first;
	t_err		e;

	assert(log != NULL && "install_run: log is NULL");
	/* 1. load config and validate target names */
	e = config_load(&ctx.cfg, &log->err);
	if (e != ERR_OK)
	{
		if (log->err.len > 0 && log->err.data[log->err.len - 1] != '\n')
			text_put(&log->err, "\n");
		return (e);
	}
	if (!names_check(&ctx.cfg, order, &n, &log->err))
		return (ERR_BAD_INPUT);
	/* 2. resolve dirs and allocate scratch buffers */
	e = ctx_open(&ctx, log);
	if (e != ERR_OK)
	{
		text_put(&log->err, "huewire: install: out of memory\n");
		return (e);
	}
	/* 3. run each app in order; one failing never stops the rest */
	first = ERR_OK;
	for (i = 0; i < n; i++)
	{
		e = dirs_prepare(order[i], &ctx, ctx.buf[2], INSTALL_PATHS_CAP);
		if (e == ERR_OK)
			e = APPS[order[i]].install(&APPS[order[i]], &ctx);
		if (e == ERR_OK)
			e = install_ensure_record(&APPS[order[i]], &ctx);
		if (first == ERR_OK)
			first = e;
	}
	ctx_close(&ctx);
	return (first);
}

/* B6: delete <cache>/huewire/scheme.json once no app has a record left,
** and prune the then-empty huewire cache folder */
static t_err	remove_scheme_json(t_ctx *ctx)
{
	char	path[PATH_MAX_LEN];
	bool	was;
	t_err	e;

	if (!install_join(path, ctx->dir[BASE_CACHE], "huewire/scheme.json"))
		return (ERR_OK);
	e = install_unlink(path, &was);
	if (e != ERR_OK)
	{
		if (ctx->log->err.len == 0)
			text_putf(&ctx->log->err, "huewire: cannot remove %s\n", path);
		return (e);
	}
	if (was)
		text_putf(&ctx->log->out, "huewire: removed %s\n", path);
	install_prune_huewire(path, ctx);
	return (ERR_OK);
}

t_err	uninstall_run(t_apply_log *log)
{
	t_ctx		ctx;
	char		*pbuf;
	t_err		first;
	t_err		e;
	uint32_t	i;
	bool		left;

	assert(log != NULL && "uninstall_run: log is NULL");
	/* 1. resolve dirs and allocate scratch buffers */
	e = ctx_open(&ctx, log);
	pbuf = e == ERR_OK ? malloc(INSTALL_PATHS_CAP) : NULL;
	if (e != ERR_OK || pbuf == NULL)
	{
		if (e == ERR_OK)
			ctx_close(&ctx);
		text_put(&log->err, "huewire: uninstall: out of memory\n");
		return (e != ERR_OK ? e : ERR_NO_SPACE);
	}
	/* 2. every app with a record, whether in config.toml or not */
	first = ERR_OK;
	left = false;
	for (i = 0; i < TARGET_COUNT; i++)
	{
		const t_app	*app;
		const char	*name;
		t_record	rec;
		t_err		app_err;

		app = &APPS[i];
		name = apply_target_name(app->target);
		e = record_load(name, &rec);
		if (e != ERR_OK)
		{
			install_fail(&ctx, app->target, "cannot read record", "");
			left = true;
		}
		if (e != ERR_OK || rec.count == 0)
		{
			if (first == ERR_OK)
				first = e;
			continue ;
		}
		app_err = app->undo != NULL ? app->undo(app, &ctx, &rec) : ERR_OK;
		if (app_err == ERR_OK)
			app_err = remove_generated(app->target, &ctx, pbuf,
					INSTALL_PATHS_CAP);
		if (app_err == ERR_OK)
			remove_dirs(&rec);
		if (app_err == ERR_OK)
		{
			app_err = record_drop(name);
			if (app_err != ERR_OK)
				install_fail(&ctx, app->target, "cannot drop record", "");
		}
		if (app_err != ERR_OK)
			left = true;
		if (first == ERR_OK)
			first = app_err;
	}
	/* 3. delete <cache>/huewire/scheme.json once no record is left */
	if (!left)
	{
		e = remove_scheme_json(&ctx);
		if (first == ERR_OK)
			first = e;
	}
	free(pbuf);
	ctx_close(&ctx);
	return (first);
}
