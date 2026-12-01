/* sys/install/settings/install_vesktop.c: Vesktop's Vencord settings.json
** made to list huewire's theme in "enabledThemes"; and put back.
** sys/install/settings/CONTRACT.md */
#include "../install_internal.h"
#include "../../../core/text/text.h"
#include "../../../core/vesktop/vesktop.h"
#include "../../apply/apply.h"
#include <stdlib.h>
#include <string.h>

/* Vencord's settings, under the config folder */
#define VESKTOP_SETTINGS "vesktop/settings/settings.json"

/* what to tell when the list was or can't be changed */
static void	vesktop_tell(t_ctx *ctx, const char *path, t_err e)
{
	if (e == ERR_NOT_FOUND)
		text_putf(&ctx->log->out, "vesktop: add \"%s\" to enabledThemes in "
			"%s yourself (or turn huewire on in Vesktop's Settings > "
			"Themes)\n", VESKTOP_THEME, path);
	else if (e == ERR_OK)
	{
		install_say(ctx, TARGET_VESKTOP, "set enabledThemes in", path);
		text_putf(&ctx->log->out, "vesktop: restart Vesktop if it is "
			"running\n");
	}
	else
		install_fail(ctx, TARGET_VESKTOP, "cannot install in", path);
}

t_err	install_vesktop(const t_app *app, t_ctx *ctx)
{
	t_edit	*ed;
	char	path[PATH_MAX_LEN];
	t_err	e;

	ed = malloc(sizeof(*ed));
	if (ed == NULL || !install_join(path, ctx->dir[BASE_CONFIG],
			VESKTOP_SETTINGS))
	{
		free(ed);
		return (ERR_NO_SPACE);
	}
	ed->len = 0;
	ed->existed = false;
	e = record_load("vesktop", &ed->rec);
	if (e == ERR_OK)
		e = install_edit_open(ed, app, ctx, path);
	if (e != ERR_OK)
	{
		free(ed);
		return (e);
	}
	e = vesktop_enable(ed->existed ? ctx->buf[0] : NULL, ed->len, true,
			&ed->out);
	if (e == ERR_OK && install_edit_same(ed))
		install_say(ctx, app->target, "already installed", "");
	else if (e == ERR_OK)
	{
		e = install_edit_commit(ed);
		if (e == ERR_OK)
			vesktop_tell(ctx, path, e);
	}
	else
		vesktop_tell(ctx, path, e);
	free(ed);
	return (e == ERR_NOT_FOUND ? ERR_OK : e);
}

/* edited since install: only huewire's entry taken out of the list */
static t_err	vesktop_cut(const t_undo *u, const char *in, size_t len,
	t_text *out)
{
	t_err	e;

	(void)u;
	e = vesktop_enable(in, len, false, out);
	if (e == ERR_NOT_FOUND || e == ERR_BAD_INPUT)
	{
		out->len = 0;
		out->data[0] = '\0';
		out->full = false;
		text_putn(out, in, len);
		e = ERR_OK;
	}
	return (e);
}

t_err	install_undo_vesktop(const t_app *app, t_ctx *ctx, const t_record *rec)
{
	t_undo		u;
	t_err		first;
	t_err		e;
	uint32_t	i;

	u = (t_undo){ctx, app, rec, 0, vesktop_cut};
	first = ERR_OK;
	for (i = 0; i < rec->count; i++)
	{
		u.i = i;
		e = rec->entry[i].path[0] != '\0' ? install_undo_file(&u) : ERR_OK;
		if (e != ERR_OK)
			install_fail(ctx, app->target, "cannot put back",
				rec->entry[i].path);
		if (first == ERR_OK)
			first = e;
	}
	return (first);
}
