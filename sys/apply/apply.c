/* sys/apply/apply.c: render one target, write what changed, reload.
** sys/apply/CONTRACT.md */
#include "apply.h"
#include "../../core/fuzzel/fuzzel.h"
#include "../../core/claude/claude.h"
#include "../../core/ghostty/ghostty.h"
#include "../../core/hermes/hermes.h"
#include "../../core/kde/kde.h"
#include "../../core/mako/mako.h"
#include "../../core/nvim/nvim.h"
#include "../../core/render/render.h"
#include "../../core/scheme/scheme.h"
#include "../../core/spicetify/spicetify.h"
#include "../../core/sway/sway.h"
#include "../../core/text/text.h"
#include "../../core/tmux/tmux.h"
#include "../../core/vesktop/vesktop.h"
#include "../../core/yazi/yazi.h"
#include "../config/sysconfig.h"
#include "../de_kde/de_kde.h"
#include "../devtools/devtools.h"
#include "../exec/exec.h"
#include "../files/files.h"
#include "../library/library.h"
#include "../paths/paths.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define APPLY_RENDER_CAP ((size_t)4 * 1024 * 1024)
/* a Hermes skin or Spicetify config-xpui.ini over this is refused (B8, B9) */
#define APPLY_PREV_CAP ((size_t)1024 * 1024)
#define APPLY_PANELS_CAP ((size_t)1024 * 1024)
#define APPLY_LIVE_JS_CAP ((size_t)4096)

static const char *const	TARGET_NAMES[TARGET_COUNT] = {
	[TARGET_TMUX] = "tmux",
	[TARGET_GHOSTTY] = "ghostty",
	[TARGET_MAKO] = "mako",
	[TARGET_FUZZEL] = "fuzzel",
	[TARGET_YAZI] = "yazi",
	[TARGET_CLAUDE] = "claude",
	[TARGET_NVIM] = "nvim",
	[TARGET_HERMES] = "hermes",
	[TARGET_SPICETIFY] = "spicetify",
	[TARGET_KDE] = "kde",
	[TARGET_VESKTOP] = "vesktop",
	[TARGET_SWAY] = "sway",
};

/* BASE_HOME is $HOME, not an XDG folder: apply_run sets it itself, and
** dirs_resolve never reads this row */
static const t_xdg	BASE_XDG[BASE_COUNT] = {
	[BASE_CONFIG] = XDG_CONFIG,
	[BASE_DATA] = XDG_DATA,
	[BASE_STATE] = XDG_STATE,
	[BASE_CACHE] = XDG_CACHE,
};

bool	apply_target_named(const char *name, t_target *out)
{
	uint32_t	i;

	for (i = 0; i < TARGET_COUNT; i++)
	{
		if (strcmp(name, TARGET_NAMES[i]) == 0)
		{
			*out = (t_target)i;
			return (true);
		}
	}
	return (false);
}

/* a target's name, as apply_target_named reads it */
const char	*apply_target_name(t_target t)
{
	if ((unsigned)t >= TARGET_COUNT)
		return ("");
	return (TARGET_NAMES[t]);
}

/* the folder of every XDG base (not BASE_HOME), each in its own row of buf.
** A base with no folder (no HOME to default from) stays NULL: the target
** refuses the run if it needs that base. */
static t_err	dirs_resolve(char (*buf)[PATH_MAX_LEN], t_target_in *in)
{
	t_base	base;

	for (base = BASE_CONFIG; base < BASE_COUNT; base++)
	{
		t_text	text;
		t_err	e;

		text = text_init(buf[base], PATH_MAX_LEN);
		e = paths_dir(BASE_XDG[base], &text);
		if (e == ERR_NOT_FOUND)
			continue;
		if (e != ERR_OK)
			return (e);
		in->dir[base] = buf[base];
	}
	return (ERR_OK);
}

