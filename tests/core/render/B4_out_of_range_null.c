/* B4: render_path, render_data, render_arg out of range return NULL.
** core/render/CONTRACT.md */
#include "render_test.h"

/* nothing added yet: every index is out of range */
static void	test_empty(void)
{
	static char	buf[64];
	t_render	r;

	r = render_init(buf, sizeof(buf));
	RT_ERR(&r, ERR_OK, "render_init");
	HW_CHECK(render_path(&r, 0) == NULL, "empty: path 0");
	HW_CHECK(render_data(&r, 0) == NULL, "empty: data 0");
	HW_CHECK(render_arg(&r, 0, 0) == NULL, "empty: arg 0 0");
}

/* one file and one action of two arguments: the next index is out */
static void	test_just_past_the_end(void)
{
	static char					buf[256];
	static const char *const	argv[] = {"tmux", "refresh"};
	t_render					r;

	r = render_init(buf, sizeof(buf));
	rt_file(&r, "/f", "data", 4);
	render_action(&r, 2, argv);
	RT_ERR(&r, ERR_OK, "one file, one action");
	HW_CHECK(render_path(&r, 0) != NULL, "in range: path 0 is NULL");
	HW_CHECK(render_data(&r, 0) != NULL, "in range: data 0 is NULL");
	HW_CHECK(render_arg(&r, 0, 1) != NULL, "in range: arg 0 1 is NULL");
	HW_CHECK(render_path(&r, 1) == NULL, "path 1 of 1 file");
	HW_CHECK(render_data(&r, 1) == NULL, "data 1 of 1 file");
	HW_CHECK(render_arg(&r, 1, 0) == NULL, "arg of action 1 of 1");
	HW_CHECK(render_arg(&r, 0, 2) == NULL, "arg 2 of 2 arguments");
}

/* indexes past the arrays' sizes, and the largest index */
static void	test_far_out(void)
{
	static char					buf[256];
	static const char *const	argv[] = {"x"};
	t_render					r;

	r = render_init(buf, sizeof(buf));
	rt_file(&r, "/f", "d", 1);
	render_action(&r, 1, argv);
	HW_CHECK(render_path(&r, RENDER_FILES_MAX) == NULL, "path 32");
	HW_CHECK(render_data(&r, RENDER_FILES_MAX) == NULL, "data 32");
	HW_CHECK(render_path(&r, UINT32_MAX) == NULL, "path UINT32_MAX");
	HW_CHECK(render_data(&r, UINT32_MAX) == NULL, "data UINT32_MAX");
	HW_CHECK(render_arg(&r, RENDER_ACTIONS_MAX, 0) == NULL, "action 16");
	HW_CHECK(render_arg(&r, 0, ACTION_ARGS_MAX) == NULL, "arg 16");
	HW_CHECK(render_arg(&r, UINT32_MAX, 0) == NULL, "action UINT32_MAX");
	HW_CHECK(render_arg(&r, 0, UINT32_MAX) == NULL, "arg UINT32_MAX");
}

/* an argument index valid for one action is out of range for a shorter
** one */
static void	test_per_action_argc(void)
{
	static char					buf[256];
	static const char *const	long_argv[] = {"a", "b", "c"};
	static const char *const	short_argv[] = {"d"};
	t_render					r;

	r = render_init(buf, sizeof(buf));
	render_action(&r, 3, long_argv);
	render_action(&r, 1, short_argv);
	RT_ERR(&r, ERR_OK, "two actions");
	HW_CHECK(render_arg(&r, 0, 2) != NULL, "in range: arg 0 2 is NULL");
	HW_CHECK(render_arg(&r, 1, 0) != NULL, "in range: arg 1 0 is NULL");
	HW_CHECK(render_arg(&r, 1, 1) == NULL, "arg 1 of a 1-argument action");
	HW_CHECK(render_arg(&r, 1, 2) == NULL, "arg 2 of a 1-argument action");
}

int	main(void)
{
	test_empty();
	test_just_past_the_end();
	test_far_out();
	test_per_action_argc();
	return (hw_done());
}
