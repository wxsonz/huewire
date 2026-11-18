/* B3: when the buffer fills, cap is 0, or a 33rd file, a 17th action or
** a 17th argument is added, err becomes ERR_NO_SPACE and stays; nothing
** is added after that. render_file_begin or render_action while a file
** is open, or render_file_end with none open, is ERR_BAD_INPUT the same
** way. core/render/CONTRACT.md */
#include "render_test.h"

static char	g_buf[1 << 16];

/* the error stays and nothing more goes in, whatever comes next */
static void	check_sticks(t_render *r, t_err want, const char *what)
{
	t_rt_snap	s;
	char		msg[128];

	RT_ERR(r, want, what);
	s = rt_snap(r);
	rt_try_all(r);
	render_file_end(r);
	render_file_begin(r, "/a");
	render_file_begin(r, "/b");
	snprintf(msg, sizeof(msg), "%s, then more calls", what);
	RT_ERR(r, want, msg);
	RT_SAME(r, s, msg);
}

static void	test_33rd_file(void)
{
	t_render	r;
	char		path[32];
	uint32_t	i;

	r = render_init(g_buf, sizeof(g_buf));
	for (i = 0; i < RENDER_FILES_MAX; i++)
	{
		snprintf(path, sizeof(path), "/f%u", i);
		rt_file(&r, path, "x", 1);
	}
	RT_ERR(&r, ERR_OK, "32 files fit");
	HW_CHECK(r.nfiles == 32, "32 files: nfiles should be 32");
	rt_file(&r, "/f32", "x", 1);
	RT_ERR(&r, ERR_NO_SPACE, "33rd file");
	HW_CHECK(r.nfiles == 32, "33rd file: nfiles should stay 32");
	HW_CHECK(render_path(&r, 32) == NULL, "33rd file: path 32 not NULL");
	check_sticks(&r, ERR_NO_SPACE, "33rd file");
	HW_CHECK(r.nactions == 0, "33rd file: an action was added after it");
}

static void	test_17th_action(void)
{
	static const char *const	argv[] = {"run"};
	t_render					r;
	uint32_t					i;

	r = render_init(g_buf, sizeof(g_buf));
	for (i = 0; i < RENDER_ACTIONS_MAX; i++)
		render_action(&r, 1, argv);
	RT_ERR(&r, ERR_OK, "16 actions fit");
	HW_CHECK(r.nactions == 16, "16 actions: nactions should be 16");
	render_action(&r, 1, argv);
	RT_ERR(&r, ERR_NO_SPACE, "17th action");
	HW_CHECK(r.nactions == 16, "17th action: nactions should stay 16");
	HW_CHECK(render_arg(&r, 16, 0) == NULL, "17th action: arg not NULL");
	check_sticks(&r, ERR_NO_SPACE, "17th action");
	HW_CHECK(r.nfiles == 0, "17th action: a file was added after it");
}

static void	test_17_args(void)
{
	const char	*argv[ACTION_ARGS_MAX + 1];
	char		s[ACTION_ARGS_MAX + 1][8];
	t_render	r;
	uint32_t	k;

	for (k = 0; k <= ACTION_ARGS_MAX; k++)
	{
		snprintf(s[k], sizeof(s[k]), "a%u", k);
		argv[k] = s[k];
	}
	r = render_init(g_buf, sizeof(g_buf));
	render_action(&r, ACTION_ARGS_MAX, argv);
	RT_ERR(&r, ERR_OK, "16 arguments fit");
	HW_CHECK(r.nactions == 1, "16 arguments: one action");
	HW_CHECK(render_arg(&r, 0, 15) != NULL
		&& strcmp(render_arg(&r, 0, 15), "a15") == 0,
		"16 arguments: arg 15 should be \"a15\"");
	render_action(&r, ACTION_ARGS_MAX + 1, argv);
	RT_ERR(&r, ERR_NO_SPACE, "17 arguments");
	HW_CHECK(r.nactions <= 2, "17 arguments: too many actions");
	HW_CHECK(render_arg(&r, 0, 16) == NULL, "17 arguments: arg 16 of 0");
	check_sticks(&r, ERR_NO_SPACE, "17 arguments");
}

