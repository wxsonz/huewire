/* B3: a default is needed and HOME is unset, empty or relative:
** ERR_NOT_FOUND, and out unchanged. sys/paths/CONTRACT.md */
#include "paths_test.h"

static const char	*g_var[] = {"XDG_CONFIG_HOME", "XDG_DATA_HOME",
	"XDG_STATE_HOME", "XDG_CACHE_HOME", "XDG_RUNTIME_DIR"};
static const char	*g_home[] = {NULL, "", "h/me", "./h"};
static const char	*g_how[] = {"HOME unset", "HOME empty",
	"HOME relative h/me", "HOME relative ./h"};

int	main(void)
{
	char	buf[PATH_MAX_LEN];
	char	what[256];
	t_text	t;
	size_t	h;
	int		k;

	hw_session_begin();
	for (h = 0; h < sizeof(g_home) / sizeof(*g_home); h++)
	{
		pt_env("HOME", g_home[h]);
		for (k = 0; k < XDG_COUNT; k++)
		{
			pt_env(g_var[k], NULL);
			t = pt_text(buf, sizeof(buf));
			snprintf(what, sizeof(what), "%s: %s, variable unset",
				g_pt_kind[k], g_how[h]);
			pt_unchanged(what, paths_dir((t_xdg)k, &t), ERR_NOT_FOUND,
				&t, buf, sizeof(buf));
			pt_env(g_var[k], "relative");
			t = pt_text(buf, sizeof(buf));
			snprintf(what, sizeof(what), "%s: %s, variable relative",
				g_pt_kind[k], g_how[h]);
			pt_unchanged(what, paths_dir((t_xdg)k, &t), ERR_NOT_FOUND,
				&t, buf, sizeof(buf));
		}
		/* no default needed: HOME doesn't matter */
		pt_env("XDG_CACHE_HOME", "/v/cache");
		snprintf(what, sizeof(what), "%s, variable set", g_how[h]);
		pt_dir_is(what, XDG_CACHE, "/v/cache");
		pt_env("XDG_CACHE_HOME", NULL);
	}
	return (hw_done());
}
