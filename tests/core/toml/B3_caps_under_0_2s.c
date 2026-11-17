/* B3: any input up to 1 MiB under the caps reads in under 0.2 s; a NUL
** byte or over 1 MiB is ERR_BAD_INPUT. core/toml/CONTRACT.md */
#include "../../lib/hwtest.h"
#include "../../../core/toml/toml.h"
#include <time.h>

#define MIB 1048576u
#if defined(__SANITIZE_ADDRESS__)
# define LIMIT_S 2.0
#elif defined(__has_feature)
# if __has_feature(address_sanitizer)
#  define LIMIT_S 2.0
# endif
#endif
#ifndef LIMIT_S
# define LIMIT_S 0.2
#endif

static char	g_buf[MIB + 64];

static t_err	on_item(void *ctx, const t_toml_item *it)
{
	(void)it;
	(*(size_t *)ctx)++;
	return (ERR_OK);
}

static double	now(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ((double)ts.tv_sec + (double)ts.tv_nsec / 1e9);
}

/* reads len bytes of g_buf; checks the result, the time and the calls */
static void	expect(const char *name, size_t len, t_err want, size_t calls)
{
	char		ebuf[512];
	t_text		err;
	t_toml_cb	cb;
	size_t		n;
	double		t0;
	double		dt;
	t_err		r;

	n = 0;
	ebuf[0] = '\0';
	err = (t_text){ebuf, sizeof(ebuf), 0, false};
	cb = (t_toml_cb){on_item, &n};
	t0 = now();
	r = toml_read(g_buf, len, &cb, &err);
	dt = now() - t0;
	if (r != want)
		fprintf(stderr, "%s: returned %d, want %d; err: %s\n", name, (int)r,
			(int)want, ebuf);
	HW_CHECK(r == want, name);
	if (want == ERR_OK && n != calls)
		fprintf(stderr, "%s: %zu calls, want %zu\n", name, n, calls);
	HW_CHECK(want != ERR_OK || n == calls, name);
	if (dt >= LIMIT_S)
		fprintf(stderr, "%s: took %.3f s, want under %.1f s\n", name, dt,
			LIMIT_S);
	HW_CHECK(dt < LIMIT_S, name);
}

static size_t	put(size_t len, const char *s)
{
	size_t	n;

	n = strlen(s);
	HW_CHECK(len + n <= sizeof(g_buf), "test buffer too small");
	if (len + n > sizeof(g_buf))
		exit(hw_done());
	memcpy(g_buf + len, s, n);
	return (len + n);
}

/* 256 keys, each an inline table of the same 256 keys (all at the cap);
** the keys share a prefix, and every table repeats them */
static size_t	build_inline_tables(void)
{
	char	key[64];
	size_t	len;
	int		i;
	int		j;

	len = 0;
	for (i = 0; i < 256; i++)
	{
		snprintf(key, sizeof(key), "table_%03d = {", i);
		len = put(len, key);
		for (j = 0; j < 256; j++)
		{
			snprintf(key, sizeof(key), "%s key_%03d = 1",
				j ? "," : "", j);
			len = put(len, key);
		}
		len = put(len, " }\n");
	}
	return (len);
}

/* a = [1,1,...] then 255 keys, padded with a comment to exactly total
** bytes; *elems gets the array's length */
static size_t	build_array(size_t total, size_t *elems)
{
	char	line[64];
	size_t	tail;
	size_t	len;
	int		i;

	tail = 0;
	for (i = 0; i < 255; i++)
		tail += (size_t)snprintf(line, sizeof(line), "k%03d = %d\n", i, i);
	/* "a = [" + "1,"*n + "]\n" + tail + "#" + pad + "\n" */
	*elems = (total - 5 - 2 - tail - 2 - 1000) / 2;
	len = put(0, "a = [");
	for (i = 0; (size_t)i < *elems; i++)
		len = put(len, "1,");
	len = put(len, "]\n");
	for (i = 0; i < 255; i++)
	{
		snprintf(line, sizeof(line), "k%03d = %d\n", i, i);
		len = put(len, line);
	}
	len = put(len, "#");
	while (len < total - 1)
		len = put(len, "x");
	len = put(len, "\n");
	return (len);
}

int	main(void)
{
	size_t	len;
	size_t	elems;
	size_t	hash;

	hw_session_begin();
	len = build_inline_tables();
	HW_CHECK(len <= MIB, "the inline tables fit in 1 MiB");
	expect("B3 256 inline tables of 256 keys", len, ERR_OK, 256 * 257);
	len = build_array(MIB, &elems);
	HW_CHECK(len == MIB, "the array input is exactly 1 MiB");
	expect("B3 a 1 MiB array then 255 keys", len, ERR_OK, 1 + elems + 255);
	hash = (size_t)(strrchr(g_buf, '#') - g_buf);
	g_buf[hash + 10] = '\0';
	expect("B3 a NUL byte in a comment", len, ERR_BAD_INPUT, 0);
	g_buf[hash + 10] = 'x';
	g_buf[3] = '\0';
	expect("B3 a NUL byte at the start of a value", len, ERR_BAD_INPUT, 0);
	g_buf[3] = ' ';
	memcpy(g_buf, "s = \"a\0b\"\n", 10);
	expect("B3 a NUL byte inside a string", 10, ERR_BAD_INPUT, 0);
	len = build_array(MIB + 1, &elems);
	HW_CHECK(len == MIB + 1, "the long input is 1 MiB and a byte");
	expect("B3 1 MiB and a byte", len, ERR_BAD_INPUT, 0);
	return (hw_done());
}
