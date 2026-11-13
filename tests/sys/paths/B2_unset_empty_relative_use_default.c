/* B2: unset, empty or relative variable: the default under $HOME;
** XDG_RUNTIME_DIR has none: ERR_NOT_FOUND. sys/paths/CONTRACT.md */
#include "paths_test.h"

static const char	*g_var[] = {"XDG_CONFIG_HOME", "XDG_DATA_HOME",
	"XDG_STATE_HOME", "XDG_CACHE_HOME"};
static const char	*g_def[] = {"/h/me/.config", "/h/me/.local/share",
	"/h/me/.local/state", "/h/me/.cache"};
static const char	*g_ignored[] = {NULL, "", "rel/dir", "./x", "x/",
	"~/conf"};
static const char	*g_how[] = {"unset", "empty", "relative rel/dir",
	"relative ./x", "relative x/", "relative ~/conf"};

static void	runtime_not_found(const char *what)
{
	char	buf[64];
	char	msg[256];
	t_text	t;
	t_err	err;

	t = pt_text(buf, sizeof(buf));
	err = paths_dir(XDG_RUNTIME, &t);
	snprintf(msg, sizeof(msg), "XDG_RUNTIME: %s: got %s, want ERR_NOT_FOUND",
		what, pt_err(err));
	HW_CHECK(err == ERR_NOT_FOUND, msg);
}

int	main(void)
{
	size_t	k;
	size_t	i;

	hw_session_begin();
	pt_env("HOME", "/h/me");
	for (k = 0; k < 4; k++)
	{
		for (i = 0; i < sizeof(g_ignored) / sizeof(*g_ignored); i++)
		{
			pt_env(g_var[k], g_ignored[i]);
			pt_dir_is(g_how[i], (t_xdg)k, g_def[k]);
		}
		/* the other variables set don't matter */
		pt_env(g_var[(k + 1) % 4], "/elsewhere");
		pt_env(g_var[k], NULL);
		pt_dir_is("unset, another set", (t_xdg)k, g_def[k]);
		pt_env(g_var[(k + 1) % 4], NULL);
	}
	for (i = 0; i < sizeof(g_ignored) / sizeof(*g_ignored); i++)
	{
		pt_env("XDG_RUNTIME_DIR", g_ignored[i]);
		runtime_not_found(g_how[i]);
	}
	return (hw_done());
}
