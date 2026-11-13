/* B2: colour_from_oklab clamps each channel to [0, 1] before and after
** gamma, and rounds x * 255 half to even, as Python round(). */
#include "colour_ref.h"

static t_lab	lab(double l, double a, double b)
{
	t_lab	v;

	v.l = l;
	v.a = a;
	v.b = b;
	return (v);
}

static uint8_t	channel(t_rgb c, int ch)
{
	if (ch == 0)
		return (c.r);
	if (ch == 1)
		return (c.g);
	return (c.b);
}

/* x moved n doubles up (n < 0: down) */
static double	up(double x, int n)
{
	for (; n > 0; n--)
		x = nextafter(x, INFINITY);
	for (; n < 0; n++)
		x = nextafter(x, -INFINITY);
	return (x);
}

/* clamping, no gcs needed: what is out of range lands on its bound */
static void	fixed_checks(void)
{
	HW_CHECK(ref_eq(colour_from_oklab(lab(0, 0, 0)), ref_rgb(0x000000)),
		"from_oklab(0, 0, 0) is #000000");
	HW_CHECK(ref_eq(colour_from_oklab(lab(1, 0, 0)), ref_rgb(0xffffff)),
		"from_oklab(1, 0, 0) is #ffffff");
	HW_CHECK(ref_eq(colour_from_oklab(lab(2, 0, 0)), ref_rgb(0xffffff)),
		"L above 1 clamps to #ffffff");
	HW_CHECK(ref_eq(colour_from_oklab(lab(-1, 0, 0)), ref_rgb(0x000000)),
		"negative L clamps to #000000 (clamp before gamma: no NaN)");
	HW_CHECK(ref_eq(colour_from_oklab(lab(1e6, 0, 0)), ref_rgb(0xffffff)),
		"huge L clamps to #ffffff");
	HW_CHECK(ref_eq(colour_from_oklab(lab(-1e6, 0, 0)), ref_rgb(0x000000)),
		"huge negative L clamps to #000000");
	HW_CHECK(ref_eq(colour_from_oklab(lab(0.5, 1e3, 0)), ref_rgb(0xff0000)),
		"huge +a: each channel clamped on its own, #ff0000");
	HW_CHECK(ref_eq(colour_from_oklab(lab(0.5, -1e3, 0)), ref_rgb(0x00ffff)),
		"huge -a: #00ffff");
	HW_CHECK(ref_eq(colour_from_oklab(lab(0.5, 0, 1e3)), ref_rgb(0x00ff00)),
		"huge +b: #00ff00");
}

/* the smallest L (a, b fixed) whose channel ch is >= k, by bisection
** on the C side's own answers; hi starts where it is >= k */
static double	edge(double a, double b, int ch, int k)
{
	double	lo;
	double	hi;
	double	mid;

	lo = 0.0;
	hi = 1.0;
	while (up(lo, 1) < hi)
	{
		mid = lo + (hi - lo) / 2;
		if (mid <= lo || mid >= hi)
			break ;
		if (channel(colour_from_oklab(lab(mid, a, b)), ch) >= k)
			hi = mid;
		else
			lo = mid;
	}
	return (hi);
}

int	main(void)
{
	static const double	ab[][2] = {{0, 0}, {0.02, -0.01}, {-0.03, 0.04},
		{0.1, 0.1}, {-0.1, -0.05}};
	static const double	odd[] = {0.0, -0.0, 1.0, -1e-300, 1e-300, 1.5, -2,
		1e6, -1e6, INFINITY, -INFINITY, NAN};
	t_batch	b;
	size_t	i;
	size_t	j;
	size_t	k;
	int		ch;
	int		v;
	double	e;
	int		n;

	fixed_checks();
	ref_need_gcs();
	hw_session_begin();
	memset(&b, 0, sizeof(b));
	/* out of range, signed zeros, infinities and NaN in every place */
	for (i = 0; i < sizeof(odd) / sizeof(*odd); i++)
		for (j = 0; j < sizeof(odd) / sizeof(*odd); j++)
		{
			ref_from_oklab(&b, lab(odd[i], odd[j], 0));
			ref_from_oklab(&b, lab(odd[i], 0, odd[j]));
			ref_from_oklab(&b, lab(0.5, odd[i], odd[j]));
			for (k = 0; k < sizeof(odd) / sizeof(*odd); k++)
				ref_from_oklab(&b, lab(odd[i], odd[j], odd[k]));
		}
	/* where a channel steps from v - 1 to v: a tie at v - 0.5 rounds to
	** the even one, so ask gcs about the doubles around every step */
	for (i = 0; i < sizeof(ab) / sizeof(*ab); i++)
		for (ch = 0; ch < 3; ch++)
			for (v = 1; v <= 255; v++)
			{
				e = edge(ab[i][0], ab[i][1], ch, v);
				for (n = -3; n <= 3; n++)
					ref_from_oklab(&b, lab(up(e, n), ab[i][0], ab[i][1]));
			}
	/* a plain grid, in and out of the gamut */
	for (i = 0; i <= 40; i++)
		for (j = 0; j <= 20; j++)
			for (k = 0; k <= 20; k++)
				ref_from_oklab(&b, lab(-0.25 + i * 0.0375, -0.5 + j * 0.05,
						-0.5 + k * 0.05));
	HW_CHECK(ref_run(&b, "B2") == 0, "from_oklab differs from gcs");
	return (hw_done());
}
