/* sys/apply/apply.c: render one target, write what changed, reload.
** sys/apply/CONTRACT.md */
#include "apply.h"
#include "../../core/render/render.h"
#include "../../core/text/text.h"
#include "../../core/tmux/tmux.h"
#include "../exec/exec.h"
#include "../files/files.h"
#include "../paths/paths.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define APPLY_RENDER_CAP ((size_t)4 * 1024 * 1024)

/* besides A-Za-z0-9, the bytes an argument may hold without quotes: the
** same set sys/exec records with */
static const char	PLAIN_PUNCT[] = "_-./=:,@%+";

static const char *const	TARGET_NAMES[TARGET_COUNT] = {
	[TARGET_TMUX] = "tmux",
};

/* BASE_HOME has no folder until g-06: dirs_resolve never reads this row */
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

/* the folder of every base but BASE_HOME, each in its own row of buf.
** A base with no folder (no HOME to default from) stays NULL: the target
** refuses the run if it needs that base. */
static t_err	dirs_resolve(char (*buf)[PATH_MAX_LEN], t_target_in *in)
{
	t_base	base;
	t_text	text;
	t_err	e;

	for (base = BASE_CONFIG; base < BASE_COUNT; base++)
	{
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
	const char	*path;
	bool		changed;
	t_err		e;

	for (i = 0; i < r->nfiles; i++)
	{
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

static bool	arg_is_plain(const char *arg)
{
	size_t	i;

	if (arg[0] == '\0')
		return (false);
	for (i = 0; arg[i] != '\0'; i++)
	{
		if (arg[i] >= 'A' && arg[i] <= 'Z')
			continue;
		if (arg[i] >= 'a' && arg[i] <= 'z')
			continue;
		if (arg[i] >= '0' && arg[i] <= '9')
			continue;
		if (strchr(PLAIN_PUNCT, arg[i]) == NULL)
			return (false);
	}
	return (true);
}

/* appends arg as sys/exec records it: as is when plain, else in '...'
** with each ' written '\'' */
static void	arg_put(t_text *t, const char *arg)
{
	size_t	i;

	if (arg_is_plain(arg))
	{
		text_put(t, arg);
		return ;
	}
	text_put(t, "'");
	for (i = 0; arg[i] != '\0'; i++)
	{
		if (arg[i] == '\'')
			text_put(t, "'\\''");
		else
			text_putn(t, arg + i, 1);
	}
	text_put(t, "'");
}

/* appends the arguments, one space between them */
static void	argv_put(t_text *t, const char *const *argv)
{
	size_t	i;

	for (i = 0; argv[i] != NULL; i++)
	{
		if (i > 0)
			text_put(t, " ");
		arg_put(t, argv[i]);
	}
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
		text_putf(&log->err, "huewire: %s not found; not reloaded\n",
			argv[0]);
		log->reload_failed = true;
	}
	else if (e != ERR_OK || status != 0)
	{
		text_putf(&log->err, "huewire: %s: ", TARGET_NAMES[t]);
		argv_put(&log->err, argv);
		text_putf(&log->err, " failed (exit %d)\n", status);
		log->reload_failed = true;
	}
	else
	{
		text_put(&log->out, "ran ");
		argv_put(&log->out, argv);
		text_put(&log->out, "\n");
	}
}

t_err	apply_run(t_target t, const t_schemes *s, t_apply_log *log)
{
	char		dirs[BASE_COUNT][PATH_MAX_LEN];
	t_target_in	in;
	char		*buf;
	t_render	r;
	t_err		e;
	bool		changed;

	assert(t < TARGET_COUNT && "apply_run: not a target");
	assert(log != NULL && "apply_run: log is NULL");
	/* 1. the folders the target may use */
	memset(&in, 0, sizeof(in));
	in.schemes = s;
	e = dirs_resolve(dirs, &in);
	if (e != ERR_OK)
	{
		text_putf(&log->err, "huewire: %s: cannot find its folders\n",
			TARGET_NAMES[t]);
		return (e);
	}
	/* 2. render into a buffer that is freed on every path below */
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
	/* 3. write the files, and only when one changed reload */
	changed = false;
	if (e == ERR_OK)
		e = files_put(&r, t, log, &changed);
	if (e == ERR_OK && !changed)
		text_put(&log->out, "up to date\n");
	if (e == ERR_OK && changed)
	{
		uint32_t	a;

		for (a = 0; a < r.nactions; a++)
			action_run(&r, a, t, log);
	}
	free(buf);
	return (e);
}
