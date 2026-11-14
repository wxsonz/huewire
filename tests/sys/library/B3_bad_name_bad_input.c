/* B3: an empty name, a relative name holding "/", "." or "..":
** ERR_BAD_INPUT, even when a file at that relative path exists.
** sys/library/CONTRACT.md */
#include "library_test.h"

int	main(void)
{
	static const char	*bad[] = {"", "a/b", "./x", "../x", "x/", "a/../x",
		".", "..", "a/", NULL};
	char				path[LT_PATH];
	char				msg[128];
	int					i;

	lt_session();
	/* files a lookup that joins the name blindly would find */
	lt_in(path, sizeof(path), LT_CONFIG, "a/b");
	lt_theme(path, 0x71);
	lt_in(path, sizeof(path), LT_CONFIG, "x");
	lt_theme(path, 0x72);
	lt_in(path, sizeof(path), LT_DATA, "x");
	lt_theme(path, 0x73);
	for (i = 0; bad[i] != NULL; i++)
	{
		snprintf(msg, sizeof(msg), "bad name %d", i);
		lt_find_fails(msg, bad[i], ERR_BAD_INPUT);
		lt_load_fails(msg, bad[i], ERR_BAD_INPUT);
	}
	/* names that only look close are fine */
	lt_in(path, sizeof(path), LT_CONFIG, "...");
	lt_theme(path, 0x74);
	lt_finds("\"...\" is a name", "...", path);
	lt_in(path, sizeof(path), LT_CONFIG, "..x");
	lt_theme(path, 0x75);
	lt_finds("\"..x\" is a name", "..x", path);
	lt_loads("\"..x\" is a name", "..x", path, 0x75);
	return (hw_done());
}
