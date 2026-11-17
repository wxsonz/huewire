/* sys/install/install.c: each configured app made to read huewire's files,
** recorded; and put back. sys/install/CONTRACT.md */
#include "install_internal.h"
#include "../../core/text/text.h"
#include "../apply/apply.h"
#include "../config/sysconfig.h"
#include "../paths/paths.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INSTALL_PATHS_CAP 65536

static const t_xdg	BASE_XDG[BASE_COUNT] = {
	[BASE_CONFIG] = XDG_CONFIG,
	[BASE_DATA] = XDG_DATA,
	[BASE_STATE] = XDG_STATE,
	[BASE_CACHE] = XDG_CACHE,
};

/* nvim: init.lua is never edited; record a marker so B2 and B6 know it */
static t_err	install_nvim(const t_app *app, t_ctx *ctx)
{
	t_record	rec;
	t_err		e;

	e = record_load("nvim", &rec);
	if (e != ERR_OK)
	{
		install_fail(ctx, app->target, "cannot read record", "");
		return (e);
	}
	if (rec.count > 0)
	{
		install_say(ctx, app->target, "already installed", "");
		return (ERR_OK);
	}
	memset(&rec, 0, sizeof(rec));
	rec.count = 1;
	e = record_save("nvim", &rec);
	if (e != ERR_OK)
		install_fail(ctx, app->target, "cannot save record", "");
	else
		install_say(ctx, app->target,
			"add colorscheme huewire to init.lua yourself", "");
	return (e);
}

/* placeholder for the apps coming in task 029 */
static t_err	install_stub(const t_app *app, t_ctx *ctx)
{
	install_say(ctx, app->target, "install not built yet", "");
	return (ERR_OK);
}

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
	[TARGET_YAZI] = {TARGET_YAZI, install_stub, NULL,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_CLAUDE] = {TARGET_CLAUDE, install_stub, NULL,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_NVIM] = {TARGET_NVIM, install_nvim, NULL,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_HERMES] = {TARGET_HERMES, install_stub, NULL,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_SPICETIFY] = {TARGET_SPICETIFY, install_stub, NULL,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
	[TARGET_KDE] = {TARGET_KDE, install_stub, NULL,
		{{0, NULL}, {0, NULL}}, NULL, NULL},
};

static t_err	ctx_open(t_ctx *ctx, t_apply_log *log)
{
	const char	*home;
	t_base		b;

	ctx->log = log;
	memset(ctx->dir, 0, sizeof(ctx->dir));
	home = getenv("HOME");
	if (home != NULL && strlen(home) < PATH_MAX_LEN)
		snprintf(ctx->dir[BASE_HOME], PATH_MAX_LEN, "%s", home);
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
	ctx->buf[0] = malloc(INSTALL_BUF_CAP);
	ctx->buf[1] = malloc(INSTALL_BUF_CAP);
	if (ctx->buf[0] != NULL && ctx->buf[1] != NULL)
		return (ERR_OK);
	free(ctx->buf[0]);
	free(ctx->buf[1]);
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

/* B6: delete every generated file (single and pair names) and huewire* dirs */
static t_err	remove_generated(t_target t, t_ctx *ctx, char *pbuf,
	size_t pcap)
{
	t_schemes	s[2];
	t_text		paths;
	t_err		e;
	t_err		first;
	size_t		at;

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
	paths = text_init(pbuf, pcap);
	e = apply_paths(t, &s[0], &paths);
	if (e == ERR_OK)
		e = apply_paths(t, &s[1], &paths);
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
		e = APPS[order[i]].install(&APPS[order[i]], &ctx);
		if (first == ERR_OK)
			first = e;
	}
	free(ctx.buf[0]);
	free(ctx.buf[1]);
	return (first);
}

t_err	uninstall_run(t_apply_log *log)
{
	t_ctx		ctx;
	char		*pbuf;
	t_err		first;
	t_err		e;
	uint32_t	i;

	assert(log != NULL && "uninstall_run: log is NULL");
	/* 1. resolve dirs and allocate scratch buffers */
	e = ctx_open(&ctx, log);
	pbuf = e == ERR_OK ? malloc(INSTALL_PATHS_CAP) : NULL;
	if (e != ERR_OK || pbuf == NULL)
	{
		if (e == ERR_OK)
		{
			free(ctx.buf[0]);
			free(ctx.buf[1]);
		}
		text_put(&log->err, "huewire: uninstall: out of memory\n");
		return (e != ERR_OK ? e : ERR_NO_SPACE);
	}
	/* 2. every app with a record, whether in config.toml or not */
	first = ERR_OK;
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
			install_fail(&ctx, app->target, "cannot read record", "");
		if (e != ERR_OK || rec.count == 0)
		{
			if (first == ERR_OK)
				first = e;
			continue ;
		}
		app_err = app->undo != NULL ? app->undo(app, &ctx, &rec) : ERR_OK;
		e = remove_generated(app->target, &ctx, pbuf, INSTALL_PATHS_CAP);
		if (app_err == ERR_OK)
			app_err = e;
		if (app_err == ERR_OK)
		{
			app_err = record_drop(name);
			if (app_err != ERR_OK)
				install_fail(&ctx, app->target, "cannot drop record", "");
		}
		if (first == ERR_OK)
			first = app_err;
	}
	free(pbuf);
	free(ctx.buf[0]);
	free(ctx.buf[1]);
	return (first);
}
