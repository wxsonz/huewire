/* sys/install/install_apps.c: install and uninstall for hermes (its skin
** files are kept as they are) and kde (apply saves what Plasma showed).
** sys/install/CONTRACT.md */
#include "../install_internal.h"
#include "../../../core/text/text.h"
#include "../../apply/apply.h"
#include "../../files/files.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- hermes ---- */

/* one skin's file, recorded as it is before the first sync rewrites it */
static t_err	hermes_keep(const t_app *app, t_ctx *ctx, t_record *rec,
	const char *path)
{
	t_record_entry	*en;
	char			real[PATH_MAX_LEN];
	size_t			len;
	bool			existed;
	t_err			e;

	if (rec->count >= RECORD_ENTRIES_MAX)
		return (ERR_NO_SPACE);
	install_resolve(path, real);
	e = install_read(real, ctx->buf[0], &len, &existed);
	en = &rec->entry[rec->count];
	memset(en, 0, sizeof(*en));
	snprintf(en->path, PATH_MAX_LEN, "%s", path);
	en->existed = existed;
	en->has_orig = existed;
	if (e == ERR_OK && existed)
		e = record_keep(apply_target_name(app->target), rec->count,
				ctx->buf[0], len);
	if (e == ERR_OK)
		rec->count++;
	return (e);
}

t_err	install_hermes(const t_app *app, t_ctx *ctx)
{
	t_record	*rec;
	char		path[PATH_MAX_LEN + NAME_MAX_LEN + 16];
	uint32_t	k;
	uint32_t	kept;
	t_err		e;

	rec = malloc(sizeof(*rec));
	if (rec == NULL)
		return (ERR_NO_SPACE);
	e = record_load("hermes", rec);
	path[0] = '\0';
	kept = 0;
	for (k = 0; k < ctx->cfg.nskins && e == ERR_OK; k++)
	{
		snprintf(path, sizeof(path), "%s/skins/%s.yaml",
			ctx->cfg.skin[k].home, ctx->cfg.skin[k].skin);
		if (strlen(path) >= PATH_MAX_LEN)
			e = ERR_BAD_INPUT;
		if (e == ERR_OK && install_find(rec, path) >= 0)
			continue ;
		if (e != ERR_OK)
			break ;
		if (rec->count == 0)
			install_record_dirs(rec, ctx);
		e = hermes_keep(app, ctx, rec, path);
		if (e == ERR_OK)
			install_say(ctx, app->target, "kept as it is", path);
		kept += e == ERR_OK;
	}
	if (e == ERR_OK && kept > 0)
		e = record_save("hermes", rec);
	if (e != ERR_OK)
		install_fail(ctx, app->target, "cannot keep", path);
	else if (kept == 0)
		install_say(ctx, app->target, ctx->cfg.nskins == 0
			? "no skin in the config" : "already installed", "");
	free(rec);
	return (e);
}

/* the skin as it was: its kept bytes back, or gone when it was not there */
t_err	install_undo_hermes(const t_app *app, t_ctx *ctx, const t_record *rec)
{
	const t_record_entry	*en;
	char					real[PATH_MAX_LEN];
	t_text					out;
	t_err					first;
	t_err					e;
	uint32_t				i;

	first = ERR_OK;
	for (i = 0; i < rec->count; i++)
	{
		bool	was;

		en = &rec->entry[i];
		install_resolve(en->path, real);
		out = text_init(ctx->buf[1], INSTALL_BUF_CAP);
		e = en->existed ? record_original("hermes", i, &out) : ERR_OK;
		if (en->existed && e == ERR_OK)
			e = files_write(real, out.data, out.len, &was);
		else if (!en->existed)
			e = install_unlink(real, &was);
		if (e == ERR_OK)
			install_say(ctx, app->target, en->existed ? "restored"
				: "removed", en->path);
		else
			install_fail(ctx, app->target, "cannot put back", en->path);
		if (first == ERR_OK)
			first = e;
	}
	return (first);
}

/* ---- kde ---- */

t_err	install_kde(const t_app *app, t_ctx *ctx)
{
	return (install_marker(app, ctx, "nothing to change; huewire saves the "
			"colours Plasma shows when it first applies"));
}

/* the first line of <cache>/huewire/<file> into name; false: no file or
** nothing in it */
static bool	prev_name(t_ctx *ctx, const char *file, char *name, size_t cap)
{
	char	path[PATH_MAX_LEN];
	char	rel[64];
	size_t	len;
	bool	existed;

	snprintf(rel, sizeof(rel), "huewire/%s", file);
	if (!install_join(path, ctx->dir[BASE_CACHE], rel)
		|| install_read(path, ctx->buf[0], &len, &existed) != ERR_OK
		|| !existed)
		return (false);
	len = strcspn(ctx->buf[0], "\r\n");
	if (len >= cap)
		return (false);
	memcpy(name, ctx->buf[0], len);
	name[len] = '\0';
	return (true);
}

/* Plasma's scheme and style back first (apply saved them); a style saved as
** nothing is `default`. The saved files go with them (B6). */
t_err	install_undo_kde(const t_app *app, t_ctx *ctx, const t_record *rec)
{
	static const char *const	tool[2] = {"plasma-apply-colorscheme",
		"plasma-apply-desktoptheme"};
	static const char *const	file[2] = {"kde-previous-scheme",
		"kde-previous-style"};
	char						name[NAME_MAX_LEN];
	const char					*argv[3];
	t_err						first;
	t_err						e;
	int							i;

	(void)rec;
	first = ERR_OK;
	for (i = 0; i < 2; i++)
	{
		if (!prev_name(ctx, file[i], name, sizeof(name)))
			continue ;
		argv[0] = tool[i];
		argv[1] = name[0] != '\0' ? name : "default";
		argv[2] = NULL;
		e = install_exec(ctx, app->target, argv, NULL);
		if (e == ERR_OK)
			install_say(ctx, app->target, "put back", argv[1]);
		if (first == ERR_OK)
			first = e;
	}
	for (i = 0; i < 2 && first == ERR_OK; i++)
	{
		char	path[PATH_MAX_LEN];
		char	rel[64];
		bool	was;

		snprintf(rel, sizeof(rel), "huewire/%s", file[i]);
		if (install_join(path, ctx->dir[BASE_CACHE], rel)
			&& install_unlink(path, &was) == ERR_OK && was)
			install_prune_huewire(path, ctx);
	}
	return (first);
}

/* nvim: init.lua is never edited; record a marker so B2 and B6 know it */
t_err	install_nvim(const t_app *app, t_ctx *ctx)
{
	return (install_marker(app, ctx,
			"add colorscheme huewire to init.lua yourself"));
}
