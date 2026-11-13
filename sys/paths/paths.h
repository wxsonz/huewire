/* sys/paths/paths.h: the XDG base directories, with the spec's defaults.
** sys/paths/CONTRACT.md */
#ifndef PATHS_H
# define PATHS_H

# include "../../core/types.h"

typedef enum e_xdg
{
	XDG_CONFIG,
	XDG_DATA,
	XDG_STATE,
	XDG_CACHE,
	XDG_RUNTIME,
	XDG_COUNT
}	t_xdg;

t_err	paths_dir(t_xdg kind, t_text *out);
t_err	paths_data_dirs(t_text *out);

#endif
