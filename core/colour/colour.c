/* core/colour/colour.c: colour maths, exactly as gcs's colour.py.
** core/colour/CONTRACT.md */
#include "colour.h"
#include <float.h>
#include <math.h>

/* a value and the rounding error of how it was made (CPython's
** DoubleLength, Modules/mathmodule.c) */
typedef struct s_dl
{
	double	hi;
	double	lo;
}	t_dl;

/* at most this many numbers go through py_norm (dist: 3, hypot: 2) */
# define NORM_CAP 3

/* Python's min(1, max(0, x)): NaN comes out as 0 */
static double	clamp01(double x)
{
	double	r;

	r = 0.0;
	if (x > r)
		r = x;
	if (1.0 < r)
		r = 1.0;
	return (r);
}

/* Python's whitespace for one ASCII byte, as str.strip() trims it */
static bool	is_space(char c)
{
	if (c == ' ' || (c >= '\t' && c <= '\r'))
		return (true);
	return (c >= 0x1c && c <= 0x1f);
}

static bool	is_hex(char c)
{
	if (c >= '0' && c <= '9')
		return (true);
	if (c >= 'a' && c <= 'f')
		return (true);
	return (c >= 'A' && c <= 'F');
}

static uint8_t	hex_value(char c)
{
	if (c >= 'a')
		return ((uint8_t)(c - 'a' + 10));
	if (c >= 'A')
		return ((uint8_t)(c - 'A' + 10));
	return ((uint8_t)(c - '0'));
}

/* gcs's extract._norm */
bool	colour_parse(const char *s, size_t n, t_rgb *out)
{
	size_t	start;
	size_t	end;
	size_t	digits;
	uint8_t	v[6];

	/* 1. trim whitespace, then quotes (str.strip, then str.strip('"')) */
	start = 0;
	end = n;
	while (start < end && is_space(s[start]))
		start++;
	while (end > start && is_space(s[end - 1]))
		end--;
	while (start < end && s[start] == '"')
		start++;
	while (end > start && s[end - 1] == '"')
		end--;
	/* 2. one leading '#' */
	if (start < end && s[start] == '#')
		start++;
	/* 3. exactly 3 or 6 hex digits */
	size_t	i;

	digits = end - start;
	if (digits != 3 && digits != 6)
		return (false);
	for (i = 0; i < digits; i++)
	{
		if (!is_hex(s[start + i]))
			return (false);
		v[i] = hex_value(s[start + i]);
	}
	/* 4. "abc" is "aabbcc" */
	if (digits == 3)
	{
		out->r = (uint8_t)(v[0] * 16 + v[0]);
		out->g = (uint8_t)(v[1] * 16 + v[1]);
		out->b = (uint8_t)(v[2] * 16 + v[2]);
		return (true);
	}
	out->r = (uint8_t)(v[0] * 16 + v[1]);
	out->g = (uint8_t)(v[2] * 16 + v[3]);
	out->b = (uint8_t)(v[4] * 16 + v[5]);
	return (true);
}

/* gcs's _lin: sRGB channel in [0, 1] to linear light */
static double	lin(double c)
{
	if (c <= 0.04045)
		return (c / 12.92);
	return (pow((c + 0.055) / 1.055, 2.4));
}

/* gcs's _gam: linear light back to an sRGB channel */
static double	gam(double c)
{
	if (c <= 0.0031308)
		return (12.92 * c);
	return (1.055 * pow(c, 1.0 / 2.4) - 0.055);
}

/* gcs's rgb_to_hex for one channel: clamp, x 255, round half to even */
static uint8_t	channel_byte(double c)
{
	return ((uint8_t)rint(clamp01(c) * 255));
}

/* CPython's dl_mul with a correct fma(), the build's default */
static t_dl	dl_mul(double x, double y)
{
	t_dl	r;

	r.hi = x * y;
	r.lo = fma(x, y, -r.hi);
	return (r);
}

/* CPython's dl_fast_sum: needs fabs(a) >= fabs(b) */
static t_dl	dl_fast_sum(double a, double b)
{
	t_dl	r;

	r.hi = a + b;
	r.lo = (a - r.hi) + b;
	return (r);
}

