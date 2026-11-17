/* sys/de_kde/de_kde.c: reads Plasma's state and Breeze's panel SVGs, and
** sets solid-colour wallpapers through plasmashell. sys/de_kde/CONTRACT.md */
#include "de_kde.h"

/* not built yet: the task that builds sys/de_kde replaces these */
t_err	de_kde_read(const char *config_dir, t_kde_in *k)
{
	(void)config_dir;
	(void)k;
	return (ERR_NOT_BUILT);
}

t_err	de_kde_panels(t_text *buf, t_kde_in *k)
{
	(void)buf;
	(void)k;
	return (ERR_NOT_BUILT);
}

t_err	de_kde_wallpaper(const char *js, const char *hex, uint32_t *n)
{
	(void)js;
	(void)hex;
	*n = 0;
	return (ERR_NOT_BUILT);
}
