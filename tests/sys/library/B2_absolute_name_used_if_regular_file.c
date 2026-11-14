/* B2: an absolute name is used as the path if it is a regular file; the
** theme folders are not searched for it. sys/library/CONTRACT.md */
#include "library_test.h"

int	main(void)
{
	char	abs[LT_PATH];
	char	path[LT_PATH];

	lt_session();
	snprintf(abs, sizeof(abs), "%s/elsewhere/My abs theme", g_hw_session);
	lt_theme(abs, 0x61);
	lt_finds("an absolute regular file", abs, abs);
	lt_loads("an absolute regular file", abs, abs, 0x61);
	/* a theme folder holding the same base name does not win */
	lt_in(path, sizeof(path), LT_CONFIG, "My abs theme");
	lt_theme(path, 0x62);
	lt_finds("absolute beats a folder's file", abs, abs);
	lt_loads("absolute beats a folder's file", abs, abs, 0x61);
	/* an absolute name that is missing, or a folder: no match */
	snprintf(abs, sizeof(abs), "%s/elsewhere/missing", g_hw_session);
	lt_find_fails("a missing absolute file", abs, ERR_NOT_FOUND);
	lt_load_fails("a missing absolute file", abs, ERR_NOT_FOUND);
	snprintf(abs, sizeof(abs), "%s/elsewhere", g_hw_session);
	lt_find_fails("an absolute folder", abs, ERR_NOT_FOUND);
	lt_load_fails("an absolute folder", abs, ERR_NOT_FOUND);
	/* and it is not looked up in a theme folder by its base name */
	lt_in(path, sizeof(path), LT_CONFIG, "gone");
	lt_theme(path, 0x63);
	snprintf(abs, sizeof(abs), "%s/elsewhere/gone", g_hw_session);
	lt_find_fails("a missing absolute file with a folder twin", abs,
		ERR_NOT_FOUND);
	return (hw_done());
}
