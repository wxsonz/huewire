/* sys/state/state.h: what the user chose, kept between runs.
** sys/state/CONTRACT.md */
#ifndef STATE_H
# define STATE_H

# include "../../core/types.h"

t_err	state_load(t_choice *out);
t_err	state_save(const t_choice *c);

#endif
