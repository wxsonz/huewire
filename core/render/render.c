/* core/render/render.c: a target's files and reloads in one buffer.
** core/render/CONTRACT.md */
#include <string.h>
#include "render.h"
#include "../text/text.h"

/* the first error stays: a later one never replaces it */
static void	render_set_err(t_render *r, t_err e)
{
	if (r->err == ERR_OK)
		r->err = e;
}

/* text that overflowed, however it was written, fails the render */
static void	render_check_full(t_render *r)
{
	if (r->text.full)
		render_set_err(r, ERR_NO_SPACE);
}

/* appends s NUL-terminated; returns the offset of its first byte */
static size_t	render_put_cstr(t_render *r, const char *s)
{
	size_t	at;

	at = r->text.len;
	text_put(&r->text, s);
	text_putn(&r->text, "\0", 1);
	return (at);
}

t_render	render_init(char *buf, size_t cap)
{
	t_render	r;

	memset(&r, 0, sizeof(r));
	r.err = ERR_OK;
	/* text needs cap >= 1: with none, the text starts full and so stays */
	if (cap == 0)
	{
		r.text.data = buf;
		r.text.full = true;
		r.err = ERR_NO_SPACE;
		return (r);
	}
	r.text = text_init(buf, cap);
	return (r);
}

void	render_file_begin(t_render *r, const char *path)
{
	/* 1. refuse: an earlier error, a file still open, no slot left */
	if (r->err != ERR_OK)
		return ;
	if (r->open)
	{
		render_set_err(r, ERR_BAD_INPUT);
		return ;
	}
	if (r->nfiles == RENDER_FILES_MAX)
	{
		render_set_err(r, ERR_NO_SPACE);
		return ;
	}
	/* 2. the path, then the data that the target appends after it */
	t_rfile	*f;

	f = &r->file[r->nfiles];
	f->path = render_put_cstr(r, path);
	f->data = r->text.len;
	f->len = 0;
	render_check_full(r);
	if (r->err != ERR_OK)
		return ;
	r->open = true;
}

void	render_file_end(t_render *r)
{
	/* 1. refuse: no file open (an earlier error stays the error) */
	if (!r->open)
	{
		render_set_err(r, ERR_BAD_INPUT);
		return ;
	}
	/* 2. close it always; it counts only if no error came, data fitting */
	r->open = false;
	render_check_full(r);
	if (r->err != ERR_OK)
		return ;
	/* 3. its length is the bytes appended since its data began */
	t_rfile	*f;

	f = &r->file[r->nfiles];
	f->len = r->text.len - f->data;
	r->nfiles++;
}

void	render_action(t_render *r, uint32_t argc, const char *const *argv)
{
	/* 1. refuse: an earlier error, a file still open, no slot left */
	if (r->err != ERR_OK)
		return ;
	if (r->open)
	{
		render_set_err(r, ERR_BAD_INPUT);
		return ;
	}
	if (r->nactions == RENDER_ACTIONS_MAX || argc > ACTION_ARGS_MAX)
	{
		render_set_err(r, ERR_NO_SPACE);
		return ;
	}
	/* 2. each argument, NUL-terminated, copied into the text */
	t_action	*a;
	uint32_t	k;

	a = &r->action[r->nactions];
	a->argc = argc;
	for (k = 0; k < argc; k++)
	{
		a->arg[k] = render_put_cstr(r, argv[k]);
	}
	render_check_full(r);
	if (r->err != ERR_OK)
		return ;
	r->nactions++;
}

const char	*render_path(const t_render *r, uint32_t i)
{
	if (i >= r->nfiles)
		return (NULL);
	return (r->text.data + r->file[i].path);
}

const char	*render_data(const t_render *r, uint32_t i)
{
	if (i >= r->nfiles)
		return (NULL);
	return (r->text.data + r->file[i].data);
}

const char	*render_arg(const t_render *r, uint32_t a, uint32_t k)
{
	if (a >= r->nactions)
		return (NULL);
	if (k >= r->action[a].argc)
		return (NULL);
	return (r->text.data + r->action[a].arg[k]);
}
