/* B1: a match is a regular file or a link to one; anything else in a
** theme folder is passed over. The path is not resolved: it is the
** folder, "/", name. sys/library/CONTRACT.md */
#include "library_test.h"

int	main(void)
{
	char	path[LT_PATH];
	char	target[LT_PATH];
	char	later[LT_PATH];

	lt_session();
	/* a link to a regular file elsewhere: the link's path is given */
	snprintf(target, sizeof(target), "%s/elsewhere/real theme", g_hw_session);
	lt_theme(target, 0x11);
	lt_in(path, sizeof(path), LT_CONFIG, "linked");
	lt_mkdirs(g_lt_dir[LT_CONFIG]);
	HW_CHECK(symlink(target, path) == 0, "setup: symlink");
	lt_finds("a link to a regular file", "linked", path);
	lt_loads("a link to a regular file", "linked", path, 0x11);
	/* a folder with the name: passed over */
	lt_in(path, sizeof(path), LT_CONFIG, "is-dir");
	lt_mkdirs(path);
	lt_in(later, sizeof(later), LT_DATA, "is-dir");
	lt_theme(later, 0x22);
	lt_finds("a folder is not a match", "is-dir", later);
	lt_loads("a folder is not a match", "is-dir", later, 0x22);
	/* a link to a folder: passed over */
	lt_in(path, sizeof(path), LT_CONFIG, "link-dir");
	HW_CHECK(symlink(g_hw_session, path) == 0, "setup: symlink");
	lt_in(later, sizeof(later), LT_DIRS1, "link-dir");
	lt_theme(later, 0x33);
	lt_finds("a link to a folder is not a match", "link-dir", later);
	lt_loads("a link to a folder is not a match", "link-dir", later, 0x33);
	/* a dangling link: passed over */
	lt_in(path, sizeof(path), LT_DATA, "dangling");
	lt_mkdirs(g_lt_dir[LT_DATA]);
	HW_CHECK(symlink("/nonexistent/hwtest/theme", path) == 0,
		"setup: symlink");
	lt_in(later, sizeof(later), LT_DIRS2, "dangling");
	lt_theme(later, 0x44);
	lt_finds("a dangling link is not a match", "dangling", later);
	lt_loads("a dangling link is not a match", "dangling", later, 0x44);
	/* a fifo: passed over (and never opened: that would block) */
	lt_in(path, sizeof(path), LT_CONFIG, "fifo");
	HW_CHECK(mkfifo(path, 0644) == 0, "setup: mkfifo");
	lt_in(later, sizeof(later), LT_DATA, "fifo");
	lt_theme(later, 0x55);
	lt_finds("a fifo is not a match", "fifo", later);
	lt_loads("a fifo is not a match", "fifo", later, 0x55);
	/* only things that are not matches: not found */
	lt_in(path, sizeof(path), LT_DIRS1, "nothing-regular");
	lt_mkdirs(path);
	lt_find_fails("only a folder with the name", "nothing-regular",
		ERR_NOT_FOUND);
	lt_load_fails("only a folder with the name", "nothing-regular",
		ERR_NOT_FOUND);
	return (hw_done());
}
