/* core/catalog/catalog.c: tints and the browse order (the human's choice,
** docs/project/BRIEF.md). core/catalog/CONTRACT.md */
#include "catalog.h"
#include "../colour/colour.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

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

# define CATALOG_NEUTRAL_CHROMA 0.02
# define CATALOG_PI 3.14159265358979323846

/* one row per tint, in t_tint's order: where its hues start (degrees), and
** whether it is a neutral (chroma under CATALOG_NEUTRAL_CHROMA) or a hue */
typedef struct s_tint_row
{
	double	start;
	bool	is_neutral;
}	t_tint_row;

static const t_tint_row	TINT_ROWS[TINT_COUNT] = {
	[TINT_WARM] = {330.0, true},
	[TINT_COOL] = {140.0, true},
	[TINT_RED] = {20.0, false},
	[TINT_ORANGE] = {44.0, false},
	[TINT_YELLOW] = {80.0, false},
	[TINT_GREEN] = {120.0, false},
	[TINT_CYAN] = {175.0, false},
	[TINT_BLUE] = {230.0, false},
	[TINT_PURPLE] = {281.0, false},
	[TINT_PINK] = {332.0, false},
};

/* degrees from a tint's start up and round to hue (hue_deg in [0, 360)),
** in [0, 360) */
static double	catalog_offset(double hue_deg, t_tint t)
{
	double	d;

	d = hue_deg - TINT_ROWS[t].start;
	if (d < 0.0)
		d += 360.0;
	if (d >= 360.0)
		d = 0.0;
	return (d);
}

t_tint	catalog_tint(t_rgb bg, double *hue_deg)
{
	t_lch		lch;
	bool		neutral;
	double		hue;
	double		best;
	double		d;
	uint32_t	i;
	t_tint		tint;

	/* 1. the hue in degrees, in [0, 360) */
	lch = colour_to_oklch(bg);
	hue = fmod(lch.h * (180.0 / CATALOG_PI), 360.0);
	if (hue < 0.0)
		hue += 360.0;
	if (hue >= 360.0)
		hue = 0.0;
	*hue_deg = hue;
	/* 2. the row of its kind whose start is the nearest one below the hue */
	neutral = lch.c < CATALOG_NEUTRAL_CHROMA;
	tint = neutral ? TINT_WARM : TINT_RED;
	best = 360.0;
	for (i = 0; i < TINT_COUNT; i++)
	{
		if (TINT_ROWS[i].is_neutral != neutral)
			continue ;
		d = catalog_offset(hue, (t_tint)i);
		if (d < best)
		{
			best = d;
			tint = (t_tint)i;
		}
	}
	return (tint);
}

/* dark first, then tint, then hue from the tint's start, then name */
static int	catalog_compare(const void *pa, const void *pb)
{
	const t_item	*a;
	const t_item	*b;
	double			da;
	double			db;

	a = pa;
	b = pb;
	if (a->is_dark != b->is_dark)
		return (a->is_dark ? -1 : 1);
	if (a->tint != b->tint)
		return (a->tint < b->tint ? -1 : 1);
	da = catalog_offset(a->hue_deg, a->tint);
	db = catalog_offset(b->hue_deg, b->tint);
	if (da != db)
		return (da < db ? -1 : 1);
	return (strcmp(a->name, b->name));
}

void	catalog_sort(t_item *items, uint32_t n)
{
	uint32_t	i;

	if (n == 0)
		return ;
	/* 1. each item's tint and hue */
	for (i = 0; i < n; i++)
		items[i].tint = catalog_tint(items[i].bg, &items[i].hue_deg);
	/* 2. sort in browse order */
	qsort(items, n, sizeof(*items), catalog_compare);
}
