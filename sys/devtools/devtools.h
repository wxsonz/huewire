/* sys/devtools/devtools.h: run one expression in a local Chromium app's
** pages over the DevTools protocol, or record it. sys/devtools/CONTRACT.md */
#ifndef DEVTOOLS_H
# define DEVTOOLS_H

# include "../../core/types.h"

t_err	devtools_evaluate(uint16_t port, const char *match, const char *expr,
			uint32_t *ok_pages);

#endif
