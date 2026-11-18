/* sys/install/install_spicetify.c: Spotify's debugging port for the live
** recolour: the flag in spicetify's launch flags and in spotify.desktop.
** sys/install/CONTRACT.md */
#include "../install_internal.h"
#include "../../../core/settings/settings.h"
#include "../../../core/text/text.h"
#include "../../apply/apply.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FLAG "--remote-debugging-port=9223"
#define DESKTOP "applications/spotify.desktop"

static const char *const	KEY[3] = {"spotify_launch_flags", "current_theme",
	"color_scheme"};

/* spicetify's first-run message when config-xpui.ini didn't exist yet */
static bool	read_is_noise(const char *val)
{
	return (val[0] == '\033' || strncmp(val, "error ", 6) == 0
		|| strstr(val, " error ") != NULL);
}

/* `spicetify -n config <key>` into val (its first line); "" when nothing
** came back (HUEWIRE_RECORD runs nothing) */
static t_err	cfg_read_once(t_ctx *ctx, const char *key, char *val)
{
	const char	*argv[5];
	t_text		t;
	t_err		e;

	argv[0] = "spicetify";
	argv[1] = "-n";
	argv[2] = "config";
	argv[3] = key;
	argv[4] = NULL;
	t = text_init(val, RECORD_VALUE_LEN);
	e = install_exec(ctx, TARGET_SPICETIFY, argv, &t);
	if (e == ERR_OK && t.full)
	{
		install_fail(ctx, TARGET_SPICETIFY, "value too long:", key);
		return (ERR_NO_SPACE);
	}
	val[strcspn(val, "\r\n")] = '\0';
	return (e);
}

/* reads key, retrying once past a first-run config-generation message */
static t_err	cfg_read(t_ctx *ctx, const char *key, char *val)
{
	t_err	e;

	e = cfg_read_once(ctx, key, val);
	if (e == ERR_OK && read_is_noise(val))
		e = cfg_read_once(ctx, key, val);
	if (e == ERR_OK && read_is_noise(val))
	{
		install_fail(ctx, TARGET_SPICETIFY, "unexpected output from", key);
		return (ERR_IO);
	}
	return (e);
}

static bool	is_recording(void)
{
	const char	*rec;

	rec = getenv("HUEWIRE_RECORD");
	return (rec != NULL && rec[0] != '\0');
}

/* `spicetify -q -n config -- <key> <value> ...` (up to three pairs),
** then reads each key back to check it took */
static t_err	cfg_write(t_ctx *ctx, uint32_t n, const char *const *val)
{
	const char	*argv[12];
	char		got[RECORD_VALUE_LEN];
	uint32_t	i;
	t_err		e;

	assert(n <= 3 && "cfg_write: too many keys");
	/* 1. write every key-value pair after `--` */
	argv[0] = "spicetify";
	argv[1] = "-q";
	argv[2] = "-n";
	argv[3] = "config";
	argv[4] = "--";
	for (i = 0; i < n; i++)
	{
		argv[5 + i * 2] = KEY[i];
		argv[6 + i * 2] = val[i];
	}
	argv[5 + n * 2] = NULL;
	e = install_exec(ctx, TARGET_SPICETIFY, argv, NULL);
	/* 2. read back each key to verify it was stored */
	for (i = 0; i < n && e == ERR_OK; i++)
	{
		e = cfg_read(ctx, KEY[i], got);
		if (e == ERR_OK && !is_recording() && strcmp(got, val[i]) != 0)
		{
			install_fail(ctx, TARGET_SPICETIFY, KEY[i], "didn't take");
			return (ERR_IO);
		}
	}
	return (e);
}

/* the flags with FLAG put in (add) or taken out, into dst */
static t_err	flags_with(const char *flags, bool add, char *dst, size_t cap)
{
	t_setting_in	in;
	t_text			out;

	in = (t_setting_in){flags, strlen(flags), NULL, NULL, FLAG};
	out = text_init(dst, cap);
	return (settings_flag_list(&in, add, &out));
}

/* the change failed: the entry just added goes again */
static void	flags_unrecord(t_record *rec)
{
	rec->count--;
	if (rec->count > 0)
		(void)record_save("spicetify", rec);
	else
		(void)record_drop("spicetify");
}

/* the launch flags get FLAG; the old flags, theme and scheme are recorded
** before the change. *changed: set when it was done. */
static t_err	flags_part(t_ctx *ctx, t_record *rec, bool *changed)
{
	t_record_entry	*en;
	char			old[3][RECORD_VALUE_LEN];
	char			now[RECORD_VALUE_LEN];
	uint32_t		k;
	t_err			e;

	if (install_find(rec, "") >= 0)
		return (ERR_OK);
	e = cfg_read(ctx, KEY[0], old[0]);
	for (k = 1; k < 3 && e == ERR_OK; k++)
		e = cfg_read(ctx, KEY[k], old[k]);
	if (e == ERR_OK)
		e = flags_with(old[0], true, now, sizeof(now));
	if (e != ERR_OK || strcmp(now, old[0]) == 0)
		return (e);
	if (rec->count >= RECORD_ENTRIES_MAX)
		return (ERR_NO_SPACE);
	if (rec->count == 0)
		install_record_dirs(rec, ctx);
	en = &rec->entry[rec->count++];
	memset(en, 0, sizeof(*en));
	en->nvalue = 3;
	for (k = 0; k < 3; k++)
	{
		snprintf(en->value[k].key, RECORD_KEY_LEN, "%s", KEY[k]);
		snprintf(en->value[k].old, RECORD_VALUE_LEN, "%.*s",
			RECORD_VALUE_LEN - 1, old[k]);
		en->value[k].had = old[k][0] != '\0';
	}
	e = record_save("spicetify", rec);
	if (e == ERR_OK)
		e = cfg_write(ctx, 1, (const char *[]){now});
	if (e != ERR_OK)
		flags_unrecord(rec);
	*changed = e == ERR_OK;
	if (e == ERR_OK)
		install_say(ctx, TARGET_SPICETIFY, "set spotify_launch_flags in",
			"spicetify's config");
	return (e);
}

