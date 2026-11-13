/* core/colour/colour.h: colour maths, exactly as gcs's colour.py.
** core/colour/CONTRACT.md */
#ifndef COLOUR_H
# define COLOUR_H

# include "../types.h"

typedef struct s_lab
{
	double	l;
	double	a;
	double	b;
}	t_lab;

/* lightness, chroma, hue in radians (atan2) */
typedef struct s_lch
{
	double	l;
	double	c;
	double	h;
}	t_lch;

bool	colour_parse(const char *s, size_t n, t_rgb *out);
t_lab	colour_to_oklab(t_rgb c);
t_rgb	colour_from_oklab(t_lab l);
t_lch	colour_to_oklch(t_rgb c);
t_rgb	colour_from_oklch(t_lch l);
t_rgb	colour_mix(t_rgb a, t_rgb b, double t);
double	colour_distance(t_rgb a, t_rgb b);
double	colour_lightness(t_rgb c);
double	colour_luminance(t_rgb c);
double	colour_contrast(t_rgb a, t_rgb b);
t_rgb	colour_ensure_contrast(t_rgb fg, t_rgb bg, double minimum);

#endif
