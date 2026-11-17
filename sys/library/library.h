/* sys/library/library.h: finds a theme by name and loads it.
** sys/library/CONTRACT.md */
#ifndef LIBRARY_H
# define LIBRARY_H

# include "../../core/types.h"

t_err	library_find(const char *name, t_text *path);
t_err	library_load(const char *name, t_raw *out);
t_err	library_list(t_text *names, uint32_t *count);

#endif