static t_err	target_render(t_target t, const t_target_in *in, t_render *r)
{
	switch (t)
	{
		case TARGET_TMUX:
			return (tmux_render(in, r));
		case TARGET_GHOSTTY:
			return (ghostty_render(in, r));
		case TARGET_MAKO:
			return (mako_render(in, r));
		case TARGET_FUZZEL:
			return (fuzzel_render(in, r));
		case TARGET_YAZI:
			return (yazi_render(in, r));
		case TARGET_CLAUDE:
			return (claude_render(in, r));
		case TARGET_NVIM:
			return (nvim_render(in, r));
		case TARGET_HERMES:
			return (hermes_render(in, r));
		case TARGET_SPICETIFY:
			return (spicetify_render(in, r));
		case TARGET_KDE:
			return (kde_render(in, r));
		case TARGET_VESKTOP:
			return (vesktop_render(in, r));
		case TARGET_SWAY:
			return (sway_render(in, r));
		case TARGET_COUNT:
			break;
	}
	assert(0 && "apply: not a target");
	return (ERR_BAD_INPUT);
}

/* writes every rendered file in order; a "wrote" line for each one that
** changed, and *any set when one did */
static t_err	files_put(const t_render *r, t_target t, t_apply_log *log,
					bool *any)
{
	uint32_t	i;

	for (i = 0; i < r->nfiles; i++)
	{
		const char	*path;
		bool		changed;
		t_err		e;

		path = render_path(r, i);
		changed = false;
		e = files_write(path, render_data(r, i), r->file[i].len, &changed);
		if (e != ERR_OK)
		{
			text_putf(&log->err, "huewire: %s: cannot write %s\n",
				TARGET_NAMES[t], path);
			return (e);
		}
		if (changed)
		{
			text_putf(&log->out, "wrote %s\n", path);
			*any = true;
		}
	}
	return (ERR_OK);
}

/* the words after the action's args in its err line: the real cause.
** exec_run gives ERR_OK with a status for a process that ran and exited;
** ERR_IO with a status (137) for one killed at the time limit; any other
** error with status 0 when nothing ran (recording that can't be appended
** to when HUEWIRE_RECORD is set, else the process could not start) */
static const char	*fail_cause(t_err e, int status)
{
	const char	*record;

	if (e == ERR_OK)
		return (" failed");
	if (status != 0)
		return (" timed out");
	record = getenv("HUEWIRE_RECORD");
	if (record != NULL && record[0] != '\0')
		return (" could not be recorded");
	return (" could not be started");
}

/* runs action a and says what came of it; a failure is told, never
** returned (B4): the next action still runs */
static void	action_run(const t_render *r, uint32_t a, t_target t,
				t_apply_log *log)
{
	const char	*argv[ACTION_ARGS_MAX + 1];
	int			status;
	t_err		e;

	/* 1. the arguments, NULL-terminated */
	uint32_t	k;

	for (k = 0; k < r->action[a].argc; k++)
		argv[k] = render_arg(r, a, k);
	argv[k] = NULL;
	/* 2. run it */
	status = 0;
	e = exec_run(argv, &status);
	/* 3. a missing tool, a failure, or "ran" */
	if (e == ERR_NOT_FOUND)
	{
		if (!log->reload_failed)
			text_putf(&log->err, "huewire: %s not found; %s not reloaded\n",
				argv[0], TARGET_NAMES[t]);
		log->reload_failed = true;
	}
	else if (e != ERR_OK || status != 0)
	{
		if (!log->reload_failed)
		{
			text_putf(&log->err, "huewire: %s: ", TARGET_NAMES[t]);
			exec_line(argv, &log->err);
			text_put(&log->err, fail_cause(e, status));
			text_putf(&log->err, " (exit %d)\n", status);
		}
		log->reload_failed = true;
	}
	else
	{
		text_put(&log->out, "ran ");
		exec_line(argv, &log->out);
		text_put(&log->out, "\n");
	}
}

