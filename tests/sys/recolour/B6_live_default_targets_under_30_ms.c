/* B6: TIER_LIVE over the default targets, one theme, takes under 30 ms:
** the median over 20 themes (each a first write). */
#include "recolour_test.h"

#define THEMES 20
#define LIMIT_MS 30.0

/* The sanitizer build is several times slower; the limit is for the plain
** build only. */
#if defined(__SANITIZE_ADDRESS__)
# define HW_SANITIZED 1
#elif defined(__has_feature)
# if __has_feature(address_sanitizer)
#  define HW_SANITIZED 1
# endif
#endif

static double	now_ms(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ((double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6);
}

static int	cmp(const void *a, const void *b)
{
	double	x;
	double	y;

	x = *(const double *)a;
	y = *(const double *)b;
	return ((x > y) - (x < y));
}

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	double		ms[THEMES];
	double		start;
	int			i;

#ifdef HW_SANITIZED
	hw_skip("timing limit is for the plain build, not the sanitizer build");
#endif
	hw_session_begin();
	for (i = 0; i < THEMES; i++)
	{
		s = at_single((unsigned)i + 20);
		at_log_init(&t);
		start = now_ms();
		HW_CHECK(recolour_run(TIER_LIVE, &s, &t.log) == ERR_OK, "not ERR_OK");
		ms[i] = now_ms() - start;
		HW_CHECK(rt_lines(t.out, "ghostty: wrote ") >= 1, "ghostty not run");
	}
	qsort(ms, THEMES, sizeof(ms[0]), cmp);
	printf("median of %d themes: %.2f ms (limit %.0f)\n", THEMES,
		(ms[THEMES / 2 - 1] + ms[THEMES / 2]) / 2, LIMIT_MS);
	HW_CHECK((ms[THEMES / 2 - 1] + ms[THEMES / 2]) / 2 < LIMIT_MS,
		"the median is not under 30 ms");
	return (hw_done());
}