/* CPython's vector_norm once vec holds |x| of each, none NaN, max is
** finite and the largest. Squares and sums them as if in doubled
** precision, then corrects the square root once. */
static double	norm_core(size_t n, double *vec, double max)
{
	double	csum;
	double	frac1;
	double	frac2;
	double	scale;
	double	x;
	t_dl	pr;
	t_dl	sm;
	int		max_e;

	/* 1. nothing to add up */
	if (max == 0.0 || n <= 1)
		return (max);
	/* 2. subnormals: scale up to normals, scale the answer back down */
	frexp(max, &max_e);
	if (max_e < -1023)
	{
		size_t	k;

		for (k = 0; k < n; k++)
			vec[k] /= DBL_MIN;
		return (DBL_MIN * norm_core(n, vec, max / DBL_MIN));
	}
	/* 3. scale so the largest is in [0.5, 1), then sum the squares */
	size_t	i;

	scale = ldexp(1.0, -max_e);
	csum = 1.0;
	frac1 = 0.0;
	frac2 = 0.0;
	for (i = 0; i < n; i++)
	{
		x = vec[i] * scale;
		pr = dl_mul(x, x);
		sm = dl_fast_sum(csum, pr.hi);
		csum = sm.hi;
		frac1 += pr.lo;
		frac2 += sm.lo;
	}
	/* 4. the square root, then its differential correction */
	double	h;

	h = sqrt(csum - 1.0 + (frac1 + frac2));
	pr = dl_mul(-h, h);
	sm = dl_fast_sum(csum, pr.hi);
	csum = sm.hi;
	frac1 += pr.lo;
	frac2 += sm.lo;
	x = csum - 1.0 + (frac1 + frac2);
	h += x / (2.0 * h);
	return (h / scale);
}

/* what Python's math.dist and math.hypot both do with their numbers:
** the length of the vector of n (at most NORM_CAP) values */
static double	py_norm(size_t n, const double *raw)
{
	double	vec[NORM_CAP];
	double	max;
	bool	found_nan;

	/* 1. absolute values, the largest, any NaN */
	size_t	i;

	max = 0.0;
	found_nan = false;
	for (i = 0; i < n; i++)
	{
		vec[i] = fabs(raw[i]);
		if (isnan(vec[i]))
			found_nan = true;
		if (vec[i] > max)
			max = vec[i];
	}
	/* 2. infinity wins over NaN, as in CPython */
	if (isinf(max))
		return (max);
	if (found_nan)
		return (NAN);
	return (norm_core(n, vec, max));
}

/* gcs's hex_to_rgb: a byte over 255 */
static double	unit(uint8_t v)
{
	return ((double)v / 255);
}

t_lab	colour_to_oklab(t_rgb c)
{
	double	r;
	double	g;
	double	b;
	double	cone[3];
	t_lab	lab;

	/* 1. linear light */
	r = lin(unit(c.r));
	g = lin(unit(c.g));
	b = lin(unit(c.b));
	/* 2. the cone responses, cube-rooted keeping the sign */
	cone[0] = 0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b;
	cone[1] = 0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b;
	cone[2] = 0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b;
	cone[0] = copysign(pow(fabs(cone[0]), 1.0 / 3.0), cone[0]);
	cone[1] = copysign(pow(fabs(cone[1]), 1.0 / 3.0), cone[1]);
	cone[2] = copysign(pow(fabs(cone[2]), 1.0 / 3.0), cone[2]);
	/* 3. OKLab */
	lab.l = 0.2104542553 * cone[0] + 0.7936177850 * cone[1]
		- 0.0040720468 * cone[2];
	lab.a = 1.9779984951 * cone[0] - 2.4285922050 * cone[1]
		+ 0.4505937099 * cone[2];
	lab.b = 0.0259040371 * cone[0] + 0.7827717662 * cone[1]
		- 0.8086757660 * cone[2];
	return (lab);
}

