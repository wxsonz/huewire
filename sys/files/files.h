/* sys/files/files.h: atomic writes of generated files, only on change.
** sys/files/CONTRACT.md */
#ifndef FILES_H
# define FILES_H

# include "../../core/types.h"

t_err	files_write(const char *path, const char *data, size_t len,
			bool *changed);
t_err	files_same(const char *path, const char *data, size_t len,
			bool *same);

#endif