/* the path does not fit the buffer */
static void	test_full_on_path(void)
{
	static char	buf[16];
	t_render	r;

	r = render_init(buf, sizeof(buf));
	render_file_begin(&r, "/a/path/longer/than/sixteen/bytes");
	RT_ERR(&r, ERR_NO_SPACE, "path too long for the buffer");
	HW_CHECK(r.text.len < sizeof(buf), "text.len past cap");
	check_sticks(&r, ERR_NO_SPACE, "path too long");
	HW_CHECK(r.nactions == 0, "path too long: an action was added");
}

/* the data the target appends does not fit: render_file_end sees it */
static void	test_full_on_data(void)
{
	static char	buf[32];
	t_render	r;

	r = render_init(buf, sizeof(buf));
	render_file_begin(&r, "/p");
	RT_ERR(&r, ERR_OK, "short path fits");
	text_put(&r.text, "this data is far too long for a 32 byte buffer");
	HW_CHECK(r.open, "data overflowed: file stays open until end");
	render_file_end(&r);
	RT_ERR(&r, ERR_NO_SPACE, "data overflowed the buffer");
	HW_CHECK(!r.open, "data overflowed: render_file_end closes the file");
	HW_CHECK(r.nfiles == 0, "data overflowed: file was not counted");
	check_sticks(&r, ERR_NO_SPACE, "data overflowed");
}

/* an argument does not fit the buffer */
static void	test_full_on_arg(void)
{
	static char					buf[24];
	static const char *const	argv[] = {"ok",
		"an argument much longer than the buffer"};
	t_render					r;

	r = render_init(buf, sizeof(buf));
	render_action(&r, 2, argv);
	RT_ERR(&r, ERR_NO_SPACE, "argument too long for the buffer");
	HW_CHECK(r.text.len < sizeof(buf), "text.len past cap");
	check_sticks(&r, ERR_NO_SPACE, "argument too long");
}

/* the buffer fills on a later file after earlier ones fit: those stay */
static void	test_full_later_keeps_earlier(void)
{
	static char	buf[40];
	t_render	r;
	const char	*p;

	r = render_init(buf, sizeof(buf));
	rt_file(&r, "/one", "1111", 4);
	RT_ERR(&r, ERR_OK, "first file fits");
	rt_file(&r, "/two/a/rather/long/path/name", "2222222222", 10);
	RT_ERR(&r, ERR_NO_SPACE, "second file overflows");
	HW_CHECK(!r.open, "second file overflows: file is closed");
	HW_CHECK(r.nfiles == 1, "second file overflows: nfiles stays 1");
	p = render_path(&r, 0);
	HW_CHECK(p != NULL && strcmp(p, "/one") == 0, "file 0 path lost");
	HW_CHECK(render_data(&r, 0) != NULL
		&& memcmp(render_data(&r, 0), "1111", 4) == 0, "file 0 data lost");
	check_sticks(&r, ERR_NO_SPACE, "second file overflows");
}

static void	test_init_cap_zero(void)
{
	char		buf[4];
	t_render	r;

	memcpy(buf, "keep", 4);
	r = render_init(buf, 0);
	RT_ERR(&r, ERR_NO_SPACE, "render_init cap 0");
	HW_CHECK(r.text.full && r.text.cap == 0 && r.text.len == 0,
		"render_init cap 0: text state");
	HW_CHECK(!r.open && !r.must_act && r.nfiles == 0 && r.nactions == 0,
		"render_init cap 0: empty render");
	check_sticks(&r, ERR_NO_SPACE, "render_init cap 0");
	HW_CHECK(memcmp(buf, "keep", 4) == 0,
		"render_init cap 0: buf was written");
	r = render_init(NULL, 0);
	RT_ERR(&r, ERR_NO_SPACE, "render_init NULL, 0");
	check_sticks(&r, ERR_NO_SPACE, "render_init NULL, 0");
	HW_CHECK(render_path(&r, 0) == NULL && render_data(&r, 0) == NULL
		&& render_arg(&r, 0, 0) == NULL,
		"render_init NULL, 0: getters return NULL");
}

