/* B7: a config config_load refuses (a wrong value, bad syntax, a key set
** twice, a config.toml that is a folder): for every target, apply_run
** returns config_load's error, err holds config_load's line, and nothing
** is rendered, written or run ("~/.claude" is there, so a run on the
** defaults would write). */
#include "apply_test.h"

static const char	*g_names[] = {"tmux", "ghostty", "mako", "fuzzel",
	"yazi", "claude"};
static const t_target	g_targets[] = {TARGET_TMUX, TARGET_GHOSTTY,
	TARGET_MAKO, TARGET_FUZZEL, TARGET_YAZI, TARGET_CLAUDE};

/* 1 when nothing a target writes is there */
static int	nothing_written(void)
{
	static const char	*apps[] = {"tmux", "ghostty", "mako", "fuzzel",
		"yazi"};
	char				path[PATH_MAX_LEN];
	size_t				i;
	int					ok;

	ok = 1;
	for (i = 0; i < sizeof(apps) / sizeof(apps[0]); i++)
	{
		snprintf(path, sizeof(path), "%s/%s", getenv("XDG_CONFIG_HOME"),
			apps[i]);
		if (at_exists(path))
		{
			fprintf(stderr, "written: %s\n", path);
			ok = 0;
		}
	}
	at_hpath(path, sizeof(path), ".claude/themes");
	if (at_exists(path))
	{
		fprintf(stderr, "written: %s\n", path);
		ok = 0;
	}
	return (ok);
}

static void	one(const char *what)
{
	t_config	c;
	char		ebuf[AT_ERR_CAP];
	t_text		e;
	t_err		want;
	t_err		got;
	t_schemes	s;
	t_tlog		t;
	size_t		i;
	t_target	tg;

	memset(ebuf, 0, sizeof(ebuf));
	e = (t_text){ebuf, sizeof(ebuf), 0, false};
	want = config_load(&c, &e);
	if (want == ERR_OK || e.len == 0)
	{
		fprintf(stderr, "%s: config_load gives %d, err \"%s\"\n", what,
			(int)want, ebuf);
		HW_CHECK(0, "config_load does not refuse the test's config "
			"(sys/config not built?)");
		return ;
	}
	if (ebuf[e.len - 1] == '\n')
		ebuf[e.len - 1] = '\0';
	s = at_pair(1, 2);
	for (i = 0; i < sizeof(g_names) / sizeof(g_names[0]); i++)
	{
		tg = TARGET_COUNT;
		HW_CHECK(apply_target_named(g_names[i], &tg) && tg == g_targets[i],
			g_names[i]);
		at_log_init(&t);
		got = apply_run(g_targets[i], &s, &t.log);
		if (got != want)
		{
			fprintf(stderr, "%s, %s: apply_run is %d, config_load %d\n",
				what, g_names[i], (int)got, (int)want);
			HW_CHECK(0, "apply_run does not return config_load's error");
		}
		if (strstr(t.log.err.data, ebuf) == NULL)
		{
			fprintf(stderr, "%s, %s: err \"%s\" lacks \"%s\"\n", what,
				g_names[i], t.log.err.data, ebuf);
			HW_CHECK(0, "err does not hold config_load's line");
		}
		HW_CHECK(at_one_line(&t.log.err), "err is not one line");
		HW_CHECK(t.log.out.len == 0, "out is not empty");
		HW_CHECK(!t.log.reload_failed, "reload_failed is set");
		HW_CHECK(nothing_written(), "a refused config still wrote files");
		HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
			"an action was recorded");
	}
}

int	main(void)
{
	char	path[PATH_MAX_LEN];

	hw_session_begin();
	at_hpath(path, sizeof(path), ".claude");
	mkdir(path, 0755);
	at_write_config("accent = \"purple\"\n");
	one("a wrong accent");
	at_write_config("# a comment\nkde_side = \"light\"\nclaude_side = \n");
	one("bad syntax");
	at_write_config("accent = \"red\"\naccent = \"green\"\n");
	one("a key set twice");
	at_write_config("claude_accounts = { \"~/.claude\" = \"blue\" }\n"
		"kde_side = true\n");
	one("a known key of the wrong type");
	snprintf(path, sizeof(path), "%s/huewire/config.toml",
		getenv("XDG_CONFIG_HOME"));
	unlink(path);
	mkdir(path, 0755);
	one("config.toml a folder");
	return (hw_done());
}
