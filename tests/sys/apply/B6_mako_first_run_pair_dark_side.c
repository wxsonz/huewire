/* B6 (B1 for mako): first run with a pair: the one file, mako/huewire,
** is mako_render's with pair_side dark (apply's until g-06), not the
** light side's; then the action. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_schemes	light;
	t_tlog		t;
	char		want[PATH_MAX_LEN * 2 + 64];
	char		path[PATH_MAX_LEN];
	char		*rec;
	size_t		len;

	hw_session_begin();
	s = at_pair(1, 2);
	at_log_init(&t);
	HW_CHECK(apply_run(at_mako(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	at_mpath(path, sizeof(path));
	snprintf(want, sizeof(want), "wrote %s\nran " AT_MACTION "\n", path);
	HW_CHECK(at_same(t.log.out.data, want, "out"), "out is not one wrote "
		"line then one ran line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, AT_MACTION "\n", "record"),
		"the record file does not hold exactly makoctl reload");
	free(rec);
	HW_CHECK(at_is_render(mako_render, "mako_render", &s, path),
		"mako/huewire is not mako_render's dark side");
	light = at_single(1);
	light.scheme[0].is_dark = false;
	HW_CHECK(!at_is_render(mako_render, "mako_render", &light, path),
		"mako/huewire is the light side");
	return (hw_done());
}
