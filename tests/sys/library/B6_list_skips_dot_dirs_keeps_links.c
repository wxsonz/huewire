/* B6: a dot file, a subfolder, a link to a folder and a broken link are
** not listed; a link to a regular file is. sys/library/CONTRACT.md */
#include "library_test.h"

int	main(void)
{
	char	path[LT_PATH];
	char	other[LT_PATH];

	lt_session();
	lt_file(LT_CONFIG, "plain");
	lt_file(LT_CONFIG, ".hidden");
	lt_in(path, sizeof(path), LT_CONFIG, "subfolder");
	lt_mkdirs(path);
	lt_in(path, sizeof(path), LT_CONFIG, "subfolder/inner");
	lt_theme(path, 0x20);
	/* a link to a file outside the folder */
	snprintf(other, sizeof(other), "%s/elsewhere", g_hw_session);
	lt_theme(other, 0x30);
	lt_in(path, sizeof(path), LT_CONFIG, "link-to-file");
	HW_CHECK(symlink(other, path) == 0, "setup: symlink to a file");
	/* a link to a folder, and a link to nothing */
	snprintf(other, sizeof(other), "%s/ghostty", g_hw_session);
	lt_mkdirs(other);
	lt_in(path, sizeof(path), LT_CONFIG, "link-to-folder");
	HW_CHECK(symlink(other, path) == 0, "setup: symlink to a folder");
	lt_in(path, sizeof(path), LT_CONFIG, "link-to-nothing");
	HW_CHECK(symlink("/nonexistent/hw", path) == 0, "setup: broken link");
	lt_lists("dot file, subfolder, links", "link-to-file,plain");
	return (hw_done());
}
