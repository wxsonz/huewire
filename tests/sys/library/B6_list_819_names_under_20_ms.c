/* B6: 819 names (some in two folders) listed in under 20 ms.
** sys/library/CONTRACT.md */
#include "library_test.h"
#include <time.h>

#define MANY 819
#define RUNS 5
#define LIMIT_MS 20.0

/* The sanitizer build is several times slower; the 20 ms limit is for the
** plain build only. */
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

int	main(void)
{
	static char	buf[1 << 20];
	char		name[64];
	char		msg[128];
	t_text		t;
	uint32_t	n;
	double		start;
	double		best;
	double		took;
	int			i;

#ifdef HW_SANITIZED
	hw_skip("timing limit is for the plain build, not the sanitizer build");
#endif
	lt_session();
	for (i = 0; i < MANY; i++)
	{
		snprintf(name, sizeof(name), "Theme Number %04d", i);
		lt_file(i % 2 == 0 ? LT_DIRS1 : LT_DIRS2, name);
		if (i % 3 == 0)
			lt_file(LT_CONFIG, name);
	}
	best = 1e9;
	n = 0;
	for (i = 0; i < RUNS; i++)
	{
		t = text_init(buf, sizeof(buf));
		start = now_ms();
		HW_CHECK(library_list(&t, &n) == ERR_OK, "library_list failed");
		took = now_ms() - start;
		if (took < best)
			best = took;
	}
	snprintf(msg, sizeof(msg), "count %u, want %d", n, MANY);
	HW_CHECK(n == MANY, msg);
	snprintf(msg, sizeof(msg), "best of %d runs took %.2f ms, limit %.0f",
		RUNS, best, LIMIT_MS);
	HW_CHECK(best < LIMIT_MS, msg);
	return (hw_done());
}
