/* B1: a variable set to an absolute path gives that path, any trailing '/'
** removed, but '/' stays '/'. sys/paths/CONTRACT.md */
#include "paths_test.h"

static const char	*g_var[] = {"XDG_CONFIG_HOME", "XDG_DATA_HOME",
	"XDG_STATE_HOME", "XDG_CACHE_HOME", "XDG_RUNTIME_DIR"};

int	main(void)
{
	int	k;

	hw_session_begin();
	pt_env("HOME", "/h/me");
	for (k = 0; k < XDG_COUNT; k++)
	{
		pt_env(g_var[k], "/x/some dir");
		pt_dir_is("plain", (t_xdg)k, "/x/some dir");
		pt_env(g_var[k], "/x/a/");
		pt_dir_is("one trailing /", (t_xdg)k, "/x/a");
		pt_env(g_var[k], "/x/a///");
		pt_dir_is("several trailing /", (t_xdg)k, "/x/a");
		pt_env(g_var[k], "/");
		pt_dir_is("root", (t_xdg)k, "/");
		pt_env(g_var[k], "///");
		pt_dir_is("root, several /", (t_xdg)k, "/");
		pt_env(g_var[k], "/does/not/exist");
		pt_dir_is("a folder that doesn't exist", (t_xdg)k,
			"/does/not/exist");
	}
	/* each kind reads its own variable */
	pt_env("XDG_CONFIG_HOME", "/v/config");
	pt_env("XDG_DATA_HOME", "/v/data");
	pt_env("XDG_STATE_HOME", "/v/state");
	pt_env("XDG_CACHE_HOME", "/v/cache");
	pt_env("XDG_RUNTIME_DIR", "/v/runtime");
	pt_dir_is("own variable", XDG_CONFIG, "/v/config");
	pt_dir_is("own variable", XDG_DATA, "/v/data");
	pt_dir_is("own variable", XDG_STATE, "/v/state");
	pt_dir_is("own variable", XDG_CACHE, "/v/cache");
	pt_dir_is("own variable", XDG_RUNTIME, "/v/runtime");
	/* set, it wins even with HOME unset */
	pt_env("HOME", NULL);
	pt_dir_is("HOME unset", XDG_CONFIG, "/v/config");
	return (hw_done());
}
