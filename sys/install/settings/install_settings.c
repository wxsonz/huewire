/* sys/install/install_settings.c: install and uninstall for the apps whose
** own config holds a setting huewire sets: yazi (theme.toml's [flavor]) and
** Claude Code (settings.json's "theme"). sys/install/CONTRACT.md */
#include "../install_internal.h"
#include "../../../core/settings/settings.h"
#include "../../../core/text/text.h"
#include "../../apply/apply.h"
#include "../../state/state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLAUDE_THEME "custom:huewire"

/* ---- yazi ---- */

static const char	*const FLAVOR_KEY[2] = {"dark", "light"};

/* the flavor names core/yazi writes: a pair is huewire-dark and
** huewire-light, else huewire */
static void	yazi_names(char name[2][NAME_MAX_LEN])
{
	t_choice	c;

	c.count = 0;
	if (state_load(&c) != ERR_OK)
		c.count = 0;
	snprintf(name[0], NAME_MAX_LEN, c.count == 2 ? "huewire-dark" : "huewire");
	snprintf(name[1], NAME_MAX_LEN,
		c.count == 2 ? "huewire-light" : "huewire");
}

/* the [flavor] keys set to name[], from buf[0] to buf[2] through buf[1];
** each old value is kept in ed. out is left as buf[2]'s text. */
static t_err	yazi_render(t_edit *ed, char name[2][NAME_MAX_LEN])
{
	t_setting_in	in;
	t_text			step;
	char			old[RECORD_VALUE_LEN];
	t_text			ot;
	t_err			e;
	int				k;

	in = (t_setting_in){ed->existed ? ed->ctx->buf[0] : NULL, ed->len,
		"flavor", NULL, NULL};
	e = ERR_OK;
	for (k = 0; k < 2 && e == ERR_OK; k++)
	{
		in.key = FLAVOR_KEY[k];
		in.value = name[k];
		ot = text_init(old, sizeof(old));
		e = settings_toml_value(&in, &ot);
		install_edit_old(ed, FLAVOR_KEY[k], e == ERR_OK ? old : NULL);
		if (e == ERR_NOT_FOUND)
			e = ERR_OK;
		step = text_init(ed->ctx->buf[k == 0 ? 1 : 2], INSTALL_BUF_CAP);
		if (e == ERR_OK)
			e = settings_toml_set(&in, &step);
		in.text = step.data;
		in.len = step.len;
	}
	ed->out = step;
	return (e);
}

t_err	install_yazi(const t_app *app, t_ctx *ctx)
{
	t_edit	*ed;
	char	path[PATH_MAX_LEN];
	char	name[2][NAME_MAX_LEN];
	t_err	e;

	ed = malloc(sizeof(*ed));
	if (ed == NULL || !install_join(path, ctx->dir[BASE_CONFIG],
			"yazi/theme.toml"))
	{
		free(ed);
		return (ERR_NO_SPACE);
	}
	e = record_load("yazi", &ed->rec);
	if (e == ERR_OK)
		e = install_edit_open(ed, app, ctx, path);
	yazi_names(name);
	if (e == ERR_OK)
		e = yazi_render(ed, name);
	if (e != ERR_OK && ctx->log->err.len == 0)
		install_fail(ctx, app->target, "cannot install in", path);
	if (e == ERR_OK && install_edit_same(ed))
		install_say(ctx, app->target, "already installed", "");
	else if (e == ERR_OK)
		e = install_edit_commit(ed);
	if (e == ERR_OK && !install_edit_same(ed))
	{
		install_say(ctx, app->target, "set flavor.dark in", path);
		install_say(ctx, app->target, "set flavor.light in", path);
	}
	free(ed);
	return (e);
}

/* edited since install: the keys still huewire's get their old value back
** (or go, when they had none); the rest of the file stays */
static t_err	yazi_cut(const t_undo *u, const char *in, size_t len,
	t_text *out)
{
	const t_record_entry	*en;
	t_setting_in			si;
	t_text					step;
	char					cur[RECORD_VALUE_LEN];
	t_text					ct;
	uint32_t				k;
	t_err					e;

	en = &u->rec->entry[u->i];
	si = (t_setting_in){in, len, "flavor", NULL, NULL};
	e = ERR_OK;
	for (k = 0; k < en->nvalue && e == ERR_OK; k++)
	{
		si.key = en->value[k].key;
		ct = text_init(cur, sizeof(cur));
		e = settings_toml_value(&si, &ct);
		if (e == ERR_NOT_FOUND)
			e = ERR_OK;
		else if (e == ERR_OK && strncmp(cur, "huewire", 7) == 0)
		{
			step = text_init(si.text == u->ctx->buf[2] ? out->data
					: u->ctx->buf[2], INSTALL_BUF_CAP);
			si.value = en->value[k].had ? en->value[k].old : NULL;
			e = settings_toml_set(&si, &step);
			si.text = step.data;
			si.len = step.len;
		}
	}
	if (e == ERR_OK && si.text == out->data)
		out->len = si.len;
	else if (e == ERR_OK)
		text_putn(out, si.text, si.len);
	return (e);
}