t_rgb	colour_from_oklab(t_lab lab)
{
	double	l;
	double	m;
	double	s;
	double	lin_r;
	double	lin_g;
	double	lin_b;
	t_rgb	c;

	/* 1. the cone responses, cubed with pow as Python's ** does */
	l = pow(lab.l + 0.3963377774 * lab.a + 0.2158037573 * lab.b, 3.0);
	m = pow(lab.l - 0.1055613458 * lab.a - 0.0638541728 * lab.b, 3.0);
	s = pow(lab.l - 0.0894841775 * lab.a - 1.2914855480 * lab.b, 3.0);
	/* 2. linear light */
	lin_r = 4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s;
	lin_g = -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s;
	lin_b = -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s;
	/* 3. clamp, gamma, clamp again, round (channel_byte clamps) */
	c.r = channel_byte(gam(clamp01(lin_r)));
	c.g = channel_byte(gam(clamp01(lin_g)));
	c.b = channel_byte(gam(clamp01(lin_b)));
	return (c);
}

t_lch	colour_to_oklch(t_rgb c)
{
	t_lab	lab;
	t_lch	lch;
	double	ab[2];

	lab = colour_to_oklab(c);
	ab[0] = lab.a;
	ab[1] = lab.b;
	lch.l = lab.l;
	lch.c = py_norm(2, ab);
	lch.h = atan2(lab.b, lab.a);
	return (lch);
}

t_rgb	colour_from_oklch(t_lch lch)
{
	t_lab	lab;

	lab.l = lch.l;
	lab.a = lch.c * cos(lch.h);
	lab.b = lch.c * sin(lch.h);
	return (colour_from_oklab(lab));
}

t_rgb	colour_mix(t_rgb a, t_rgb b, double t)
{
	t_lab	p;
	t_lab	q;
	t_lab	m;

	p = colour_to_oklab(a);
	q = colour_to_oklab(b);
	m.l = p.l + (q.l - p.l) * t;
	m.a = p.a + (q.a - p.a) * t;
	m.b = p.b + (q.b - p.b) * t;
	return (colour_from_oklab(m));
}

double	colour_distance(t_rgb a, t_rgb b)
{
	t_lab	p;
	t_lab	q;
	double	diff[NORM_CAP];

	p = colour_to_oklab(a);
	q = colour_to_oklab(b);
	diff[0] = p.l - q.l;
	diff[1] = p.a - q.a;
	diff[2] = p.b - q.b;
	return (py_norm(3, diff));
}

double	colour_lightness(t_rgb c)
{
	return (colour_to_oklab(c).l);
}

double	colour_luminance(t_rgb c)
{
	return (0.2126 * lin(unit(c.r)) + 0.7152 * lin(unit(c.g))
		+ 0.0722 * lin(unit(c.b)));
}

double	colour_contrast(t_rgb a, t_rgb b)
{
	double	la;
	double	lb;
	double	tmp;

	la = colour_luminance(a);
	lb = colour_luminance(b);
	if (lb > la)
	{
		tmp = la;
		la = lb;
		lb = tmp;
	}
	return ((la + 0.05) / (lb + 0.05));
}

t_rgb	colour_ensure_contrast(t_rgb fg, t_rgb bg, double minimum)
{
	t_lch	lch;
	double	direction;

	/* 1. already enough */
	if (colour_contrast(fg, bg) >= minimum)
		return (fg);
	/* 2. away from bg: down on a light bg, up on a dark one */
	lch = colour_to_oklch(fg);
	direction = 1.0;
	if (colour_lightness(bg) > 0.5)
		direction = -1.0;
	/* 3. up to 100 steps of 0.01, chroma eased towards the extremes */
	size_t	step;
	t_lch	eased;
	t_rgb	cand;

	for (step = 0; step < 100; step++)
	{
		lch.l = clamp01(lch.l + direction * 0.01);
		eased.l = lch.l;
		eased.c = lch.c * (1 - fabs(lch.l - 0.5) * 0.6);
		eased.h = lch.h;
		cand = colour_from_oklch(eased);
		if (colour_contrast(cand, bg) >= minimum)
			return (cand);
		if (lch.l == 0.0 || lch.l == 1.0)
			return (cand);
	}
	return (fg);
}
