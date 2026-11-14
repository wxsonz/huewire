/* B6 (B1 for ghostty): first run (one scheme): ghostty/huewire.conf
** written, then the gdbus action ran and is recorded. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	char		want[PATH_MAX_LEN * 3 + 64];
	char		path[PATH_MAX_LEN];
	char		action[1024];
	char		*rec;
	char		*got;
	size_t		len;

	hw_session_begin();
	s = at_single(5);
	at_log_init(&t);
	HW_CHECK(apply_run(at_ghostty(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	at_gpath(path, sizeof(path), "huewire.conf");
	at_gaction(action, sizeof(action));
	HW_CHECK(at_exists(path), "ghostty/huewire.conf not written");
	snprintf(want, sizeof(want), "wrote %s\nran %s\n", path, action);
	HW_CHECK(at_same(t.log.out.data, want, "out"), "out is not one wrote "
		"line then one ran line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	snprintf(want, sizeof(want), "%s\n", action);
	HW_CHECK(rec != NULL && at_same(rec, want, "record"),
		"the record file does not hold exactly the gdbus action");
	free(rec);
	rbuf = at_grender(&s, &r);
	if (rbuf != NULL)
	{
		HW_CHECK(r.nfiles == 1, "ghostty_render of one scheme is not 1 file");
		got = at_read(path, &len);
		HW_CHECK(got != NULL && r.nfiles >= 1 && len == r.file[0].len
			&& memcmp(got, render_data(&r, 0), len) == 0,
			"huewire.conf is not ghostty_render's bytes");
		free(got);
		free(rbuf);
	}
	return (hw_done());
}
