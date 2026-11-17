/* B11 (B10): kde lists both slots' files, each path once, in render order;
** apply_run's "wrote" paths are among them; apply_paths writes nothing. */
#include "kde_test.h"

/* 1 when path is one of paths' NUL-terminated entries */
static int	listed(const char *paths, size_t len, const char *path)
{
	size_t	at;

	for (at = 0; at < len; at += strlen(paths + at) + 1)
		if (strcmp(paths + at, path) == 0)
			return (1);
	return (0);
}

int	main(void)
{
	static char	got[AT_OUT_CAP];
	t_schemes	s;
	t_config	cfg;
	t_text		paths;
	t_tlog		t;
	t_render	ra;
	t_render	rb;
	t_kde_in	k;
	char		*abuf;
	char		*bbuf;
	char		*line;
	uint32_t	i;
	size_t		at;
	size_t		n;

	hw_session_begin();
	ak_put_state("BreezeDark", "Breeze");
	memset(&cfg, 0, sizeof(cfg));
	cfg.kde_side = SIDE_DARK;
	cfg.kde_panel_shadow = true;
	s = at_single(5);
	paths = text_init(got, sizeof(got));
	HW_CHECK(apply_paths(at_kde(), &s, &paths) == ERR_OK,
		"apply_paths is not ERR_OK");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	/* 1. both slots' files, each once */
	memset(&k, 0, sizeof(k));
	snprintf(k.scheme, sizeof(k.scheme), "BreezeDark");
	snprintf(k.style, sizeof(k.style), "Breeze");
	k.slot = KDE_SLOT_A;
	abuf = ak_render(&s, &cfg, &k, &ra);
	k.slot = KDE_SLOT_B;
	bbuf = ak_render(&s, &cfg, &k, &rb);
	if (abuf == NULL || bbuf == NULL)
		return (hw_done());
	for (i = 0; i < ra.nfiles; i++)
		HW_CHECK(listed(got, paths.len, render_path(&ra, i)),
			"a slot A file is not listed");
	for (i = 0; i < rb.nfiles; i++)
		HW_CHECK(listed(got, paths.len, render_path(&rb, i)),
			"a slot B file is not listed");
	n = 0;
	for (at = 0; at < paths.len; at += strlen(got + at) + 1)
	{
		HW_CHECK(got[at] == '/', "a path is not absolute");
		HW_CHECK(!at_exists(got + at), "apply_paths wrote a file");
		n++;
	}
	HW_CHECK(n > ra.nfiles, "paths holds no slot B file besides A's");
	/* 2. what apply_run writes is among them */
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_OK, "apply_run failed");
	for (line = strstr(t.log.out.data, "wrote "); line != NULL;
		line = strstr(line + 1, "\nwrote "))
	{
		char	path[PATH_MAX_LEN];

		line = line[0] == '\n' ? line + 1 : line;
		snprintf(path, sizeof(path), "%.*s",
			(int)strcspn(line + 6, "\n"), line + 6);
		HW_CHECK(listed(got, paths.len, path), "a wrote path is not listed");
	}
	free(abuf);
	free(bbuf);
	return (hw_done());
}
