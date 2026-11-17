/* core/catalog/catalog.c: tints and the browse order (the human's choice,
** docs/project/BRIEF.md). core/catalog/CONTRACT.md */
#include "catalog.h"

static const char *const	TINT_NAMES[TINT_COUNT] = {
	[TINT_WARM] = "warm",
	[TINT_COOL] = "cool",
	[TINT_RED] = "red",
	[TINT_ORANGE] = "orange",
	[TINT_YELLOW] = "yellow",
	[TINT_GREEN] = "green",
	[TINT_CYAN] = "cyan",
	[TINT_BLUE] = "blue",
	[TINT_PURPLE] = "purple",
	[TINT_PINK] = "pink",
};

const char	*catalog_tint_name(t_tint t)
{
	if ((uint32_t)t >= TINT_COUNT)
		return (NULL);
	return (TINT_NAMES[t]);
}

/* not built yet: the task that builds core/catalog replaces these */
t_tint	catalog_tint(t_rgb bg, double *hue_deg)
{
	(void)bg;
	*hue_deg = 0.0;
	return (TINT_WARM);
}

void	catalog_sort(t_item *items, uint32_t n)
{
	(void)items;
	(void)n;
}
