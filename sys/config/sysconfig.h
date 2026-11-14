/* sys/config/sysconfig.h: the user's config file, folders resolved.
** sys/config/CONTRACT.md */
#ifndef SYSCONFIG_H
# define SYSCONFIG_H

# include "../../core/types.h"

t_err	config_load(t_config *out, t_text *err);

#endif
