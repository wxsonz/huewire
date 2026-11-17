/* B3: catalog_sort: dark first; tints in order; hue inside a tint; names
** break ties; pink's 350 comes before its 10; sorting twice, or a shuffled
** copy, gives the same order. core/catalog/CONTRACT.md */
#include "hwtest.h"
#include "../../../core/catalog/catalog.h"
#include "../../../core/colour/colour.h"
#include <math.h>

#define PI 3.14159265358979323846
#define N 64

/* a colour of chroma 0.05 (or `c`) at hue degrees */
static t_rgb	b3_colour(double c, double hue)
{
	t_lch	l;

	l.l = 0.6;
	l.c = c;
	l.h = hue * PI / 180.0;
	return (colour_from_oklch(l));
}

static t_item	b3_item(const char *name, bool dark, t_rgb bg)
{
	t_item	it;

	memset(&it, 0, sizeof(it));
	it.name = name;
	it.is_dark = dark;
	it.bg = bg;
	return (it);
}

static int	b3_same(const t_item *a, const t_item *b, uint32_t n)
{
	uint32_t	i;

	for (i = 0; i < n; i++)
		if (a[i].name != b[i].name)
			return (0);
	return (1);
}

/* the order the contract states, checked pair by pair */
static void	b3_ordered(const t_item *it, uint32_t n)
{
	uint32_t	i;
	double		start;
	double		da;
	double		db;

	for (i = 1; i < n; i++)
	{
		if (it[i - 1].is_dark != it[i].is_dark)
		{
			HW_CHECK(it[i - 1].is_dark && !it[i].is_dark, "dark first");
			continue ;
		}
		if (it[i - 1].tint != it[i].tint)
		{
			HW_CHECK(it[i - 1].tint < it[i].tint, "tints in order");
			continue ;
		}
		start = 0.0;
		if (it[i - 1].tint == TINT_WARM)
			start = 330.0;
		else if (it[i - 1].tint == TINT_PINK)
			start = 332.0;
		da = fmod(it[i - 1].hue_deg - start + 360.0, 360.0);
		db = fmod(it[i].hue_deg - start + 360.0, 360.0);
		if (da != db)
			HW_CHECK(da < db, "hue rises inside a tint");
		else
			HW_CHECK(strcmp(it[i - 1].name, it[i].name) <= 0, "names");
	}
}

static const char	*const NAMES[N] = {
	"a00", "a01", "a02", "a03", "a04", "a05", "a06", "a07", "a08", "a09",
	"a10", "a11", "a12", "a13", "a14", "a15", "a16", "a17", "a18", "a19",
	"a20", "a21", "a22", "a23", "a24", "a25", "a26", "a27", "a28", "a29",
	"a30", "a31", "a32", "a33", "a34", "a35", "a36", "a37", "a38", "a39",
	"a40", "a41", "a42", "a43", "a44", "a45", "a46", "a47", "a48", "a49",
	"a50", "a51", "a52", "a53", "a54", "a55", "a56", "a57", "a58", "a59",
	"a60", "a61", "a62", "a63",
};

/* 64 items over both sides, neutrals and every hue, with equal colours
** (so names decide) */
static void	b3_fill(t_item *it)
{
	uint32_t	i;
	t_rgb		bg;

	for (i = 0; i < N; i++)
	{
		if (i % 8 == 7)
			bg = b3_colour(0.005, (double)(i * 37 % 360));
		else
			bg = b3_colour(0.05, (double)((i * 41) % 360));
		if (i % 5 == 0)
			bg = b3_colour(0.05, 100.0);
		it[i] = b3_item(NAMES[i], i % 3 != 0, bg);
	}
}

static void	b3_pink(void)
{
	t_item	it[3];

	it[0] = b3_item("ten", true, b3_colour(0.05, 10.0));
	it[1] = b3_item("e350", true, b3_colour(0.05, 350.0));
	it[2] = b3_item("e340", true, b3_colour(0.05, 340.0));
	catalog_sort(it, 3);
	HW_CHECK(it[0].tint == TINT_PINK && it[1].tint == TINT_PINK
		&& it[2].tint == TINT_PINK, "340, 350 and 10 are all pink");
	HW_CHECK(strcmp(it[0].name, "e340") == 0 && strcmp(it[1].name, "e350") == 0
		&& strcmp(it[2].name, "ten") == 0, "pink: 340, 350, then 10");
}

int	main(void)
{
	t_item		a[N];
	t_item		b[N];
	uint32_t	i;
	uint32_t	j;
	t_item		tmp;

	b3_fill(a);
	catalog_sort(a, N);
	b3_ordered(a, N);
	memcpy(b, a, sizeof(a));
	catalog_sort(b, N);
	HW_CHECK(b3_same(a, b, N), "sorting twice gives the same order");
	for (i = 0; i < N; i++)
	{
		j = (i * 29 + 11) % N;
		tmp = b[i];
		b[i] = b[j];
		b[j] = tmp;
	}
	catalog_sort(b, N);
	HW_CHECK(b3_same(a, b, N), "a shuffled copy gives the same order");
	b3_pink();
	return (hw_done());
}
