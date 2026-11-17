/* sys/install/install_edit.c: one file install changes: read it, keep what
** it was before the first change (B1), write the new bytes.
** sys/install/CONTRACT.md */
#include "../install_internal.h"
#include "../../../core/sha256/sha256.h"
#include "../../../core/text/text.h"
#include "../../apply/apply.h"
#include "../../files/files.h"
#include <stdio.h>
#include <string.h>

/* the file at path (its symlink followed), read whole into buf[0] */
t_err	install_edit_open(t_edit *ed, const t_app *app, t_ctx *ctx,
	const char *path)
{
	t_err	e;

	ed->app = app;
	ed->ctx = ctx;
	ed->nvalue = 0;
	snprintf(ed->path, sizeof(ed->path), "%s", path);
	install_resolve(path, ed->real);
	e = install_read(ed->real, ctx->buf[0], &ed->len, &ed->existed);
	ed->out = text_init(ctx->buf[1], INSTALL_BUF_CAP);
	if (e != ERR_OK)
		install_fail(ctx, app->target, "cannot read", path);
	return (e);
}

/* the old value of key (NULL: it had none) kept for the record */
void	install_edit_old(t_edit *ed, const char *key, const char *old)
{
	t_record_value	*v;

	v = &ed->value[ed->nvalue++];
	memset(v, 0, sizeof(*v));
	snprintf(v->key, sizeof(v->key), "%s", key);
	v->had = old != NULL;
	if (old != NULL)
		snprintf(v->old, sizeof(v->old), "%s", old);
}

/* B1: record the file's first bytes before it changes (a second install
** keeps that, and only moves the digest), then write ed->out */
t_err	install_edit_commit(t_edit *ed)
{
	const char	*name;
	t_record	*rec;
	t_err		e;
	int			at;
	bool		changed;

	name = apply_target_name(ed->app->target);
	rec = &ed->rec;
	at = install_find(rec, ed->path);
	e = ERR_OK;
	if (at < 0 && rec->count >= RECORD_ENTRIES_MAX)
		e = ERR_NO_SPACE;
	if (at < 0 && e == ERR_OK)
	{
		if (rec->count == 0)
			install_record_dirs(rec, ed->ctx);
		at = (int)rec->count++;
		memset(&rec->entry[at], 0, sizeof(rec->entry[at]));
		snprintf(rec->entry[at].path, PATH_MAX_LEN, "%s", ed->path);
		rec->entry[at].existed = ed->existed;
		rec->entry[at].has_orig = ed->existed;
		rec->entry[at].nvalue = ed->nvalue;
		memcpy(rec->entry[at].value, ed->value, sizeof(ed->value));
		if (ed->existed)
			e = record_keep(name, (uint32_t)at, ed->ctx->buf[0], ed->len);
	}
	if (e == ERR_OK)
	{
		sha256_hex(ed->out.data, ed->out.len, rec->entry[at].wrote);
		e = record_save(name, rec);
	}
	if (e == ERR_OK)
		e = files_write(ed->real, ed->out.data, ed->out.len, &changed);
	if (e != ERR_OK)
		install_fail(ed->ctx, ed->app->target, "cannot install in", ed->path);
	return (e);
}

/* 1 when the new bytes are the file's own */
bool	install_edit_same(const t_edit *ed)
{
	return (ed->existed && ed->out.len == ed->len
		&& memcmp(ed->out.data, ed->ctx->buf[0], ed->len) == 0);
}