t_err	install_undo_yazi(const t_app *app, t_ctx *ctx, const t_record *rec)
{
	t_undo		u;
	t_err		first;
	t_err		e;
	uint32_t	i;

	u = (t_undo){ctx, app, rec, 0, yazi_cut};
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

/* ---- claude ---- */

/* one account's settings.json: "theme" set to custom:huewire */
static t_err	claude_one(const t_app *app, t_ctx *ctx, const char *dir)
{
	t_edit			*ed;
	t_setting_in	in;
	char			path[PATH_MAX_LEN];
	char			old[RECORD_VALUE_LEN];
	t_text			ot;
	t_err			e;

	ed = malloc(sizeof(*ed));
	if (ed == NULL || !install_join(path, dir, "settings.json"))
	{
		free(ed);
		return (ERR_NO_SPACE);
	}
	ed->len = 0;
	ed->existed = false;
	e = record_load("claude", &ed->rec);
	if (e == ERR_OK)
		e = install_edit_open(ed, app, ctx, path);
	in = (t_setting_in){ed->existed ? ctx->buf[0] : NULL, ed->len, NULL,
		"theme", CLAUDE_THEME};
	ot = text_init(old, sizeof(old));
	if (e == ERR_OK)
		e = settings_json_string(&in, &ed->out, &ot);
	if (e == ERR_NOT_FOUND)
	{
		text_putf(&ctx->log->out, "claude: add \"theme\": \"%s\" to %s "
			"yourself\n", CLAUDE_THEME, path);
		e = ERR_OK;
	}
	else if (e == ERR_OK && strcmp(old, CLAUDE_THEME) == 0)
		install_say(ctx, app->target, "already installed", "");
	else if (e == ERR_OK)
	{
		install_edit_old(ed, "theme", old);
		e = install_edit_commit(ed);
		if (e == ERR_OK)
			install_say(ctx, app->target, "set theme in", path);
	}
	else
		install_fail(ctx, app->target, "cannot install in", path);
	free(ed);
	return (e);
}

t_err	install_claude(const t_app *app, t_ctx *ctx)
{
	uint32_t	k;
	uint32_t	n;
	t_err		first;
	t_err		e;

	n = 0;
	first = ERR_OK;
	for (k = 0; k < ctx->cfg.naccounts; k++)
	{
		if (!ctx->cfg.account[k].exists)
			continue ;
		n++;
		e = claude_one(app, ctx, ctx->cfg.account[k].dir);
		if (first == ERR_OK)
			first = e;
	}
	if (n == 0)
		install_say(ctx, app->target, "no account folder in the config", "");
	return (first);
}

/* edited since install: "theme" back to its old value when it is still
** huewire's; the rest of the file stays */
static t_err	claude_cut(const t_undo *u, const char *in, size_t len,
	t_text *out)
{
	const t_record_entry	*en;
	t_setting_in			si;
	char					cur[RECORD_VALUE_LEN];
	t_text					ct;
	t_err					e;

	en = &u->rec->entry[u->i];
	si = (t_setting_in){in, len, NULL, "theme", en->value[0].old};
	ct = text_init(cur, sizeof(cur));
	e = settings_json_string(&si, out, &ct);
	if (e == ERR_NOT_FOUND || (e == ERR_OK && strcmp(cur, CLAUDE_THEME) != 0))
	{
		out->len = 0;
		out->data[0] = '\0';
		out->full = false;
		text_putn(out, in, len);
		e = ERR_OK;
	}
	return (e);
}

t_err	install_undo_claude(const t_app *app, t_ctx *ctx, const t_record *rec)
{
	t_undo		u;
	t_err		first;
	t_err		e;
	uint32_t	i;

	u = (t_undo){ctx, app, rec, 0, claude_cut};
	first = ERR_OK;
	for (i = 0; i < rec->count; i++)
	{
		u.i = i;
		e = rec->entry[i].path[0] != '\0' && rec->entry[i].nvalue > 0
			? install_undo_file(&u) : ERR_OK;
		if (e != ERR_OK)
			install_fail(ctx, app->target, "cannot put back",
				rec->entry[i].path);
		if (first == ERR_OK)
			first = e;
	}
	return (first);
}
