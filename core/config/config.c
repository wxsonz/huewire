/* core/config/config.c: stub (DESK-10); the worker fills in the bodies.
** core/config/CONTRACT.md */
#include <string.h>
#include "config.h"

void	config_defaults(t_config *out)
{
	memset(out, 0, sizeof(*out));
}

t_err	config_parse(const char *text, size_t len, t_config *out,
			t_text *err)
{
	(void)text;
	(void)len;
	(void)err;
	config_defaults(out);
	return (ERR_NOT_BUILT);
}
