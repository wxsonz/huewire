/* core/tmux/tmux.h: tmux's colour files and reload.
** core/tmux/CONTRACT.md */
#ifndef TMUX_H
# define TMUX_H

# include "../types.h"

t_err	tmux_render(const t_target_in *in, t_render *out);

#endif
