/* B6 (B1 for mako): first run (one scheme): mako/huewire written with
** mako_render's bytes, "wrote <path>" then "ran makoctl reload"; the
** record holds exactly that action. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		want[PATH_MAX_LEN * 2 + 64];
	char		path[PATH_MAX_LEN];
	char		dir[PATH_MAX_LEN];
	char		*rec;
	size_t		len;

	hw_session_begin();
	s = at_single(5);
	at_log_init(&t);
	HW_CHECK(apply_run(at_mako(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	at_mpath(path, sizeof(path));
	HW_CHECK(at_exists(path), "mako/huewire not written");
	snprintf(want, sizeof(want), "wrote %s\nran " AT_MACTION "\n", path);
	HW_CHECK(at_same(t.log.out.data, want, "out"), "out is not one wrote "
		"line then one ran line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, AT_MACTION "\n", "record"),
		"the record file does not hold exactly makoctl reload");
	free(rec);
	HW_CHECK(at_is_render(mako_render, "mako_render", &s, path),
		"mako/huewire is not mako_render's bytes");
	snprintf(dir, sizeof(dir), "%s/tmux", getenv("XDG_CONFIG_HOME"));
	HW_CHECK(!at_exists(dir), "the mako target wrote tmux's files");
	snprintf(dir, sizeof(dir), "%s/ghostty", getenv("XDG_CONFIG_HOME"));
	HW_CHECK(!at_exists(dir), "the mako target wrote ghostty's files");
	return (hw_done());
}
