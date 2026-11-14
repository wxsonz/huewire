/* core/config/config.h: huewire's config text into a t_config.
** core/config/CONTRACT.md */
#ifndef CONFIG_H
# define CONFIG_H

# include "../types.h"

void	config_defaults(t_config *out);
t_err	config_parse(const char *text, size_t len, t_config *out,
			t_text *err);

#endif
