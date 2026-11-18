/* B2: the default under $HOME when HOME ends in "/" (no doubled "/") or
** is "/" itself. The contract is silent here, so this is what the code
** does now: HOME's trailing "/"s are dropped, then the suffix added.
** sys/paths/CONTRACT.md */
#include "paths_test.h"

static const char	*g_home[] = {"/h/me/", "/h/me//", "/", "//"};
static const char	*g_prefix[] = {"/h/me", "/h/me", "", ""};
static const char	*g_suffix[XDG_COUNT] = {"/.config", "/.local/share",
	"/.local/state", "/.cache", NULL};
static const char	*g_var[] = {"XDG_CONFIG_HOME", "XDG_DATA_HOME",
	"XDG_STATE_HOME", "XDG_CACHE_HOME", "XDG_RUNTIME_DIR"};

int	main(void)
{
	char	want[64];
	char	what[64];
	size_t	h;
	int		k;

	hw_session_begin();
	for (k = 0; k < XDG_COUNT; k++)
		pt_env(g_var[k], NULL);
	for (h = 0; h < sizeof(g_home) / sizeof(*g_home); h++)
	{
		pt_env("HOME", g_home[h]);
		snprintf(what, sizeof(what), "HOME=%s", g_home[h]);
		for (k = 0; k < XDG_RUNTIME; k++)
		{
			snprintf(want, sizeof(want), "%s%s", g_prefix[h], g_suffix[k]);
			pt_dir_is(what, (t_xdg)k, want);
		}
	}
	return (hw_done());
}
