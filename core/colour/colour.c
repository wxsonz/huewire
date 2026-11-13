/* core/colour/colour.c: stub (DESK-10); the worker fills in the bodies.
** core/colour/CONTRACT.md */
#include "colour.h"

static const t_rgb	ZERO = {0, 0, 0};

bool	colour_parse(const char *s, size_t n, t_rgb *out)
{
	(void)s;
	(void)n;
	(void)out;
	return (false);
}

t_lab	colour_to_oklab(t_rgb c)
{
	t_lab	l;

	(void)c;
	l.l = 0;
	l.a = 0;
	l.b = 0;
	return (l);
}

t_rgb	colour_from_oklab(t_lab l)
{
	(void)l;
	return (ZERO);
}

t_lch	colour_to_oklch(t_rgb c)
{
	t_lch	l;

	(void)c;
	l.l = 0;
	l.c = 0;
	l.h = 0;
	return (l);
}

t_rgb	colour_from_oklch(t_lch l)
{
	(void)l;
	return (ZERO);
}

t_rgb	colour_mix(t_rgb a, t_rgb b, double t)
{
	(void)a;
	(void)b;
	(void)t;
	return (ZERO);
}

double	colour_distance(t_rgb a, t_rgb b)
{
	(void)a;
	(void)b;
	return (0);
}

double	colour_lightness(t_rgb c)
{
	(void)c;
	return (0);
}

double	colour_luminance(t_rgb c)
{
	(void)c;
	return (0);
}

double	colour_contrast(t_rgb a, t_rgb b)
{
	(void)a;
	(void)b;
	return (0);
}

t_rgb	colour_ensure_contrast(t_rgb fg, t_rgb bg, double minimum)
{
	(void)fg;
	(void)bg;
	(void)minimum;
	return (ZERO);
}
