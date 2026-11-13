/* tests/core/colour/colour_ref.h: shared by this folder's tests (not a
** test itself). Formats answers as gcs_ref.py prints them, and sends one
** batch of calls to `gcs_ref.py colour`, comparing each answer line.
** tests/lib/CONTRACT.md, core/colour/CONTRACT.md */
#ifndef COLOUR_REF_H
# define COLOUR_REF_H

# include "hwtest.h"
# include "../../../core/colour/colour.h"
# include <math.h>
# include <stdarg.h>
# include <stdint.h>

/* skip (77) unless $HW_GCS/gcs/ exists, like session.sh's hw_need_gcs */
static inline void	ref_need_gcs(void)
{
	const char	*gcs;
	char		path[PATH_MAX_LEN];
	struct stat	st;

	gcs = getenv("HW_GCS");
	if (gcs == NULL || gcs[0] == '\0')
		hw_skip("HW_GCS is not set");
	snprintf(path, sizeof(path), "%s/gcs", gcs);
	if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode))
		hw_skip("no gcs at $HW_GCS");
	if (getenv("HW_TESTLIB") == NULL || getenv("PYTHON3") == NULL)
		hw_skip("HW_TESTLIB or PYTHON3 is not set");
}

/* a double as its 16 IEEE-754 hex digits: struct.pack(">d", x).hex() */
static inline char	*ref_d(char *buf, double x)
{
	uint64_t	u;

	memcpy(&u, &x, sizeof(u));
	snprintf(buf, 17, "%016llx", (unsigned long long)u);
	return (buf);
}

/* a colour as gcs's "#rrggbb" */
static inline char	*ref_c(char *buf, t_rgb c)
{
	static const char	*hex = "0123456789abcdef";

	buf[0] = '#';
	buf[1] = hex[c.r >> 4];
	buf[2] = hex[c.r & 15];
	buf[3] = hex[c.g >> 4];
	buf[4] = hex[c.g & 15];
	buf[5] = hex[c.b >> 4];
	buf[6] = hex[c.b & 15];
	buf[7] = '\0';
	return (buf);
}

static inline t_rgb	ref_rgb(unsigned v)
{
	t_rgb	c;

	c.r = (uint8_t)(v >> 16);
	c.g = (uint8_t)(v >> 8);
	c.b = (uint8_t)v;
	return (c);
}

static inline int	ref_eq(t_rgb a, t_rgb b)
{
	return (a.r == b.r && a.g == b.g && a.b == b.b);
}

/* one batch: each call line and the answer line the C side gives */
typedef struct s_batch
{
	char	*calls;
	size_t	calls_len;
	size_t	calls_cap;
	char	**want;
	size_t	count;
	size_t	cap;
	size_t	*seen;
	size_t	seen_cap;
}	t_batch;

static inline void	ref_oom(void)
{
	fprintf(stderr, "colour_ref: out of memory\n");
	exit(2);
}

static inline void	ref_append(t_batch *b, const char *s, size_t n)
{
	char	*p;

	while (b->calls_len + n + 1 > b->calls_cap)
	{
		b->calls_cap = b->calls_cap ? b->calls_cap * 2 : 1 << 20;
		p = realloc(b->calls, b->calls_cap);
		if (p == NULL)
			ref_oom();
		b->calls = p;
	}
	memcpy(b->calls + b->calls_len, s, n);
	b->calls_len += n;
	b->calls[b->calls_len] = '\0';
}

static inline size_t	ref_hash(const char *s, size_t n)
{
	size_t	h;

	h = 14695981039346656037u;
	while (n--)
		h = (h ^ (unsigned char)*s++) * 1099511628211u;
	return (h);
}

