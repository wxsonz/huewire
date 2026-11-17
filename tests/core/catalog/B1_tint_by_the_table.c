/* B1: catalog_tint: grey is warm; Catppuccin Mocha's bg is where its OKLCH
** puts it; a colour each side of every boundary lands in the right bucket;
** chroma 0.0199 and 0.0201. core/catalog/CONTRACT.md */
#include "hwtest.h"
#include "../../../core/catalog/catalog.h"
#include "../../../core/colour/colour.h"
#include <math.h>

#define PI 3.14159265358979323846

/* the colour at (l, c, hue in degrees), and what colour_to_oklch reads
** back from its 8-bit channels: c and hue_deg */
static t_rgb	b1_make(double l, double c, double hue, double *rc,
	double *rhue)
{
	t_lch	in;
	t_lch	back;
	t_rgb	rgb;

	in.l = l;
	in.c = c;
	in.h = hue * PI / 180.0;
	rgb = colour_from_oklch(in);
	back = colour_to_oklch(rgb);
	*rc = back.c;
	*rhue = fmod(back.h * 180.0 / PI + 360.0, 360.0);
	return (rgb);
}

/* hue in degrees from the boundary: -1 when it is on the low side */
static int	b1_side(double hue, double boundary, double span)
{
	double	d;

	d = fmod(hue - boundary + 360.0, 360.0);
	return (d < span ? 1 : -1);
}

typedef struct s_edge
{
	double	at;
	t_tint	below;
	t_tint	above;
}	t_edge;

/* every boundary of the contract's table: the hues start here */
static const t_edge	EDGES[] = {
	{20.0, TINT_PINK, TINT_RED},
	{44.0, TINT_RED, TINT_ORANGE},
	{80.0, TINT_ORANGE, TINT_YELLOW},
	{120.0, TINT_YELLOW, TINT_GREEN},
	{175.0, TINT_GREEN, TINT_CYAN},
	{230.0, TINT_CYAN, TINT_BLUE},
	{281.0, TINT_BLUE, TINT_PURPLE},
	{332.0, TINT_PURPLE, TINT_PINK},
};

/* a colour of chroma 0.05, `off` degrees from `at`, lands in `want` */
static void	b1_edge(double at, double off, t_tint want)
{
	t_rgb	rgb;
	double	c;
	double	hue;
	double	got_hue;
	t_tint	got;
	char	msg[160];

	rgb = b1_make(0.6, 0.05, at + off + 360.0, &c, &hue);
	HW_CHECK(b1_side(hue, at, 180.0) == (off > 0 ? 1 : -1),
		"b1: the 8-bit colour stayed on its side of the boundary");
	got = catalog_tint(rgb, &got_hue);
	snprintf(msg, sizeof(msg), "boundary %g, %+g deg: got %s, want %s", at,
		off, catalog_tint_name(got), catalog_tint_name(want));
	HW_CHECK(got == want, msg);
	HW_CHECK(fabs(got_hue - hue) < 1e-9 && got_hue >= 0.0 && got_hue < 360.0,
		"b1: hue_deg is the OKLCH hue in degrees, in [0, 360)");
}

/* a neutral (chroma 0.018) at `hue`, read back, lands in `want` */
static void	b1_neutral(double hue, t_tint want)
{
	t_rgb	rgb;
	double	c;
	double	rhue;
	double	got_hue;
	t_tint	got;
	char	msg[160];

	rgb = b1_make(0.6, 0.018, hue, &c, &rhue);
	HW_CHECK(c < 0.02, "b1: the neutral stayed under chroma 0.02");
	got = catalog_tint(rgb, &got_hue);
	snprintf(msg, sizeof(msg), "neutral at hue %g (read %g): got %s, want %s",
		hue, rhue, catalog_tint_name(got), catalog_tint_name(want));
	HW_CHECK(got == want, msg);
}

/* chroma either side of 0.02: the 8-bit colours nearest to 0.0199 and
** 0.0201 (found by walking blue-grey colours), still on each side */
static void	b1_chroma(void)
{
	t_rgb		lo;
	t_rgb		hi;
	t_rgb		c;
	double		dlo;
	double		dhi;
	double		d;
	double		hue;
	int			v;
	int			k;

	dlo = 1.0;
	dhi = 1.0;
	lo = (t_rgb){0, 0, 0};
	hi = (t_rgb){0, 0, 0};
	for (v = 8; v < 230; v++)
	{
		for (k = 1; k < 24; k++)
		{
			c = (t_rgb){(uint8_t)v, (uint8_t)v, (uint8_t)(v + k)};
			d = colour_to_oklch(c).c - 0.02;
			if (d < 0 && -d < dlo)
			{
				dlo = -d;
				lo = c;
			}
			if (d >= 0 && d < dhi)
			{
				dhi = d;
				hi = c;
			}
		}
	}
	HW_CHECK(dlo < 0.0003 && dhi < 0.0003, "b1: found colours near 0.02");
	HW_CHECK(catalog_tint(lo, &hue) == TINT_COOL,
		"chroma just under 0.02 is a neutral (cool)");
	HW_CHECK(catalog_tint(hi, &hue) == TINT_PURPLE,
		"chroma just over 0.02 is the purple bucket (hue about 286)");
}

int	main(void)
{
	t_rgb		mocha;
	t_rgb		grey;
	double		hue;
	double		want_hue;
	t_lch		lch;
	t_tint		want;
	uint32_t	i;

	grey = (t_rgb){0x80, 0x80, 0x80};
	HW_CHECK(catalog_tint(grey, &hue) == TINT_WARM, "grey #808080 is warm");
	HW_CHECK(hue >= 0.0 && hue < 360.0, "grey's hue is in [0, 360)");
	mocha = (t_rgb){0x1e, 0x1e, 0x2e};
	lch = colour_to_oklch(mocha);
	want_hue = fmod(lch.h * 180.0 / PI + 360.0, 360.0);
	want = (want_hue >= 281.0 && want_hue < 332.0) ? TINT_PURPLE : TINT_COUNT;
	HW_CHECK(lch.c >= 0.02, "mocha's bg is not a neutral");
	HW_CHECK(catalog_tint(mocha, &hue) == want,
		"mocha's bg (hue 283.9, chroma 0.030) is purple");
	HW_CHECK(fabs(hue - want_hue) < 1e-9, "mocha's hue_deg");
	for (i = 0; i < sizeof(EDGES) / sizeof(EDGES[0]); i++)
	{
		b1_edge(EDGES[i].at, -4.0, EDGES[i].below);
		b1_edge(EDGES[i].at, 4.0, EDGES[i].above);
	}
	b1_neutral(140.0 - 20.0, TINT_WARM);
	b1_neutral(140.0 + 20.0, TINT_COOL);
	b1_neutral(330.0 - 20.0, TINT_COOL);
	b1_neutral(330.0 + 20.0, TINT_WARM);
	b1_chroma();
	return (hw_done());
}
