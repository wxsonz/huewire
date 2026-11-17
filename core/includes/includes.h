/* core/includes/includes.h: huewire's include lines in an app's own config
** text. core/includes/CONTRACT.md */
#ifndef INCLUDES_H
# define INCLUDES_H

# include "../types.h"

/* one app's config text (text NULL: no file) and the file to include */
typedef struct s_include_in
{
	t_target	target;
	const char	*text;
	size_t		len;
	const char	*path;
}	t_include_in;

t_err	includes_add(const t_include_in *in, t_text *out);
t_err	includes_remove(const t_include_in *in, t_text *out);
bool	includes_has(const t_include_in *in);

#endif