/* reads an existing file (a Hermes skin or config-xpui.ini) into a new
** NUL-terminated buffer (*out); NULL with ERR_OK when there is no file.
** ERR_IO when it can't be read, ERR_BAD_INPUT when it is over APPLY_PREV_CAP;
** a refusal is told in log->err (B8, B9) */
static t_err	prev_read(t_target t, const char *path, char **out,
					t_apply_log *log)
{
	FILE	*f;
	char	*buf;
	size_t	n;

	/* 1. open it: a missing file is not an error */
	*out = NULL;
	f = fopen(path, "rb");
	if (f == NULL && errno == ENOENT)
		return (ERR_OK);
	if (f == NULL)
	{
		text_putf(&log->err, "huewire: %s: cannot read %s\n",
			TARGET_NAMES[t], path);
		return (ERR_IO);
	}
	/* 2. read one byte past the cap, so a file over it shows */
	buf = malloc(APPLY_PREV_CAP + 1);
	if (buf == NULL)
	{
		fclose(f);
		text_putf(&log->err, "huewire: %s: out of memory\n", TARGET_NAMES[t]);
		return (ERR_NO_SPACE);
	}
	n = fread(buf, 1, APPLY_PREV_CAP + 1, f);
	if (ferror(f))
	{
		fclose(f);
		free(buf);
		text_putf(&log->err, "huewire: %s: cannot read %s\n",
			TARGET_NAMES[t], path);
		return (ERR_IO);
	}
	fclose(f);
	if (n > APPLY_PREV_CAP)
	{
		free(buf);
		text_putf(&log->err, "huewire: %s: %s is over 1 MiB\n",
			TARGET_NAMES[t], path);
		return (ERR_BAD_INPUT);
	}
	buf[n] = '\0';
	*out = buf;
	return (ERR_OK);
}

/* the companion (B8): with one scheme and hermes_<other side>_theme set,
** that theme, built with cfg's accent, is *comp and in->companion. Not set,
** in->companion stays NULL */
static t_err	hermes_companion(t_target_in *in, t_scheme *comp,
					t_apply_log *log)
{
	const t_config	*cfg;
	const char		*side;
	const char		*name;
	t_raw			raw;
	t_err			e;

	/* 1. one scheme: the side it is not names the theme */
	cfg = in->cfg;
	if (in->schemes->count != 1)
		return (ERR_OK);
	side = "dark";
	name = cfg->hermes_dark_theme;
	if (in->schemes->scheme[0].is_dark)
	{
		side = "light";
		name = cfg->hermes_light_theme;
	}
	if (name[0] == '\0')
		return (ERR_OK);
	/* 2. load that theme, name it, and build it with cfg's accent */
	e = library_load(name, &raw);
	if (e == ERR_NOT_FOUND)
	{
		text_putf(&log->err,
			"huewire: hermes: hermes_%s_theme '%s' not found\n", side, name);
		return (e);
	}
	if (e != ERR_OK)
	{
		text_putf(&log->err,
			"huewire: hermes: cannot load hermes_%s_theme '%s'\n", side, name);
		return (e);
	}
	snprintf(raw.name, sizeof(raw.name), "%s", name);
	e = scheme_build(&raw, cfg->accent, comp);
	if (e != ERR_OK)
	{
		text_putf(&log->err,
			"huewire: hermes: cannot build hermes_%s_theme '%s'\n", side, name);
		return (e);
	}
	/* 3. it is the companion */
	in->companion = comp;
	return (ERR_OK);
}

/* hermes's inputs (B8): each skin's file into text[i] and in->prev[i], in
** config order, then the companion. A refusal is told in log->err and ends
** the run; the caller frees text */
static t_err	hermes_inputs(t_target_in *in, char *text[HERMES_SKINS_MAX],
					t_scheme *comp, t_apply_log *log)
{
	uint32_t	i;

	/* 1. each skin's file */
	for (i = 0; i < in->cfg->nskins; i++)
	{
		char	path[PATH_MAX_LEN + NAME_MAX_LEN + 16];
		t_err	e;

		snprintf(path, sizeof(path), "%s/skins/%s.yaml",
			in->cfg->skin[i].home, in->cfg->skin[i].skin);
		e = prev_read(TARGET_HERMES, path, &text[i], log);
		if (e != ERR_OK)
			return (e);
		in->prev[i] = text[i];
	}
	/* 2. the companion theme, if one is set */
	return (hermes_companion(in, comp, log));
}

/* B9: recolour a running Spotify over DevTools; a failure or no listening
** Spotify is not an error */
static t_err	spicetify_live(const t_target_in *in, t_apply_log *log)
{
	char		expr[APPLY_LIVE_JS_CAP];
	t_text		js;
	uint32_t	n;
	t_err		e;

	js = text_init(expr, sizeof(expr));
	n = 0;
	e = spicetify_live_js(in, &js);
	if (e != ERR_OK)
	{
		text_putf(&log->err, "huewire: %s: cannot render\n",
			TARGET_NAMES[TARGET_SPICETIFY]);
		return (e);
	}
	(void)devtools_evaluate(SPICETIFY_DEVTOOLS_PORT, "xpui", expr, &n);
	if (n > 0)
		text_putf(&log->out, "recoloured %u Spotify page(s) live\n",
			(unsigned)n);
	return (ERR_OK);
}

