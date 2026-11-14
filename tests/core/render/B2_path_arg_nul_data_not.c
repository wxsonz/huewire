/* B2: a path or argument is stored NUL-terminated; file data is not (its
** len says how long). core/render/CONTRACT.md */
#include "render_test.h"

/* a stored path or argument: a C string in the buffer, its own bytes */
static void	check_cstr(const t_render *r, const char *got, const char *want,
		const char *what)
{
	char	msg[256];
	size_t	n;

	n = strlen(want);
	snprintf(msg, sizeof(msg), "%s: not stored in the buffer", what);
	HW_CHECK(got != NULL && got >= r->text.data
		&& got + n < r->text.data + r->text.cap, msg);
	if (got == NULL)
		return ;
	snprintf(msg, sizeof(msg), "%s: want \"%s\" then NUL", what, want);
	HW_CHECK(memcmp(got, want, n) == 0 && got[n] == '\0', msg);
}

/* render_file_end adds no NUL: the buffer grows by the appended bytes
** only, and len counts them */
static void	test_data_not_terminated(void)
{
	static char	buf[512];
	t_render	r;
	size_t		before;
	size_t		after_begin;

	r = render_init(buf, sizeof(buf));
	before = r.text.len;
	render_file_begin(&r, "/home/u/a.conf");
	after_begin = r.text.len;
	RT_ERR(&r, ERR_OK, "begin");
	HW_CHECK(after_begin >= before + strlen("/home/u/a.conf") + 1,
		"begin: path and its NUL not stored");
	text_put(&r.text, "abc");
	render_file_end(&r);
	RT_ERR(&r, ERR_OK, "end");
	HW_CHECK(r.text.len == after_begin + 3,
		"end: buffer grew by more than the 3 data bytes (a NUL added?)");
	HW_CHECK(r.nfiles == 1 && r.file[0].len == 3, "len should be 3");
	check_cstr(&r, render_path(&r, 0), "/home/u/a.conf", "path 0");
}

/* data that ends in NUL keeps it as data: len counts it */
static void	test_data_trailing_nul(void)
{
	static char	buf[512];
	t_render	r;
	const char	*d;

	r = render_init(buf, sizeof(buf));
	rt_file(&r, "/z", "xy\0", 3);
	rt_file(&r, "/w", "q", 1);
	RT_ERR(&r, ERR_OK, "trailing NUL");
	HW_CHECK(r.nfiles == 2 && r.file[0].len == 3 && r.file[1].len == 1,
		"lens should be 3 and 1");
	d = render_data(&r, 0);
	HW_CHECK(d != NULL && memcmp(d, "xy\0", 3) == 0, "data 0 bytes");
	check_cstr(&r, render_path(&r, 1), "/w", "path 1");
}

/* every argument is its own C string, the empty one too */
static void	test_args_terminated(void)
{
	static char					buf[512];
	static const char *const	argv[] = {"a", "", "bcd", "e f"};
	t_render					r;
	uint32_t					k;
	char						what[32];

	r = render_init(buf, sizeof(buf));
	rt_file(&r, "/before", "DATA", 4);
	render_action(&r, 4, argv);
	RT_ERR(&r, ERR_OK, "args");
	for (k = 0; k < 4; k++)
	{
		snprintf(what, sizeof(what), "arg %u", k);
		check_cstr(&r, render_arg(&r, 0, k), argv[k], what);
	}
}

int	main(void)
{
	test_data_not_terminated();
	test_data_trailing_nul();
	test_args_terminated();
	return (hw_done());
}
