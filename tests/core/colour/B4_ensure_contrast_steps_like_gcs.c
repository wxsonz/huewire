/* B4: colour_ensure_contrast returns fg unchanged when the contrast
** already meets minimum, else steps OKLCH lightness by 0.01 away from bg
** (at most 100 steps) exactly as gcs. */
#include "colour_ref.h"

static void	same(unsigned fg, unsigned bg, double m, const char *msg)
{
	HW_CHECK(ref_eq(colour_ensure_contrast(ref_rgb(fg), ref_rgb(bg), m),
			ref_rgb(fg)), msg);
}

/* what holds without gcs */
static void	fixed_checks(void)
{
	t_rgb	fg;
	t_rgb	bg;
	t_rgb	r;

	same(0x000000, 0xffffff, 4.5, "black on white already meets 4.5");
	same(0xffffff, 0x000000, 21.0, "white on black meets 21");
	same(0x777777, 0x787878, 0.0, "minimum 0: fg unchanged");
	same(0x777777, 0x787878, -1.0, "negative minimum: fg unchanged");
	same(0x777777, 0x777777, 1.0, "fg == bg, minimum 1: unchanged");
	fg = ref_rgb(0x4c4f69);
	bg = ref_rgb(0xeff1f5);
	HW_CHECK(ref_eq(colour_ensure_contrast(fg, bg, colour_contrast(fg, bg)),
			fg), "minimum == the contrast: fg unchanged");
	/* dark bg: lighter; light bg: darker; the minimum is then met */
	fg = ref_rgb(0x333333);
	bg = ref_rgb(0x222222);
	r = colour_ensure_contrast(fg, bg, 4.5);
	HW_CHECK(colour_lightness(r) > colour_lightness(fg),
		"on a dark bg the lightness goes up");
	HW_CHECK(colour_contrast(r, bg) >= 4.5, "4.5 is reached on #222222");
	fg = ref_rgb(0xdddddd);
	bg = ref_rgb(0xeeeeee);
	r = colour_ensure_contrast(fg, bg, 4.5);
	HW_CHECK(colour_lightness(r) < colour_lightness(fg),
		"on a light bg the lightness goes down");
	HW_CHECK(colour_contrast(r, bg) >= 4.5, "4.5 is reached on #eeeeee");
}

int	main(void)
{
	static const unsigned	cols[] = {0x000000, 0xffffff, 0x777777,
		0x787878, 0x7f7f7f, 0x808080, 0x111111, 0xeeeeee, 0x1e1e2e,
		0xcdd6f4, 0xeff1f5, 0x4c4f69, 0xff0000, 0x00ff00, 0x0000ff,
		0xffff00, 0x00ffff, 0xff00ff, 0xf38ba8, 0x89b4fa, 0x282a36,
		0x44475a, 0x010101, 0xfefefe};
	static const double		mins[] = {-1.0, 0.0, 1.0, 1.5, 3.0, 4.5, 7.0,
		21.0, 22.0, 100.0, INFINITY, NAN};
	t_batch	b;
	size_t	i;
	size_t	j;
	size_t	k;
	double	c;

	fixed_checks();
	ref_need_gcs();
	hw_session_begin();
	memset(&b, 0, sizeof(b));
	for (i = 0; i < sizeof(cols) / sizeof(*cols); i++)
		for (j = 0; j < sizeof(cols) / sizeof(*cols); j++)
		{
			for (k = 0; k < sizeof(mins) / sizeof(*mins); k++)
				ref_ensure(&b, ref_rgb(cols[i]), ref_rgb(cols[j]), mins[k]);
			/* right at the contrast, and one double above it */
			c = colour_contrast(ref_rgb(cols[i]), ref_rgb(cols[j]));
			ref_ensure(&b, ref_rgb(cols[i]), ref_rgb(cols[j]), c);
			ref_ensure(&b, ref_rgb(cols[i]), ref_rgb(cols[j]),
				nextafter(c, INFINITY));
		}
	HW_CHECK(ref_run(&b, "B4") == 0, "ensure_contrast differs from gcs");
	return (hw_done());
}
