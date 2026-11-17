/* B6: preview at TIER_LIVE over the default targets: median under 30 ms
** over 20 themes (skipped under ASan, as sys/recolour's B6). */
#include "session_test.h"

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
	const char	*themes;
	char		dir[ST_PATH];
	char		link[ST_PATH + 16];
	t_session	s;
	t_tlog		t;
	double		ms[THEMES];
	double		start;
	uint32_t	i;

#ifdef HW_SANITIZED
	hw_skip("timing limit is for the plain build, not the sanitizer build");
#endif
	themes = st_hw_themes();
	hw_session_begin();
	snprintf(dir, sizeof(dir), "%s/hw_data/ghostty", g_hw_session);
	st_mkdirs(dir);
	snprintf(link, sizeof(link), "%s/themes", dir);
	if (symlink(themes, link) != 0)
		return (2);
	snprintf(dir, sizeof(dir), "%s/hw_data", g_hw_session);
	setenv("XDG_DATA_DIRS", dir, 1);

	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "session_open");
	HW_CHECK(s.browse.count >= THEMES, "enough themes for timing");
	for (i = 0; i < THEMES && i < s.browse.count; i++)
	{
		at_log_init(&t);
		start = now_ms();
		HW_CHECK(session_preview(&s, i, TIER_LIVE, &t.log) == ERR_OK,
			"session_preview TIER_LIVE");
		ms[i] = now_ms() - start;
		HW_CHECK(strstr(t.out, "ghostty: wrote ") != NULL, "ghostty not run");
	}
	session_close(&s);
	qsort(ms, THEMES, sizeof(ms[0]), cmp);
	printf("median of %d themes: %.2f ms (limit %.0f)\n", THEMES,
		(ms[THEMES / 2 - 1] + ms[THEMES / 2]) / 2, LIMIT_MS);
	HW_CHECK((ms[THEMES / 2 - 1] + ms[THEMES / 2]) / 2 < LIMIT_MS,
		"the median is not under 30 ms");
	return (hw_done());
}
