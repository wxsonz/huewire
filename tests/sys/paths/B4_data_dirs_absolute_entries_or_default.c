/* B4: paths_data_dirs: the absolute entries in order, no trailing '/',
** empty and relative dropped; none left: /usr/local/share:/usr/share.
** sys/paths/CONTRACT.md */
#include "paths_test.h"

#define DEF "/usr/local/share:/usr/share"

int	main(void)
{
	hw_session_begin();
	pt_env("HOME", "/h/me");
	pt_env("XDG_DATA_DIRS", "/a");
	pt_dirs_is("one entry", "/a");
	pt_env("XDG_DATA_DIRS", "/a:/b:/c");
	pt_dirs_is("in order", "/a:/b:/c");
	pt_env("XDG_DATA_DIRS", "/c:/a:/b");
	pt_dirs_is("in order, not sorted", "/c:/a:/b");
	pt_env("XDG_DATA_DIRS", "/a/:/b//:/c");
	pt_dirs_is("trailing / removed", "/a:/b:/c");
	pt_env("XDG_DATA_DIRS", "/:/a");
	pt_dirs_is("root stays /", "/:/a");
	pt_env("XDG_DATA_DIRS", "///:/a");
	pt_dirs_is("root with several / stays /", "/:/a");
	pt_env("XDG_DATA_DIRS", "::/a::/b:");
	pt_dirs_is("empty entries dropped", "/a:/b");
	pt_env("XDG_DATA_DIRS", "rel:/a:./x:/b:x/y/");
	pt_dirs_is("relative entries dropped", "/a:/b");
	pt_env("XDG_DATA_DIRS", "/x/one dir:/y");
	pt_dirs_is("space kept", "/x/one dir:/y");
	pt_env("XDG_DATA_DIRS", "/a:/a");
	pt_dirs_is("repeats kept", "/a:/a");
	pt_env("XDG_DATA_DIRS", NULL);
	pt_dirs_is("unset", DEF);
	pt_env("XDG_DATA_DIRS", "");
	pt_dirs_is("empty", DEF);
	pt_env("XDG_DATA_DIRS", ":::");
	pt_dirs_is("only empty entries", DEF);
	pt_env("XDG_DATA_DIRS", "rel:./x::y/");
	pt_dirs_is("only relative and empty entries", DEF);
	/* HOME plays no part */
	pt_env("HOME", NULL);
	pt_env("XDG_DATA_DIRS", NULL);
	pt_dirs_is("HOME unset", DEF);
	pt_env("XDG_DATA_DIRS", "/a");
	pt_dirs_is("HOME unset, set", "/a");
	return (hw_done());
}
