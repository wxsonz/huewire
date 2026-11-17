/* core/kde/kde.h: one slot of Plasma's colour scheme and style, the calls
** that show it, and the wallpaper script. core/kde/CONTRACT.md */
#ifndef KDE_H
# define KDE_H

# include "../types.h"

/* the two slots (gcs SLOTS): the one not active is written and shown */
# define KDE_SLOT_A 0
# define KDE_SLOT_B 1

t_err		kde_render(const t_target_in *in, t_render *out);
t_err		kde_wallpaper_js(const t_target_in *in, t_text *out);
int			kde_slot_of(const char *name);
const char	*kde_panel_dir(uint32_t i);

#endif