/* the first spotify.desktop in XDG_DATA_DIRS, read into buf[0]; false: none */
static bool	system_copy(t_ctx *ctx, size_t *len)
{
	const char	*dirs;
	char		dir[PATH_MAX_LEN];
	char		path[PATH_MAX_LEN];
	bool		existed;
	size_t		n;

	dirs = getenv("XDG_DATA_DIRS");
	if (dirs == NULL || dirs[0] == '\0')
		dirs = "/usr/local/share:/usr/share";
	for (; *dirs != '\0'; dirs += *dirs == ':')
	{
		n = strcspn(dirs, ":");
		if (n > 0 && n < sizeof(dir))
		{
			snprintf(dir, sizeof(dir), "%.*s", (int)n, dirs);
			if (install_join(path, dir, DESKTOP)
				&& install_read(path, ctx->buf[0], len, &existed) == ERR_OK
				&& existed)
				return (true);
		}
		dirs += n;
	}
	return (false);
}

/* <data>/applications/spotify.desktop gets the flag: yours, or a copy of the
** system's */
static t_err	desktop_part(const t_app *app, t_ctx *ctx, t_edit *ed,
	bool *changed)
{
	t_setting_in	in;
	char			path[PATH_MAX_LEN];
	t_err			e;

	if (!install_join(path, ctx->dir[BASE_DATA], DESKTOP))
		return (ERR_BAD_INPUT);
	e = install_edit_open(ed, app, ctx, path);
	if (e == ERR_OK && !ed->existed && !system_copy(ctx, &ed->len))
	{
		text_putf(&ctx->log->out, "spicetify: add %s to %s yourself\n", FLAG,
			path);
		return (ERR_OK);
	}
	in = (t_setting_in){ctx->buf[0], ed->len, NULL, "spotify", FLAG};
	if (e == ERR_OK)
		e = settings_exec_flag(&in, true, &ed->out);
	if (e == ERR_OK && install_edit_same(ed))
		return (ERR_OK);
	if (e == ERR_OK)
		e = install_edit_commit(ed);
	if (e == ERR_OK)
		install_say(ctx, app->target, "added " FLAG " to", path);
	*changed = e == ERR_OK;
	return (e);
}

t_err	install_spicetify(const t_app *app, t_ctx *ctx)
{
	t_edit	*ed;
	bool	changed;
	t_err	e;
	t_err	d;

	ed = malloc(sizeof(*ed));
	if (ed == NULL)
		return (ERR_NO_SPACE);
	changed = false;
	e = record_load("spicetify", &ed->rec);
	if (e != ERR_OK)
	{
		install_fail(ctx, app->target, "cannot read record", "");
		free(ed);
		return (e);
	}
	e = flags_part(ctx, &ed->rec, &changed);
	d = desktop_part(app, ctx, ed, &changed);
	if (e == ERR_OK)
		e = d;
	if (e == ERR_OK && !changed)
		install_say(ctx, app->target, "already installed", "");
	free(ed);
	return (e);
}

/* edited since install: the flag out of the Exec lines, the rest stays */
static t_err	desktop_cut(const t_undo *u, const char *in, size_t len,
	t_text *out)
{
	t_setting_in	si;

	(void)u;
	si = (t_setting_in){in, len, NULL, "spotify", FLAG};
	return (settings_exec_flag(&si, false, out));
}

/* the launch flags without FLAG (what spicetify has now, else what it had),
** and the old theme and scheme back */
static t_err	flags_undo(t_ctx *ctx, const t_record_entry *en)
{
	char		now[RECORD_VALUE_LEN];
	char		put[RECORD_VALUE_LEN];
	const char	*val[3];
	t_err		e;
	uint32_t	k;

	e = cfg_read(ctx, KEY[0], now);
	if (e == ERR_OK)
		e = flags_with(now[0] != '\0' ? now : en->value[0].old, false, put,
				sizeof(put));
	if (e != ERR_OK)
		return (e);
	val[0] = put;
	for (k = 1; k < 3; k++)
		val[k] = en->value[k].old;
	e = cfg_write(ctx, 3, val);
	if (e == ERR_OK)
		install_say(ctx, TARGET_SPICETIFY, "put back spicetify's config", "");
	return (e);
}

t_err	install_undo_spicetify(const t_app *app, t_ctx *ctx,
	const t_record *rec)
{
	t_undo		u;
	t_err		first;
	t_err		e;
	uint32_t	i;

	u = (t_undo){ctx, app, rec, 0, desktop_cut};
	first = ERR_OK;
	for (i = 0; i < rec->count; i++)
	{
		u.i = i;
		if (rec->entry[i].path[0] == '\0')
			e = rec->entry[i].nvalue == 3 ? flags_undo(ctx, &rec->entry[i])
				: ERR_OK;
		else
			e = install_undo_file(&u);
		if (e != ERR_OK)
			install_fail(ctx, app->target, "cannot put back",
				rec->entry[i].path);
		if (first == ERR_OK)
			first = e;
	}
	return (first);
}
