/* B1: files and actions come back in the order added, each path, data and
** argument byte for byte; data may hold NUL bytes. core/render/CONTRACT.md */
#include "render_test.h"

static void	check_file(const t_render *r, uint32_t i, const char *path,
		const char *data, size_t n)
{
	const char	*p;
	const char	*d;
	char		msg[256];

	p = render_path(r, i);
	d = render_data(r, i);
	snprintf(msg, sizeof(msg), "file %u: path is \"%s\", want \"%s\"", i,
		p ? p : "(NULL)", path);
	HW_CHECK(p != NULL && strcmp(p, path) == 0, msg);
	snprintf(msg, sizeof(msg), "file %u: len is %zu, want %zu", i,
		i < RENDER_FILES_MAX ? r->file[i].len : 0, n);
	HW_CHECK(i < RENDER_FILES_MAX && r->file[i].len == n, msg);
	snprintf(msg, sizeof(msg), "file %u: data differs from the %zu bytes "
		"appended", i, n);
	HW_CHECK(d != NULL && memcmp(d, data, n) == 0, msg);
}

static void	check_action(const t_render *r, uint32_t a, uint32_t argc,
		const char *const *argv)
{
	const char	*s;
	char		msg[256];
	uint32_t	k;

	snprintf(msg, sizeof(msg), "action %u: argc is %u, want %u", a,
		a < RENDER_ACTIONS_MAX ? r->action[a].argc : 0, argc);
	HW_CHECK(a < RENDER_ACTIONS_MAX && r->action[a].argc == argc, msg);
	for (k = 0; k < argc; k++)
	{
		s = render_arg(r, a, k);
		snprintf(msg, sizeof(msg), "action %u arg %u: \"%s\", want \"%s\"",
			a, k, s ? s : "(NULL)", argv[k]);
		HW_CHECK(s != NULL && strcmp(s, argv[k]) == 0, msg);
	}
}

/* three files (text, NUL bytes, empty), then two actions */
static void	test_files_then_actions(void)
{
	static char					buf[4096];
	static const char			nul_data[] = "a\0b\0\0c\xff\x01";
	static const char *const	a0[] = {"tmux", "source-file",
		"/home/u/.config/tmux/huewire.conf"};
	static const char *const	a1[] = {"pkill", "", "-USR1", "x y z"};
	t_render					r;

	r = render_init(buf, sizeof(buf));
	RT_ERR(&r, ERR_OK, "render_init");
	HW_CHECK(r.nfiles == 0 && r.nactions == 0, "render_init: not empty");
	render_file_begin(&r, "/home/u/.config/tmux/huewire.conf");
	text_put(&r.text, "set -g status-style bg=#1e1e2e\n");
	text_putf(&r.text, "# %s=%d\n", "n", 2);
	render_file_end(&r);
	rt_file(&r, "/home/u/.local/share/x.bin", nul_data,
		sizeof(nul_data) - 1);
	rt_file(&r, "/home/u/empty", "", 0);
	render_action(&r, 3, a0);
	render_action(&r, 4, a1);
	RT_ERR(&r, ERR_OK, "after 3 files, 2 actions");
	HW_CHECK(r.nfiles == 3, "nfiles should be 3");
	HW_CHECK(r.nactions == 2, "nactions should be 2");
	check_file(&r, 0, "/home/u/.config/tmux/huewire.conf",
		"set -g status-style bg=#1e1e2e\n# n=2\n", 37);
	check_file(&r, 1, "/home/u/.local/share/x.bin", nul_data,
		sizeof(nul_data) - 1);
	check_file(&r, 2, "/home/u/empty", "", 0);
	check_action(&r, 0, 3, a0);
	check_action(&r, 1, 4, a1);
}

/* actions and files added in turn keep their own order */
static void	test_interleaved(void)
{
	static char					buf[1024];
	static const char *const	a0[] = {"first"};
	static const char *const	a1[] = {"second", "arg"};
	t_render					r;

	r = render_init(buf, sizeof(buf));
	render_action(&r, 1, a0);
	rt_file(&r, "/f0", "zero", 4);
	render_action(&r, 2, a1);
	rt_file(&r, "/f1", "one", 3);
	RT_ERR(&r, ERR_OK, "interleaved");
	HW_CHECK(r.nfiles == 2 && r.nactions == 2, "interleaved: counts");
	check_file(&r, 0, "/f0", "zero", 4);
	check_file(&r, 1, "/f1", "one", 3);
	check_action(&r, 0, 1, a0);
	check_action(&r, 1, 2, a1);
}

/* render_action copies the arguments: changing the caller's strings
** afterwards changes nothing */
static void	test_args_copied(void)
{
	static char	buf[512];
	char		s0[] = "reload";
	char		s1[] = "--now";
	const char	*argv[2];
	t_render	r;

	argv[0] = s0;
	argv[1] = s1;
	r = render_init(buf, sizeof(buf));
	render_action(&r, 2, argv);
	memset(s0, 'X', sizeof(s0) - 1);
	memset(s1, 'Y', sizeof(s1) - 1);
	argv[0] = "gone";
	argv[1] = "gone";
	RT_ERR(&r, ERR_OK, "copied args");
	check_action(&r, 0, 2, (const char *const[]){"reload", "--now"});
}

/* the buffer is the caller's: what comes back points into it */
static void	test_in_callers_buffer(void)
{
	static char					buf[256];
	static const char *const	a0[] = {"echo"};
	t_render					r;
	const char					*p;
	const char					*d;
	const char					*s;

	r = render_init(buf, sizeof(buf));
	rt_file(&r, "/p", "dd", 2);
	render_action(&r, 1, a0);
	p = render_path(&r, 0);
	d = render_data(&r, 0);
	s = render_arg(&r, 0, 0);
	HW_CHECK(p != NULL && p >= buf && p < buf + sizeof(buf), "path not in the buffer");
	HW_CHECK(d != NULL && d >= buf && d < buf + sizeof(buf), "data not in the buffer");
	HW_CHECK(s != NULL && s >= buf && s < buf + sizeof(buf), "arg not in the buffer");
}

int	main(void)
{
	test_files_then_actions();
	test_interleaved();
	test_args_copied();
	test_in_callers_buffer();
	return (hw_done());
}
