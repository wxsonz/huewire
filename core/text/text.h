/* core/text/text.h: text built into a caller's fixed buffer.
** core/text/CONTRACT.md */
#ifndef TEXT_H
# define TEXT_H

# include "../types.h"

t_text	text_init(char *buf, size_t cap);
void	text_put(t_text *t, const char *s);
void	text_putn(t_text *t, const char *s, size_t n);
void	text_putf(t_text *t, const char *fmt, ...)
		__attribute__((format(printf, 2, 3)));
void	text_put_json(t_text *t, const char *s);
void	text_put_hex(t_text *t, t_rgb c);

#endif
