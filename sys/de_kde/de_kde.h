/* sys/de_kde/de_kde.h: Plasma's active scheme and style, Breeze's panel
** SVGs, and solid-colour wallpapers. sys/de_kde/CONTRACT.md */
#ifndef DE_KDE_H
# define DE_KDE_H

# include "../../core/types.h"

t_err	de_kde_read(const char *config_dir, t_kde_in *k);
t_err	de_kde_panels(t_text *buf, t_kde_in *k);
t_err	de_kde_wallpaper(const char *js, const char *hex, uint32_t *n);

#endif
