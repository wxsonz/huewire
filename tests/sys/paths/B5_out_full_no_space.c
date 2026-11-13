/* B5: when out fills up: ERR_NO_SPACE. sys/paths/CONTRACT.md */
#include "paths_test.h"

static void	no_space(const char *what, int kind, size_t cap)
{
	char	buf[64];
	char	msg[256];
	t_text	t;
	t_err	err;

	t = pt_text(buf, cap);
	if (kind < 0)
		err = paths_data_dirs(&t);
	else
		err = paths_dir((t_xdg)kind, &t);
	snprintf(msg, sizeof(msg), "%s (cap %zu): got %s, want ERR_NO_SPACE",
		what, cap, pt_err(err));
	HW_CHECK(err == ERR_NO_SPACE, msg);
}

int	main(void)
{
	char	what[128];
	int		k;

	hw_session_begin();
	/* each result is far longer than the room left after "pre:" */
	pt_env("HOME", "/h/me/a/long/enough/home");
	pt_env("XDG_CONFIG_HOME", "/v/a/long/enough/config");
	pt_env("XDG_DATA_HOME", NULL);
	pt_env("XDG_STATE_HOME", "");
	pt_env("XDG_CACHE_HOME", "rel");
	pt_env("XDG_RUNTIME_DIR", "/v/a/long/enough/runtime");
	for (k = 0; k < XDG_COUNT; k++)
	{
		snprintf(what, sizeof(what), "%s", g_pt_kind[k]);
		no_space(what, k, sizeof(PT_PREFIX));
		no_space(what, k, 12);
	}
	pt_env("XDG_DATA_DIRS", "/a/long/enough/one:/and/a/second/one");
	no_space("data dirs, set", -1, sizeof(PT_PREFIX));
	no_space("data dirs, set", -1, 24);
	pt_env("XDG_DATA_DIRS", NULL);
	no_space("data dirs, default", -1, sizeof(PT_PREFIX));
	no_space("data dirs, default", -1, 20);
	/* the same with room: fits (the result is not cut) */
	pt_dir_is("roomy", XDG_CONFIG, "/v/a/long/enough/config");
	pt_dirs_is("roomy", "/usr/local/share:/usr/share");
	return (hw_done());
}