/* B10: Plasma's active scheme/style and, when shadows are off, Breeze's
** stripped panel SVGs into *panel_buf; an error ends the run */
static t_err	kde_inputs(t_target_in *in, t_kde_in *kde, char **panel_buf,
					t_apply_log *log)
{
	t_err	e;

	/* 1. read kdeglobals and plasmarc */
	memset(kde, 0, sizeof(*kde));
	*panel_buf = NULL;
	e = de_kde_read(in->dir[BASE_CONFIG], kde);
	if (e != ERR_OK)
	{
		text_putf(&log->err, "huewire: kde: cannot read KDE state\n");
		return (e);
	}
	/* 2. strip Breeze's panel SVGs when shadows are off */
	if (!in->cfg->kde_panel_shadow)
	{
		t_text	pt;

		*panel_buf = malloc(APPLY_PANELS_CAP);
		if (*panel_buf == NULL)
		{
			text_putf(&log->err, "huewire: kde: out of memory\n");
			return (ERR_NO_SPACE);
		}
		pt = text_init(*panel_buf, APPLY_PANELS_CAP);
		e = de_kde_panels(&pt, kde);
		if (e != ERR_OK)
		{
			free(*panel_buf);
			*panel_buf = NULL;
			text_putf(&log->err, "huewire: kde: cannot read Breeze panels\n");
			return (e);
		}
	}
	in->kde = kde;
	return (ERR_OK);
}

/* 1 when every rendered file under dir[BASE_DATA] already matches disk */
static bool	kde_data_same(const t_render *r, const char *data_dir)
{
	size_t		dlen;
	uint32_t	i;

	dlen = strlen(data_dir);
	for (i = 0; i < r->nfiles; i++)
	{
		const char	*path;
		bool		same;
		t_err		e;

		path = render_path(r, i);
		if (strncmp(path, data_dir, dlen) != 0 || path[dlen] != '/')
			continue ;
		same = false;
		e = files_same(path, render_data(r, i), r->file[i].len, &same);
		if (e != ERR_OK || !same)
			return (false);
	}
	return (true);
}

/* B10: render the active slot if it is a slot whose every file under
** dir[BASE_DATA] is files_same, else the other slot (A when none active) */
static t_err	kde_render_slot(const t_target_in *in, t_kde_in *kde,
					char *buf, t_render *r)
{
	int		active;
	t_err	e;

	/* 1. render the active slot, or A when no slot is active */
	active = kde_slot_of(kde->scheme);
	kde->slot = KDE_SLOT_A;
	if (active >= 0)
		kde->slot = (uint32_t)active;
	*r = render_init(buf, APPLY_RENDER_CAP);
	e = kde_render(in, r);
	if (e != ERR_OK || active < 0)
		return (e);
	/* 2. keep it when all data files match, else render the other slot */
	if (kde_data_same(r, in->dir[BASE_DATA]))
		return (ERR_OK);
	kde->slot = KDE_SLOT_A;
	if (active == KDE_SLOT_A)
		kde->slot = KDE_SLOT_B;
	*r = render_init(buf, APPLY_RENDER_CAP);
	return (kde_render(in, r));
}

/* B10: set solid-colour wallpapers when kde_wallpaper is enabled */
static void	kde_wallpaper(const t_target_in *in, t_apply_log *log)
{
	char			js_buf[APPLY_LIVE_JS_CAP];
	t_text			js;
	const t_scheme	*s;
	t_rgb			bg;
	char			hex[8];
	uint32_t		n;

	js = text_init(js_buf, sizeof(js_buf));
	if (kde_wallpaper_js(in, &js) != ERR_OK)
		return ;
	s = &in->schemes->scheme[0];
	if (in->schemes->count == 2 && in->pair_side != SIDE_LIGHT)
		s = &in->schemes->scheme[1];
	bg = s->role[ROLE_BG];
	snprintf(hex, sizeof(hex), "#%02x%02x%02x",
		(unsigned)bg.r, (unsigned)bg.g, (unsigned)bg.b);
	n = 0;
	if (de_kde_wallpaper(js_buf, hex, &n) == ERR_OK && n > 0)
		text_putf(&log->out, "wallpaper %s on %u desktop(s)\n",
			hex, (unsigned)n);
}