/* 1 when this call is already in the batch; else remembers where it
** will start (offset + 1) and returns 0. The same call gives the same
** answer, so it is sent once. */
static inline int	ref_seen(t_batch *b, const char *call)
{
	size_t	n;
	size_t	i;
	size_t	j;
	size_t	*old;
	size_t	old_cap;
	const char	*c;

	if (b->count * 2 >= b->seen_cap)
	{
		old = b->seen;
		old_cap = b->seen_cap;
		b->seen_cap = old_cap ? old_cap * 2 : 1 << 16;
		b->seen = calloc(b->seen_cap, sizeof(*b->seen));
		if (b->seen == NULL)
			ref_oom();
		for (j = 0; j < old_cap; j++)
		{
			if (old[j] == 0)
				continue ;
			c = b->calls + old[j] - 1;
			i = ref_hash(c, strcspn(c, "\n")) & (b->seen_cap - 1);
			while (b->seen[i])
				i = (i + 1) & (b->seen_cap - 1);
			b->seen[i] = old[j];
		}
		free(old);
	}
	n = strlen(call);
	i = ref_hash(call, n) & (b->seen_cap - 1);
	while (b->seen[i])
	{
		c = b->calls + b->seen[i] - 1;
		if (strncmp(c, call, n) == 0 && c[n] == '\n')
			return (1);
		i = (i + 1) & (b->seen_cap - 1);
	}
	b->seen[i] = b->calls_len + 1;
	return (0);
}

/* add one call: the line to send (no newline), the C side's answer */
static inline void	ref_add(t_batch *b, const char *call, const char *answer)
{
	char	**p;

	if (ref_seen(b, call))
		return ;

	if (b->count == b->cap)
	{
		b->cap = b->cap ? b->cap * 2 : 4096;
		p = realloc(b->want, b->cap * sizeof(*p));
		if (p == NULL)
			ref_oom();
		b->want = p;
	}
	b->want[b->count] = strdup(answer);
	if (b->want[b->count] == NULL)
		ref_oom();
	b->count++;
	ref_append(b, call, strlen(call));
	ref_append(b, "\n", 1);
}

/* printf-style ref_add: fmt makes the call; the answer is given whole */
static inline void	ref_addf(t_batch *b, const char *answer, const char *fmt, ...)
{
	char	call[512];
	va_list	ap;

	va_start(ap, fmt);
	vsnprintf(call, sizeof(call), fmt, ap);
	va_end(ap);
	ref_add(b, call, answer);
}

/* sends every call to gcs in one run and compares each answer line.
** Prints the first few differences; returns how many differed. */
static inline size_t	ref_run(t_batch *b, const char *what)
{
	char	in[PATH_MAX_LEN];
	char	cmd[PATH_MAX_LEN * 3];
	char	line[1024];
	FILE	*f;
	size_t	i;
	size_t	bad;
	size_t	n;

	snprintf(in, sizeof(in), "%s/calls.txt", getenv("HOME"));
	f = fopen(in, "w");
	if (f == NULL || fwrite(b->calls, 1, b->calls_len, f) != b->calls_len
		|| fclose(f) != 0)
	{
		perror("colour_ref: calls.txt");
		exit(2);
	}
	snprintf(cmd, sizeof(cmd), "'%s' -I '%s/gcs_ref.py' colour < '%s'",
		getenv("PYTHON3"), getenv("HW_TESTLIB"), in);
	f = popen(cmd, "r");
	if (f == NULL)
	{
		perror("colour_ref: popen");
		exit(2);
	}
	i = 0;
	bad = 0;
	while (fgets(line, sizeof(line), f) != NULL)
	{
		n = strlen(line);
		if (n && line[n - 1] == '\n')
			line[--n] = '\0';
		if (i < b->count && strcmp(line, b->want[i]) != 0)
		{
			if (bad < 10)
			{
				const char	*c = b->calls;
				size_t		k;

				for (k = 0; k < i; k++)
					c = strchr(c, '\n') + 1;
				fprintf(stderr, "%s: %.*s\n  gcs: %s\n  got: %s\n", what,
					(int)(strchr(c, '\n') - c), c, line, b->want[i]);
			}
			bad++;
		}
		i++;
	}
	if (pclose(f) != 0)
	{
		fprintf(stderr, "%s: gcs_ref.py colour did not exit 0\n", what);
		bad++;
	}
	if (i != b->count)
	{
		fprintf(stderr, "%s: %zu calls, %zu answers\n", what, b->count, i);
		bad++;
	}
	fprintf(stderr, "%s: %zu calls, %zu differ\n", what, b->count, bad);
	for (i = 0; i < b->count; i++)
		free(b->want[i]);
	free(b->want);
	free(b->calls);
	free(b->seen);
	memset(b, 0, sizeof(*b));
	return (bad);
}

