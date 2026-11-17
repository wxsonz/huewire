/* B11 (B1): for every target but hermes and kde, apply_paths for a theme and
** for a pair lists exactly the paths a following apply_run prints as
** "wrote", in order, a NUL after each; apply_paths itself writes, runs and
** records nothing. Each case has its own session: a first run writes all. */
#include "spicetify_test.h"

static const char *const	g_names[] = {"tmux", "ghostty", "mako", "fuzzel",
	"yazi", "claude", "nvim", "spicetify"};

/* claude writes only into the accounts config.toml names */
static const char *const	g_dirs[1] = {".claude"};
static const t_accent		g_cols[1] = {ACCENT_GREEN};
static const bool			g_mk[1] = {true};

/* the "wrote <path>" lines of out, each path NUL-terminated, in buf */
static size_t	wrote_paths(const char *out, char *buf, size_t cap)
{
	const char	*line;
	const char	*end;
	size_t		len;

	len = 0;
	for (line = out; *line != '\0'; line = end + 1)
	{
		end = strchr(line, '\n');
		if (end == NULL)
			break ;
		if (strncmp(line, "wrote ", 6) != 0)
			continue ;
		if (len + (size_t)(end - line) > cap)
			break ;
		memcpy(buf + len, line + 6, (size_t)(end - line) - 6);
		len += (size_t)(end - line) - 6;
		buf[len++] = '\0';
	}
	return (len);
}

static void	one(const char *name, const t_schemes *s, const char *what)
{
	static char	got[AT_OUT_CAP];
	static char	want[AT_OUT_CAP];
	t_target	t;
	t_text		paths;
	t_tlog		tl;
	t_config	cfg;
	size_t		wlen;

	hw_session_end();
	hw_session_begin();
	if (strcmp(name, "claude") == 0)
		at_claude_config(&cfg, SIDE_DARK, 1, g_dirs, g_cols, g_mk);
	t = TARGET_COUNT;
	HW_CHECK(apply_target_named(name, &t), name);
	paths = text_init(got, sizeof(got));
	HW_CHECK(apply_paths(t, s, &paths) == ERR_OK, "apply_paths is not ERR_OK");
	HW_CHECK(paths.len > 0, name);
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "apply_paths ran an action");
	if (paths.len > 0)
		HW_CHECK(!at_exists(got), "apply_paths wrote the first file");
	at_log_init(&tl);
	HW_CHECK(apply_run(t, s, &tl.log) == ERR_OK, "apply_run is not ERR_OK");
	wlen = wrote_paths(tl.log.out.data, want, sizeof(want));
	if (wlen != paths.len || memcmp(got, want, wlen) != 0)
	{
		fprintf(stderr, "%s, %s:\n--- apply_paths ---\n%.*s\n--- wrote ---\n"
			"%.*s\n", name, what, (int)paths.len, got, (int)wlen, want);
		HW_CHECK(0, "apply_paths is not exactly apply_run's wrote paths");
	}
}

int	main(void)
{
	t_schemes	single;
	t_schemes	pair;
	size_t		i;

	single = at_single(5);
	pair = at_pair(3, 4);
	for (i = 0; i < sizeof(g_names) / sizeof(g_names[0]); i++)
	{
		one(g_names[i], &single, "a theme");
		one(g_names[i], &pair, "a pair");
	}
	return (hw_done());
}
