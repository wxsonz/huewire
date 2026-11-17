/* B4: n = 0 and n = 1 do nothing wrong; 4096 items sort in under 10 ms.
** core/catalog/CONTRACT.md */
#include "hwtest.h"
#include "../../../core/catalog/catalog.h"
#include <time.h>

#define N 4096
#if defined(__SANITIZE_ADDRESS__)
# define LIMIT_MS 100.0
#elif defined(__has_feature)
# if __has_feature(address_sanitizer)
#  define LIMIT_MS 100.0
# endif
#endif
#ifndef LIMIT_MS
# define LIMIT_MS 10.0
#endif

static t_item	g_items[N];
static t_item	g_start[N];
static char		g_names[N][8];

static double	b4_ms(const struct timespec *a, const struct timespec *b)
{
	return ((double)(b->tv_sec - a->tv_sec) * 1e3
		+ (double)(b->tv_nsec - a->tv_nsec) / 1e6);
}

int	main(void)
{
	t_item			one;
	uint32_t		i;
	uint32_t		x;
	struct timespec	t0;
	struct timespec	t1;
	double			best;
	int				run;

	catalog_sort(NULL, 0);
	memset(&one, 0, sizeof(one));
	one.name = "only";
	one.bg = (t_rgb){0x1e, 0x1e, 0x2e};
	one.is_dark = true;
	catalog_sort(&one, 1);
	HW_CHECK(strcmp(one.name, "only") == 0 && one.is_dark, "one item stays");
	HW_CHECK(one.tint == TINT_PURPLE && one.hue_deg >= 281.0
		&& one.hue_deg < 332.0, "one item gets its tint and hue");
	x = 12345;
	for (i = 0; i < N; i++)
	{
		x = x * 1664525u + 1013904223u;
		snprintf(g_names[i], sizeof(g_names[i]), "t%05u", i);
		g_start[i].name = g_names[i];
		g_start[i].bg = (t_rgb){(uint8_t)(x >> 8), (uint8_t)(x >> 16),
			(uint8_t)(x >> 24)};
		g_start[i].is_dark = (x & 0x80) != 0;
	}
	best = 1e9;
	for (run = 0; run < 5; run++)
	{
		memcpy(g_items, g_start, sizeof(g_items));
		clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t0);
		catalog_sort(g_items, N);
		clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t1);
		if (b4_ms(&t0, &t1) < best)
			best = b4_ms(&t0, &t1);
	}
	for (i = 1; i < N; i++)
		HW_CHECK(!(g_items[i - 1].is_dark != g_items[i].is_dark
				&& !g_items[i - 1].is_dark), "dark first");
	if (best >= LIMIT_MS)
		fprintf(stderr, "4096 items took %.2f ms\n", best);
	HW_CHECK(best < LIMIT_MS, "4096 items sort in under 10 ms (best of 5)");
	return (hw_done());
}