/* one call per published function: the C side's answer, gcs's call */
static inline void	ref_to_oklab(t_batch *b, t_rgb c)
{
	char	h[8], x[17], y[17], z[17], ans[64];
	t_lab	l;

	l = colour_to_oklab(c);
	snprintf(ans, sizeof(ans), "%s %s %s", ref_d(x, l.l), ref_d(y, l.a),
		ref_d(z, l.b));
	ref_addf(b, ans, "to_oklab %s", ref_c(h, c));
}

static inline void	ref_to_oklch(t_batch *b, t_rgb c)
{
	char	h[8], x[17], y[17], z[17], ans[64];
	t_lch	l;

	l = colour_to_oklch(c);
	snprintf(ans, sizeof(ans), "%s %s %s", ref_d(x, l.l), ref_d(y, l.c),
		ref_d(z, l.h));
	ref_addf(b, ans, "to_oklch %s", ref_c(h, c));
}

static inline void	ref_from_oklab(t_batch *b, t_lab l)
{
	char	h[8], x[17], y[17], z[17];

	ref_addf(b, ref_c(h, colour_from_oklab(l)), "from_oklab %s %s %s",
		ref_d(x, l.l), ref_d(y, l.a), ref_d(z, l.b));
}

static inline void	ref_from_oklch(t_batch *b, t_lch l)
{
	char	h[8], x[17], y[17], z[17];

	ref_addf(b, ref_c(h, colour_from_oklch(l)), "from_oklch %s %s %s",
		ref_d(x, l.l), ref_d(y, l.c), ref_d(z, l.h));
}

static inline void	ref_mix(t_batch *b, t_rgb p, t_rgb q, double t)
{
	char	h1[8], h2[8], h3[8], x[17];

	ref_addf(b, ref_c(h3, colour_mix(p, q, t)), "mix %s %s %s",
		ref_c(h1, p), ref_c(h2, q), ref_d(x, t));
}

static inline void	ref_distance(t_batch *b, t_rgb p, t_rgb q)
{
	char	h1[8], h2[8], x[17];

	ref_addf(b, ref_d(x, colour_distance(p, q)), "distance %s %s",
		ref_c(h1, p), ref_c(h2, q));
}

static inline void	ref_contrast(t_batch *b, t_rgb p, t_rgb q)
{
	char	h1[8], h2[8], x[17];

	ref_addf(b, ref_d(x, colour_contrast(p, q)), "contrast %s %s",
		ref_c(h1, p), ref_c(h2, q));
}

static inline void	ref_lightness(t_batch *b, t_rgb c)
{
	char	h[8], x[17];

	ref_addf(b, ref_d(x, colour_lightness(c)), "lightness %s", ref_c(h, c));
}

static inline void	ref_luminance(t_batch *b, t_rgb c)
{
	char	h[8], x[17];

	ref_addf(b, ref_d(x, colour_luminance(c)), "luminance %s", ref_c(h, c));
}

static inline void	ref_ensure(t_batch *b, t_rgb fg, t_rgb bg, double m)
{
	char	h1[8], h2[8], h3[8], x[17];

	ref_addf(b, ref_c(h3, colour_ensure_contrast(fg, bg, m)),
		"ensure_contrast %s %s %s", ref_c(h1, fg), ref_c(h2, bg), ref_d(x, m));
}

/* gcs's extract._norm of the whole string s: "#rrggbb" or "none" */
static inline void	ref_norm(t_batch *b, const char *s)
{
	char	h[8];
	t_rgb	c;

	if (colour_parse(s, strlen(s), &c))
		ref_addf(b, ref_c(h, c), "norm %s", s);
	else
		ref_addf(b, "none", "norm %s", s);
}

#endif