/* frees every prev text; free(NULL) does nothing, so unread slots are fine */
static void	skins_free(char *text[HERMES_SKINS_MAX])
{
	uint32_t	i;

	for (i = 0; i < HERMES_SKINS_MAX; i++)
		free(text[i]);
}

/* everything apply_run and apply_paths share, up to the render: the
** config, the folders, the target's inputs and the render buffer */
typedef struct s_job
{
	t_target_in	in;
	t_config	cfg;
	char		dirs[BASE_COUNT][PATH_MAX_LEN];
	char		*text[HERMES_SKINS_MAX];
	t_scheme	comp;
	t_kde_in	kde;
	char		*panel_buf;
	char		*buf;
}	t_job;

/* frees what job_open allocated; free(NULL) does nothing */
static void	job_close(t_job *job)
{
	free(job->buf);
	free(job->panel_buf);
	skins_free(job->text);
}

/* steps 1-3 and the render buffer of a run: the config (a refusal ends it,
** config_load told why), the folders, hermes/spicetify/kde's existing state,
** then the buffer. They read before any render, so a refusal writes nothing.
** On an error everything is already freed; else the caller job_closes. */
static t_err	job_open(t_job *job, t_target t, const t_schemes *s,
					t_apply_log *log)
{
	char	ini[PATH_MAX_LEN + 32];
	t_err	e;

	/* 1. the config */
	e = config_load(&job->cfg, &log->err);
	if (e != ERR_OK)
	{
		/* config_load's line has no newline; every log line ends in one */
		if (log->err.len > 0 && log->err.data[log->err.len - 1] != '\n')
			text_put(&log->err, "\n");
		return (e);
	}
	/* 2. the folders the target may use */
	memset(&job->in, 0, sizeof(job->in));
	memset(job->text, 0, sizeof(job->text));
	job->panel_buf = NULL;
	job->buf = NULL;
	job->in.schemes = s;
	job->in.cfg = &job->cfg;
	job->in.pair_side = SIDE_DARK;
	if (job->cfg.kde_side == SIDE_LIGHT)
		job->in.pair_side = SIDE_LIGHT;
	job->in.dir[BASE_HOME] = getenv("HOME");
	e = dirs_resolve(job->dirs, &job->in);
	if (e != ERR_OK)
	{
		text_putf(&log->err, "huewire: %s: cannot find its folders\n",
			TARGET_NAMES[t]);
		return (e);
	}
	/* 3. hermes, spicetify and kde read their existing state */
	e = ERR_OK;
	if (t == TARGET_HERMES)
		e = hermes_inputs(&job->in, job->text, &job->comp, log);
	else if (t == TARGET_SPICETIFY && job->in.dir[BASE_CONFIG] != NULL)
	{
		snprintf(ini, sizeof(ini), "%s/spicetify/config-xpui.ini",
			job->in.dir[BASE_CONFIG]);
		e = prev_read(t, ini, &job->text[0], log);
		job->in.prev[0] = job->text[0];
	}
	else if (t == TARGET_KDE)
		e = kde_inputs(&job->in, &job->kde, &job->panel_buf, log);
	/* 4. the render buffer */
	if (e == ERR_OK)
	{
		job->buf = malloc(APPLY_RENDER_CAP);
		if (job->buf == NULL)
		{
			text_putf(&log->err, "huewire: %s: out of memory\n",
				TARGET_NAMES[t]);
			e = ERR_NO_SPACE;
		}
	}
	if (e != ERR_OK)
		job_close(job);
	return (e);
}

/* renders the target into job->buf (kde: the slot B10 picks); a failure
** is told in log->err */
static t_err	job_render(t_job *job, t_target t, t_render *r,
					t_apply_log *log)
{
	t_err	e;

	if (t == TARGET_KDE)
		e = kde_render_slot(&job->in, &job->kde, job->buf, r);
	else
	{
		*r = render_init(job->buf, APPLY_RENDER_CAP);
		e = target_render(t, &job->in, r);
	}
	if (e != ERR_OK)
		text_putf(&log->err, "huewire: %s: cannot render\n", TARGET_NAMES[t]);
	return (e);
}

