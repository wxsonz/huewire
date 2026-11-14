/* core/render/render.h: a target's files and reloads in one buffer.
** core/render/CONTRACT.md */
#ifndef RENDER_H
# define RENDER_H

# include "../types.h"

t_render	render_init(char *buf, size_t cap);
void		render_file_begin(t_render *r, const char *path);
void		render_file_end(t_render *r);
void		render_action(t_render *r, uint32_t argc,
				const char *const *argv);
const char	*render_path(const t_render *r, uint32_t i);
const char	*render_data(const t_render *r, uint32_t i);
const char	*render_arg(const t_render *r, uint32_t a, uint32_t k);

#endif
