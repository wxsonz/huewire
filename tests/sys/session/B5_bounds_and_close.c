/* B5: i out of range gives ERR_BAD_INPUT and writes nothing; close twice
** and close of a zeroed session are fine (ASan clean). */
#include "session_test.h"

static void	check_nothing_written(const char *root)
{
	t_st_files	f;
	char		rec[ST_PATH];

	st_collect(root, &f);
	HW_CHECK(f.count == 0, "nothing written to session folders");
	snprintf(rec, sizeof(rec), "%s/record", root);
	HW_CHECK(!at_exists(rec), "nothing recorded");
}

int	main(void)
{
	char		root[ST_ROOT];
	char		dirs[ST_PATH];
	char		theme[ST_PATH];
	t_session	s;
	t_session	z;
	t_tlog		t;

	hw_session_begin();
	snprintf(root, sizeof(root), "%s/b5", g_hw_session);
	st_init_root(root);
	snprintf(dirs, sizeof(dirs), "%s/share", root);
	st_set_env(root, dirs);

	/* 1. empty browse: index 0 is out of range */
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "open empty");
	HW_CHECK(s.browse.count == 0, "empty browse count == 0");
	at_log_init(&t);
	HW_CHECK(session_preview(&s, 0, TIER_LIVE, &t.log) == ERR_BAD_INPUT,
		"preview 0 on empty returns ERR_BAD_INPUT");
	HW_CHECK(session_commit(&s, 0, &t.log) == ERR_BAD_INPUT,
		"commit 0 on empty returns ERR_BAD_INPUT");
	check_nothing_written(root);
	session_close(&s);

	/* 2. non-empty browse: count, count + 10, UINT32_MAX */
	snprintf(theme, sizeof(theme), "%s/share/ghostty/themes/only-one", root);
	st_write_file(theme,
		"background = #121418\nforeground = #e0e0e0\npalette = 4=#4080c0\n");
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "open one");
	HW_CHECK(s.browse.count == 1, "browse count == 1");
	at_log_init(&t);
	HW_CHECK(session_preview(&s, 1, TIER_LIVE, &t.log) == ERR_BAD_INPUT,
		"preview count returns ERR_BAD_INPUT");
	HW_CHECK(session_preview(&s, 10, TIER_ALL, &t.log) == ERR_BAD_INPUT,
		"preview count+9 returns ERR_BAD_INPUT");
	HW_CHECK(session_preview(&s, UINT32_MAX, TIER_SETTLED, &t.log)
		== ERR_BAD_INPUT, "preview UINT32_MAX returns ERR_BAD_INPUT");
	HW_CHECK(session_commit(&s, 1, &t.log) == ERR_BAD_INPUT,
		"commit count returns ERR_BAD_INPUT");
	check_nothing_written(root);

	/* 3. close twice and close of a zeroed session */
	session_close(&s);
	session_close(&s);
	memset(&z, 0, sizeof(z));
	session_close(&z);
	return (hw_done());
}