static void	test_begin_while_open(void)
{
	t_render	r;

	r = render_init(g_buf, sizeof(g_buf));
	render_file_begin(&r, "/first");
	RT_ERR(&r, ERR_OK, "begin");
	render_file_begin(&r, "/second");
	RT_ERR(&r, ERR_BAD_INPUT, "begin while a file is open");
	check_sticks(&r, ERR_BAD_INPUT, "begin while open");
	HW_CHECK(render_path(&r, 1) == NULL, "begin while open: a 2nd file");
}

static void	test_action_while_open(void)
{
	static const char *const	argv[] = {"tmux", "refresh"};
	t_render					r;
	t_rt_snap					s;

	r = render_init(g_buf, sizeof(g_buf));
	render_file_begin(&r, "/first");
	RT_ERR(&r, ERR_OK, "begin");
	s = rt_snap(&r);
	render_action(&r, 2, argv);
	RT_ERR(&r, ERR_BAD_INPUT, "action while a file is open");
	RT_SAME(&r, s, "action while open");
	HW_CHECK(r.nactions == 0, "action while open: nactions should stay 0");
	HW_CHECK(render_arg(&r, 0, 0) == NULL, "action while open: arg 0");
	check_sticks(&r, ERR_BAD_INPUT, "action while open");
	HW_CHECK(!r.open, "action while open: end in check_sticks closed it");
	HW_CHECK(r.nfiles == 0, "action while open: file was not counted");
}

static void	test_end_none_open(void)
{
	t_render	r;

	r = render_init(g_buf, sizeof(g_buf));
	render_file_end(&r);
	RT_ERR(&r, ERR_BAD_INPUT, "end with no file open");
	check_sticks(&r, ERR_BAD_INPUT, "end with none open");
	HW_CHECK(r.nfiles == 0 && r.nactions == 0,
		"end with none open: something was added");
	r = render_init(g_buf, sizeof(g_buf));
	rt_file(&r, "/x", "y", 1);
	render_file_end(&r);
	RT_ERR(&r, ERR_BAD_INPUT, "second end after one file");
	check_sticks(&r, ERR_BAD_INPUT, "second end");
	HW_CHECK(r.nfiles == 1, "second end: nfiles should stay 1");
}

/* the first error stays: a later, different error does not replace it */
static void	test_first_error_stays(void)
{
	static const char *const	argv[] = {"run"};
	t_render					r;
	uint32_t					i;

	r = render_init(g_buf, sizeof(g_buf));
	render_file_end(&r);
	for (i = 0; i <= RENDER_ACTIONS_MAX; i++)
		render_action(&r, 1, argv);
	RT_ERR(&r, ERR_BAD_INPUT, "BAD_INPUT, then 17 actions");
	r = render_init(g_buf, sizeof(g_buf));
	for (i = 0; i <= RENDER_ACTIONS_MAX; i++)
		render_action(&r, 1, argv);
	render_file_end(&r);
	RT_ERR(&r, ERR_NO_SPACE, "NO_SPACE, then end with none open");
}

int	main(void)
{
	test_33rd_file();
	test_17th_action();
	test_17_args();
	test_full_on_path();
	test_full_on_data();
	test_full_on_arg();
	test_full_later_keeps_earlier();
	test_init_cap_zero();
	test_begin_while_open();
	test_action_while_open();
	test_end_none_open();
	test_first_error_stays();
	return (hw_done());
}
