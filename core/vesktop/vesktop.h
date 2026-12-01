/* core/vesktop/vesktop.h: Discord's colours in Vesktop, through a Vencord
** theme. core/vesktop/CONTRACT.md */
#ifndef VESKTOP_H
# define VESKTOP_H

# include "../types.h"

/* the theme's file name in <config>/vesktop/themes/, and the entry
** Vencord's settings.json lists in "enabledThemes" */
# define VESKTOP_THEME "huewire.theme.css"

t_err	vesktop_render(const t_target_in *in, t_render *out);
t_err	vesktop_enable(const char *text, size_t len, bool add, t_text *out);

#endif
