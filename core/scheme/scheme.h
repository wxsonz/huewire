/* core/scheme/scheme.h: a raw theme into its role table, and its JSON.
** core/scheme/CONTRACT.md */
#ifndef SCHEME_H
# define SCHEME_H

# include "../types.h"

bool	scheme_accent(const char *name, t_accent *out);
t_err	scheme_build(const t_raw *raw, t_accent accent, t_scheme *out);
void	scheme_json(const t_schemes *s, t_text *out);

#endif
