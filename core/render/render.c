/* core/render/render.c: stub (DESK-10); the worker fills in the bodies.
** core/render/CONTRACT.md */
#include <string.h>
#include "render.h"

t_render	render_init(char *buf, size_t cap)
{
	t_render	r;

	memset(&r, 0, sizeof(r));
	r.text.data = buf;
	r.text.cap = cap;
	r.err = ERR_NOT_BUILT;
	return (r);
}

void	render_file_begin(t_render *r, const char *path)
{
	(void)path;
	r->err = ERR_NOT_BUILT;
}

void	render_file_end(t_render *r)
{
	r->err = ERR_NOT_BUILT;
}

void	render_action(t_render *r, uint32_t argc, const char *const *argv)
{
	(void)argc;
	(void)argv;
	r->err = ERR_NOT_BUILT;
}

const char	*render_path(const t_render *r, uint32_t i)
{
	(void)r;
	(void)i;
	return (NULL);
}

const char	*render_data(const t_render *r, uint32_t i)
{
	(void)r;
	(void)i;
	return (NULL);
}

const char	*render_arg(const t_render *r, uint32_t a, uint32_t k)
{
	(void)r;
	(void)a;
	(void)k;
	return (NULL);
}
