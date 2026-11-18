/* B1: save then load gives the marks back (names with spaces, #, UTF-8;
** MARKS_MAX favourites; recent order kept); second save leaves mtime alone.
** sys/marks/CONTRACT.md */
#include "marks_test.h"

static void	test_special_names(void)
{
	static t_marks	m;
	static char		buf[4096];
	const char		*want;
	long			n;

	mk_clear();
	memset(&m, 0, sizeof(m));
	m.nfav = 3;
	snprintf(m.fav[0], NAME_MAX_LEN, "Kanagawa Wave");
	snprintf(m.fav[1], NAME_MAX_LEN, "# not a comment");
	snprintf(m.fav[2], NAME_MAX_LEN, "Ünïcode 日本語 🌙");
	m.nrecent = 2;
	snprintf(m.recent[0], NAME_MAX_LEN, "  spaces  ");
	snprintf(m.recent[1], NAME_MAX_LEN, "fav fake");
	m.nhidden = 1;
	snprintf(m.hidden[0], NAME_MAX_LEN, "hidden_one");
	HW_CHECK(marks_save(&m) == ERR_OK, "save special names failed");
	want = "fav Kanagawa Wave\nfav # not a comment\n"
		"fav Ünïcode 日本語 🌙\nrecent   spaces  \n"
		"recent fav fake\nhidden hidden_one\n";
	n = mk_read(buf, sizeof(buf));
	HW_CHECK(n == (long)strlen(want) && strcmp(buf, want) == 0,
		"file contents mismatch for special names");
	mk_same("special names", &m);
}

static void	test_max_fav_and_mtime(void)
{
	static t_marks	m;
	char			path[1024];
	struct stat		a;
	struct stat		b;
	struct timespec	old[2];
	uint32_t		i;

	mk_clear();
	memset(&m, 0, sizeof(m));
	for (i = 0; i < MARKS_MAX; i++)
		snprintf(m.fav[i], NAME_MAX_LEN, "fav-%03u", i);
	m.nfav = MARKS_MAX;
	for (i = 0; i < MARKS_RECENT; i++)
		snprintf(m.recent[i], NAME_MAX_LEN, "rec-%02u", i);
	m.nrecent = MARKS_RECENT;
	for (i = 0; i < MARKS_MAX; i++)
		snprintf(m.hidden[i], NAME_MAX_LEN, "hid-%03u", i);
	m.nhidden = MARKS_MAX;
	HW_CHECK(marks_save(&m) == ERR_OK, "save full marks failed");
	mk_same("full marks", &m);
	mk_path(path, sizeof(path));
	old[0].tv_sec = 1000000000;
	old[0].tv_nsec = 0;
	old[1] = old[0];
	if (utimensat(AT_FDCWD, path, old, 0) != 0 || stat(path, &a) != 0)
	{
		perror("test setup");
		exit(2);
	}
	HW_CHECK(marks_save(&m) == ERR_OK, "second save failed");
	HW_CHECK(stat(path, &b) == 0 && b.st_ino == a.st_ino
		&& b.st_mtim.tv_sec == a.st_mtim.tv_sec
		&& b.st_mtim.tv_nsec == a.st_mtim.tv_nsec,
		"second save of identical marks modified the file");
}

static void	test_empty_saved_overrides_seed(void)
{
	static t_marks	m;
	const char		*cfg;

	mk_clear();
	cfg = "theme = Should Not Seed\n";
	mk_put_ghostty("config", cfg, strlen(cfg));
	memset(&m, 0, sizeof(m));
	HW_CHECK(marks_save(&m) == ERR_OK, "save empty marks failed");
	mk_same("empty saved", &m);
}

int	main(void)
{
	hw_session_begin();
	test_special_names();
	test_max_fav_and_mtime();
	test_empty_saved_overrides_seed();
	return (hw_done());
}
