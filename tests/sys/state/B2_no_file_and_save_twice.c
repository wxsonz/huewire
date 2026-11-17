/* B2: no file: count 0, ERR_OK. A second save of the same choice leaves
** the file's mtime alone. sys/state/CONTRACT.md */
#include "state_test.h"

int	main(void)
{
	t_choice	c;
	t_choice	got;
	char		path[1024];
	struct stat	a;
	struct stat	b;
	struct timespec	old[2];

	hw_session_begin();
	st_loads("no file", &got, ERR_OK);
	HW_CHECK(got.count == 0, "no file: count is not 0");
	c = st_choice(2, "Dawn", "Night");
	HW_CHECK(state_save(&c) == ERR_OK, "first save failed");
	st_path(path, sizeof(path));
	old[0].tv_sec = 1000000000;
	old[0].tv_nsec = 0;
	old[1] = old[0];
	if (utimensat(AT_FDCWD, path, old, 0) != 0 || stat(path, &a) != 0)
	{
		perror("test setup");
		return (2);
	}
	HW_CHECK(state_save(&c) == ERR_OK, "second save failed");
	HW_CHECK(stat(path, &b) == 0 && b.st_ino == a.st_ino
		&& b.st_mtim.tv_sec == a.st_mtim.tv_sec
		&& b.st_mtim.tv_nsec == a.st_mtim.tv_nsec,
		"a second save of the same choice changed the file");
	c = st_choice(1, "Other", NULL);
	HW_CHECK(state_save(&c) == ERR_OK, "third save failed");
	HW_CHECK(stat(path, &b) == 0 && b.st_mtim.tv_sec != a.st_mtim.tv_sec,
		"a different choice did not change the file");
	return (hw_done());
}
