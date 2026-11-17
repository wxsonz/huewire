/* core/catalog/catalog.h: the order themes are browsed in, and each one's
** tint. core/catalog/CONTRACT.md */
#ifndef CATALOG_H
# define CATALOG_H

# include "../types.h"

/* a background's tint, in browse order: the two neutrals, then the hue
** buckets around the wheel */
typedef enum e_tint
{
	TINT_WARM,
	TINT_COOL,
	TINT_RED,
	TINT_ORANGE,
	TINT_YELLOW,
	TINT_GREEN,
	TINT_CYAN,
	TINT_BLUE,
	TINT_PURPLE,
	TINT_PINK,
	TINT_COUNT
}	t_tint;

/* one theme to place: the caller sets name, bg and is_dark; catalog_sort
** sets tint and hue_deg */
typedef struct s_item
{
	const char	*name;
	t_rgb		bg;
	bool		is_dark;
	t_tint		tint;
	double		hue_deg;
}	t_item;

const char	*catalog_tint_name(t_tint t);
t_tint		catalog_tint(t_rgb bg, double *hue_deg);
void		catalog_sort(t_item *items, uint32_t n);

#endif
