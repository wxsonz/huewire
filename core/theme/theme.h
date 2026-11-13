/* core/theme/theme.h: a Ghostty theme file's text into its raw colours.
** core/theme/CONTRACT.md */
#ifndef THEME_H
# define THEME_H

# include "../types.h"

t_err	theme_parse(const char *text, size_t len, t_raw *out);

#endif
