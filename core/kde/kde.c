/* core/kde/kde.c: Plasma's colour scheme and Plasma style for one slot, as
** gcs's targets/kde.py renders them. core/kde/CONTRACT.md */
#include "kde.h"
#include <string.h>

static const char *const	KDE_SLOTS[2] = {"HuewireA", "HuewireB"};
/* Breeze's panel SVG folders (gcs PANEL_SVGS), in gcs's order */
static const char *const	KDE_PANEL_DIRS[KDE_PANELS] = {
	"widgets", "opaque/widgets", "translucent/widgets", "solid/widgets",
};

int	kde_slot_of(const char *name)
{
	int	i;

	for (i = 0; i < 2; i++)
	{
		if (strcmp(name, KDE_SLOTS[i]) == 0)
			return (i);
	}
	return (-1);
}

const char	*kde_panel_dir(uint32_t i)
{
	if (i >= KDE_PANELS)
		return (NULL);
	return (KDE_PANEL_DIRS[i]);
}

/* not built yet: the task that builds core/kde replaces these */
t_err	kde_render(const t_target_in *in, t_render *out)
{
	(void)in;
	(void)out;
	return (ERR_NOT_BUILT);
}

t_err	kde_wallpaper_js(const t_target_in *in, t_text *out)
{
	(void)in;
	(void)out;
	return (ERR_NOT_BUILT);
}
