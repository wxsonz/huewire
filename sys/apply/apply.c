/* sys/apply/apply.c: render one target, write what changed, reload.
** sys/apply/CONTRACT.md */
#include "apply.h"
#include "../../core/fuzzel/fuzzel.h"
#include "../../core/claude/claude.h"
#include "../../core/ghostty/ghostty.h"
#include "../../core/mako/mako.h"
#include "../../core/nvim/nvim.h"
#include "../../core/render/render.h"
#include "../../core/text/text.h"
#include "../../core/tmux/tmux.h"
#include "../../core/yazi/yazi.h"
#include "../config/sysconfig.h"
#include "../exec/exec.h"
#include "../files/files.h"
#include "../paths/paths.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define APPLY_RENDER_CAP ((size_t)4 * 1024 * 1024)

static const char *const	TARGET_NAMES[TARGET_COUNT] = {
	[TARGET_TMUX] = "tmux",
	[TARGET_GHOSTTY] = "ghostty",
	[TARGET_MAKO] = "mako",
	[TARGET_FUZZEL] = "fuzzel",
	[TARGET_YAZI] = "yazi",
	[TARGET_CLAUDE] = "claude",
	[TARGET_NVIM] = "nvim",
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
		text_putf(&log->err, "huewire: %s not found; %s not reloaded\n",
			argv[0], TARGET_NAMES[t]);
		log->reload_failed = true;
	}
	else if (e != ERR_OK || status != 0)
	{
		text_putf(&log->err, "huewire: %s: ", TARGET_NAMES[t]);
		exec_line(argv, &log->err);
		text_putf(&log->err, " failed (exit %d)\n", status);
		log->reload_failed = true;
	}
	else
	{
		text_put(&log->out, "ran ");
		exec_line(argv, &log->out);
		text_put(&log->out, "\n");
	}
}

t_err	apply_run(t_target t, const t_schemes *s, t_apply_log *log)
{
	t_target_in	in;
	t_config	cfg;
	char		dirs[BASE_COUNT][PATH_MAX_LEN];
	char		*buf;
	t_render	r;
	t_err		e;

	assert(t < TARGET_COUNT && "apply_run: not a target");
	assert(log != NULL && "apply_run: log is NULL");
	/* 1. the config: a refusal ends the run, config_load told why */
	e = config_load(&cfg, &log->err);
	if (e != ERR_OK)
	{
		/* config_load's line has no newline; every log line ends in one */
		if (log->err.len > 0 && log->err.data[log->err.len - 1] != '\n')
			text_put(&log->err, "\n");
		return (e);
	}
	/* 2. the folders the target may use */
	memset(&in, 0, sizeof(in));
	in.schemes = s;
	in.cfg = &cfg;
	in.pair_side = SIDE_DARK;
	if (cfg.kde_side == SIDE_LIGHT)
		in.pair_side = SIDE_LIGHT;
	in.dir[BASE_HOME] = getenv("HOME");
	e = dirs_resolve(dirs, &in);
	if (e != ERR_OK)
	{
		text_putf(&log->err, "huewire: %s: cannot find its folders\n",
			TARGET_NAMES[t]);
		return (e);
	}
	/* 3. render into a buffer that is freed on every path below */
	buf = malloc(APPLY_RENDER_CAP);
	if (buf == NULL)
	{
		text_putf(&log->err, "huewire: %s: out of memory\n", TARGET_NAMES[t]);
		return (ERR_NO_SPACE);
	}
	r = render_init(buf, APPLY_RENDER_CAP);
	e = target_render(t, &in, &r);
	if (e != ERR_OK)
		text_putf(&log->err, "huewire: %s: cannot render\n", TARGET_NAMES[t]);
	/* 4. write the files, and only when one changed reload */
	bool		changed;
	uint32_t	a;

	changed = false;
	if (e == ERR_OK)
		e = files_put(&r, t, log, &changed);
	if (e == ERR_OK && !changed)
		text_put(&log->out, "up to date\n");
	if (e == ERR_OK && changed)
	{
		for (a = 0; a < r.nactions; a++)
			action_run(&r, a, t, log);
	}
	free(buf);
	return (e);
}
