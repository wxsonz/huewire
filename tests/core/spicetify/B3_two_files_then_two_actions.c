/* B3: exactly two files, then those two actions: refresh when prev[0]
** has a [Backup] section whose version is not blank; else backup apply.
** core/spicetify/CONTRACT.md */
#include "spicetify_test.h"

static char		g_buf[TT_BUF];

static void	check_action_config(const t_render *r, uint32_t a)
{
	static const char *const	want[8] = {
		"spicetify", "-q", "-n", "config", "current_theme", "huewire",
		"color_scheme", "huewire"
	};

	HW_CHECK(r->action[a].argc == 8, "config action has 8 args");
	for (uint32_t i = 0; i < 8; i++)
	{
		const char	*arg = render_arg(r, a, i);

		HW_CHECK(arg && strcmp(arg, want[i]) == 0, "config action arg matches");
	}
	HW_CHECK(render_arg(r, a, 8) == NULL, "config action has no 9th arg");
}

static void	check_action1_refresh(const t_render *r)
{
	static const char *const	want[4] = {
		"spicetify", "-q", "-n", "refresh"
	};

	HW_CHECK(r->action[1].argc == 4, "action 1 refresh has 4 args");
	for (uint32_t i = 0; i < 4; i++)
	{
		const char	*arg = render_arg(r, 1, i);

		HW_CHECK(arg && strcmp(arg, want[i]) == 0, "refresh arg matches");
	}
	HW_CHECK(render_arg(r, 1, 4) == NULL, "refresh has no 5th arg");
}

static void	check_action1_backup(const t_render *r)
{
	static const char *const	want[5] = {
		"spicetify", "-q", "-n", "backup", "apply"
	};

	HW_CHECK(r->action[1].argc == 5, "action 1 backup apply has 5 args");
	for (uint32_t i = 0; i < 5; i++)
	{
		const char	*arg = render_arg(r, 1, i);

		HW_CHECK(arg && strcmp(arg, want[i]) == 0, "backup arg matches");
	}
	HW_CHECK(render_arg(r, 1, 5) == NULL, "backup has no 6th arg");
}

static void	one_render(const t_schemes *s, const char *config,
	const char *prev0, bool want_refresh, const char *what)
{
	t_target_in	in;
	t_render	r;
	t_err		err;
	char		want_ini[PATH_MAX_LEN];
	char		want_css[PATH_MAX_LEN];
	const char	*d0;
	const char	*d1;
	size_t		h_ini_len;
	size_t		h_css_len;

	in = tt_in(s, config, prev0);
	r = render_init(g_buf, sizeof(g_buf));
	err = spicetify_render(&in, &r);
	tt_not_built(err);
	HW_CHECK(err == ERR_OK && r.err == ERR_OK, "ERR_OK");
	HW_CHECK(r.nfiles == 2, "exactly two files");
	HW_CHECK(r.nactions == 2, "exactly two actions");
	if (r.nfiles != 2 || r.nactions != 2)
		return ;
	snprintf(want_ini, sizeof(want_ini),
		"%s/spicetify/Themes/huewire/color.ini", config);
	snprintf(want_css, sizeof(want_css),
		"%s/spicetify/Themes/huewire/user.css", config);
	HW_CHECK(strcmp(render_path(&r, 0), want_ini) == 0, "path 0 color.ini");
	HW_CHECK(strcmp(render_path(&r, 1), want_css) == 0, "path 1 user.css");
	d0 = render_data(&r, 0);
	h_ini_len = strlen(TT_HEADER_INI "\n");
	HW_CHECK(d0 && r.file[0].len > h_ini_len
		&& memcmp(d0, TT_HEADER_INI "\n", h_ini_len) == 0,
		"color.ini header line");
	HW_CHECK(d0 && strstr(d0, "\n[huewire]\n") != NULL, "[huewire] section");
	HW_CHECK(d0 && memchr(d0, '\0', r.file[0].len) == NULL,
		"color.ini has no NUL byte");
	HW_CHECK(r.file[0].len > 0 && d0[r.file[0].len - 1] == '\n',
		"color.ini ends with newline");
	d1 = render_data(&r, 1);
	h_css_len = strlen(TT_HEADER_CSS "\n");
	HW_CHECK(d1 && r.file[1].len == h_css_len
		&& memcmp(d1, TT_HEADER_CSS "\n", h_css_len) == 0,
		"user.css matches exact one line");
	check_action_config(&r, 0);
	if (want_refresh)
		check_action1_refresh(&r);
	else
		check_action1_backup(&r);
	HW_CHECK(!r.open, what);
}

/* earlier files and actions stay first */
static void	appends(const t_schemes *s)
{
	t_target_in			in;
	t_render			r;
	const char *const	argv[1] = {"true"};

	in = tt_in(s, "/c", NULL);
	r = render_init(g_buf, sizeof(g_buf));
	render_file_begin(&r, "/before");
	render_file_end(&r);
	render_action(&r, 1, argv);
	tt_not_built(spicetify_render(&in, &r));
	HW_CHECK(r.err == ERR_OK, "appends: ERR_OK");
	HW_CHECK(r.nfiles == 3 && r.nactions == 3, "appends: 3 files and actions");
	if (r.nfiles != 3 || r.nactions != 3)
		return ;
	HW_CHECK(strcmp(render_path(&r, 0), "/before") == 0
		&& strcmp(render_path(&r, 1),
			"/c/spicetify/Themes/huewire/color.ini") == 0
		&& strcmp(render_path(&r, 2),
			"/c/spicetify/Themes/huewire/user.css") == 0,
		"appends: order of files");
	HW_CHECK(strcmp(render_arg(&r, 0, 0), "true") == 0,
		"appends: earlier action stays first");
	check_action_config(&r, 1);
}

int	main(void)
{
	static t_schemes	single;
	static t_schemes	pair;

	tt_single(&single, TT_DARK);
	tt_pair(&pair);
	/* refresh cases */
	one_render(&single, TT_CONFIG, "[Backup]\nversion = 1.2.3\n", true,
		"refresh for [Backup] version");
	one_render(&single, TT_CONFIG, "[Backup]\nVERSION: x\n", true,
		"refresh for VERSION: x");
	one_render(&single, TT_CONFIG,
		"# comment\n[Backup]\nfoo=bar\nversion = 0.9.1\n", true,
		"refresh with comments and extra keys");
	one_render(&single, TT_CONFIG,
		"[Backup]\nversion = \nversion = 2\n", true,
		"refresh when last version wins");
	/* backup apply cases */
	one_render(&single, TT_CONFIG, NULL, false,
		"backup apply for NULL prev[0]");
	one_render(&single, TT_CONFIG, "", false,
		"backup apply for empty text");
	one_render(&single, TT_CONFIG, "[Backup]\nversion =  \n", false,
		"backup apply for blank version");
	one_render(&single, TT_CONFIG, "[Other]\nversion = 1.2.3\n", false,
		"backup apply for version in other section");
	one_render(&single, TT_CONFIG, "[backup]\nversion = 1.2.3\n", false,
		"backup apply for lowercase [backup]");
	one_render(&single, TT_CONFIG,
		"[Backup]\nversion = 1\nversion = \n", false,
		"backup apply when last version is blank");
	one_render(&pair, TT_CONFIG, "[Backup]\nversion = 1\n", true,
		"pair with backup version");
	one_render(&pair, "/opt/cfg", NULL, false,
		"pair without backup version");
	appends(&single);
	appends(&pair);
	return (hw_done());
}