/* 1 when path is already one of paths' NUL-terminated entries */
static bool	paths_has(const t_text *paths, const char *path)
{
	size_t	at;

	for (at = 0; at < paths->len; at += strlen(paths->data + at) + 1)
		if (strcmp(paths->data + at, path) == 0)
			return (true);
	return (false);
}

/* adds each of r's file paths to paths, a NUL after each, new ones only */
static void	paths_add(t_text *paths, const t_render *r)
{
	uint32_t	i;

	for (i = 0; i < r->nfiles; i++)
	{
		const char	*path;

		path = render_path(r, i);
		if (!paths_has(paths, path))
			text_putn(paths, path, strlen(path) + 1);
	}
}

/* B11: the files apply_run would write, without writing. hermes's files are
** the user's skins: none. kde: both slots, since which one shows is decided
** by what is on disk. */
t_err	apply_paths(t_target t, const t_schemes *s, t_text *paths)
{
	char		out_buf[256];
	char		err_buf[1024];
	t_apply_log	log;
	t_job		job;
	t_render	r;
	t_err		e;

	assert(t < TARGET_COUNT && "apply_paths: not a target");
	assert(paths != NULL && "apply_paths: paths is NULL");
	/* 1. hermes lists nothing, so it reads nothing */
	if (t == TARGET_HERMES)
		return (ERR_OK);
	/* 2. the same steps as apply_run up to the render; what it would say
	** has nowhere to go */
	log.out = text_init(out_buf, sizeof(out_buf));
	log.err = text_init(err_buf, sizeof(err_buf));
	log.reload_failed = false;
	e = job_open(&job, t, s, &log);
	if (e != ERR_OK)
		return (e);
	/* 3. render and list; kde renders each slot */
	if (t == TARGET_KDE)
	{
		uint32_t	slot;

		for (slot = KDE_SLOT_A; slot <= KDE_SLOT_B && e == ERR_OK; slot++)
		{
			job.kde.slot = slot;
			r = render_init(job.buf, APPLY_RENDER_CAP);
			e = kde_render(&job.in, &r);
			if (e == ERR_OK)
				paths_add(paths, &r);
		}
	}
	else
	{
		e = job_render(&job, t, &r, &log);
		if (e == ERR_OK)
			paths_add(paths, &r);
	}
	job_close(&job);
	if (e == ERR_OK && paths->full)
		return (ERR_NO_SPACE);
	return (e);
}

t_err	apply_run(t_target t, const t_schemes *s, t_apply_log *log)
{
	t_job		job;
	t_render	r;
	bool		changed;
	bool		act;
	uint32_t	a;
	t_err		e;

	assert(t < TARGET_COUNT && "apply_run: not a target");
	assert(log != NULL && "apply_run: log is NULL");
	/* 1. the config, folders, inputs and buffer; 2. the render */
	e = job_open(&job, t, s, log);
	if (e != ERR_OK)
		return (e);
	e = job_render(&job, t, &r, log);
	/* 3. write the files; run actions when one changed or must_act */
	changed = false;
	if (e == ERR_OK)
		e = files_put(&r, t, log, &changed);
	act = changed || r.must_act;
	if (e == ERR_OK && !act)
		text_put(&log->out, "up to date\n");
	if (e == ERR_OK && act)
	{
		for (a = 0; a < r.nactions; a++)
			action_run(&r, a, t, log);
		if (t == TARGET_SPICETIFY && !log->reload_failed)
			(void)spicetify_live(&job.in, log);
		if (t == TARGET_KDE && job.cfg.kde_wallpaper)
			kde_wallpaper(&job.in, log);
	}
	job_close(&job);
	return (e);
}

/* B12: spicetify's DevTools recolour alone; no file written, no action run.
** Any other target is ERR_BAD_INPUT with nothing done. */
t_err	apply_live(t_target t, const t_schemes *s, t_apply_log *log)
{
	t_job	job;
	t_err	e;

	assert(t < TARGET_COUNT && "apply_live: not a target");
	assert(log != NULL && "apply_live: log is NULL");
	if (t != TARGET_SPICETIFY)
		return (ERR_BAD_INPUT);
	/* 1. the config, folders, inputs and buffer */
	e = job_open(&job, t, s, log);
	if (e != ERR_OK)
		return (e);
	/* 2. build spicetify_live_js and evaluate over DevTools */
	e = spicetify_live(&job.in, log);
	job_close(&job);
	return (e);
}
