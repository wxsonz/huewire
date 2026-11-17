/* core/settings/settings_str.h: quoted strings and text lines, shared
** inside this folder (not published): JSON's and TOML's basic strings
** escape alike. */
#ifndef SETTINGS_STR_H
# define SETTINGS_STR_H

# include "settings.h"

/* s[0..n) as a quoted string: " and \ and control bytes escaped, every
** other byte (UTF-8 too) kept */
void	settings_put_quoted(t_text *t, const char *s, size_t n);

/* the bytes between a string's quotes, unescaped (\n, \uXXXX ...) */
void	settings_put_unquoted(t_text *t, const char *s, size_t n);

/* the start of the line after the one at `at`; *end is where its text
** stops (before its \r\n or \n) */
size_t	settings_line_next(const t_setting_in *in, size_t at, size_t *end);

#endif
