/* sys/install/install_includes.c: install and uninstall for the apps whose
** own config takes one include line: tmux, ghostty, mako, fuzzel, sway.
** sys/install/CONTRACT.md */
#include "install_internal.h"
#include "../../core/includes/includes.h"
#include "../../core/sha256/sha256.h"
#include "../../core/text/text.h"
#include "../apply/apply.h"
#include "../files/files.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static bool	file_pick(const t_app *app, const t_ctx *ctx,
	const t_record *rec, char *path)
{
	struct stat	st;
	uint32_t	i;
	bool		ok;

	if (rec->count > 0 && rec->entry[0].path[0] != '\0')
	{
		snprintf(path, PATH_MAX_LEN, "%s", rec->entry[0].path);
		return (true);
	}
	for (i = 0; i < 2 && app->file[i].rel != NULL; i++)
	{
		ok = install_join(path, ctx->dir[app->file[i].base],
				app->file[i].rel);
		if (ok && stat(path, &st) == 0)
			return (true);
	}
	return (install_join(path, ctx->dir[app->file[0].base],
			app->file[0].rel));
}

/* B1: save original bytes (if any), missing dirs, and sha256 of what install
** leaves */
static t_err	first_record(const t_ctx *ctx, const char *path,
	const t_include_in *in, const t_text *out)
{
	const char	*name;
	t_record	rec;
	t_err		e;

	name = apply_target_name(in->target);
	memset(&rec, 0, sizeof(rec));
	rec.count = 1;
	install_record_dirs(&rec, ctx);
	snprintf(rec.entry[0].path, PATH_MAX_LEN, "%s", path);
	rec.entry[0].existed = (in->text != NULL);
	rec.entry[0].has_orig = (in->text != NULL);
	sha256_hex(out->data, out->len, rec.entry[0].wrote);
	e = ERR_OK;
	if (in->text != NULL)
		e = record_keep(name, 0, in->text, in->len);
	if (e == ERR_OK)
		e = record_save(name, &rec);
	return (e);
}

t_err	install_includes(const t_app *app, t_ctx *ctx)
{
	char			path[PATH_MAX_LEN];
	char			real[PATH_MAX_LEN];
	char			inc[PATH_MAX_LEN];
	t_record		rec;
	t_include_in	in;
	t_text			out;
	size_t			len;
	bool			existed;
	bool			changed;
	t_err			e;

	/* 1. load record, pick file and read it */
	path[0] = '\0';
	e = record_load(apply_target_name(app->target), &rec);
	if (e == ERR_OK && (!file_pick(app, ctx, &rec, path)
			|| !install_join(inc, ctx->dir[BASE_CONFIG], app->include)))
		e = ERR_BAD_INPUT;
	if (e == ERR_OK)
	{
		install_resolve(path, real);
		e = install_read(real, ctx->buf[0], &len, &existed);
	}
	/* 2. render new bytes; record before first change (B1); check B2 */
	in = (t_include_in){app->target, existed ? ctx->buf[0] : NULL, len, inc};
	out = text_init(ctx->buf[1], INSTALL_BUF_CAP);
	if (e == ERR_OK)
		e = includes_add(&in, &out);
	if (e == ERR_OK && rec.count == 0)
		e = first_record(ctx, path, &in, &out);
	if (e != ERR_OK)
	{
		install_fail(ctx, app->target, "cannot install in", path);
		return (e);
	}
	if (includes_has(&in))
	{
		install_say(ctx, app->target, "already installed", "");
		return (ERR_OK);
	}
	e = files_write(real, out.data, out.len, &changed);
	if (e != ERR_OK)
		install_fail(ctx, app->target, "cannot write", real);
	else
		text_putf(&ctx->log->out, "%s: added %s%s to %s\n",
			apply_target_name(app->target), app->prefix, inc, path);
	return (e);
}

static t_err	undo_file(const t_app *app, t_ctx *ctx, const t_record *rec,
	uint32_t i)
{
	const t_record_entry	*en;
	char					real[PATH_MAX_LEN];
	char					inc[PATH_MAX_LEN];
	char					hex[65];
	t_include_in			in;
	t_text					out;
	size_t					len;
	bool					existed;
	bool					changed;
	bool					was;
	t_err					e;

	en = &rec->entry[i];
	install_resolve(en->path, real);
	e = install_read(real, ctx->buf[0], &len, &existed);
	if (e != ERR_OK || !existed)
		return (e);
	sha256_hex(ctx->buf[0], len, hex);
	out = text_init(ctx->buf[1], INSTALL_BUF_CAP);
	if (strcmp(hex, en->wrote) == 0 && !en->existed)
	{
		e = install_unlink(real, &was);
		if (e == ERR_OK && was)
			install_say(ctx, app->target, "removed", en->path);
		return (e);
	}
	if (strcmp(hex, en->wrote) == 0 && en->has_orig)
	{
		e = record_original(apply_target_name(app->target), i, &out);
		if (e == ERR_OK)
			e = files_write(real, out.data, out.len, &changed);
		if (e == ERR_OK)
			install_say(ctx, app->target, "restored", en->path);
		return (e);
	}
	if (!install_join(inc, ctx->dir[BASE_CONFIG], app->include))
		return (ERR_BAD_INPUT);
	in = (t_include_in){app->target, ctx->buf[0], len, inc};
	e = includes_remove(&in, &out);
	if (e == ERR_OK)
		e = files_write(real, out.data, out.len, &changed);
	if (e == ERR_OK)
		text_putf(&ctx->log->out, "%s: %s changed since install: took out "
			"huewire's lines only\n", apply_target_name(app->target), en->path);
	return (e);
}

t_err	install_undo_includes(const t_app *app, t_ctx *ctx,
	const t_record *rec)
{
	uint32_t	i;
	t_err		first;
	t_err		e;

	first = ERR_OK;
	for (i = 0; i < rec->count; i++)
	{
		if (rec->entry[i].path[0] == '\0')
			continue ;
		e = undo_file(app, ctx, rec, i);
		if (e != ERR_OK)
			install_fail(ctx, app->target, "cannot put back",
				rec->entry[i].path);
		if (first == ERR_OK)
			first = e;
	}
	return (first);
}
