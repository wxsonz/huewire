/* core/nvim/nvim.h: nvim's palette, loader and reload stamp.
** core/nvim/CONTRACT.md */
#ifndef NVIM_H
# define NVIM_H

# include "../types.h"

t_err	nvim_render(const t_target_in *in, t_render *out);
t_rgb	nvim_group_fg(const t_scheme *s, const char *group);

#endif
