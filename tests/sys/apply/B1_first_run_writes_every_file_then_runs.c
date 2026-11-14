/* B1: first run (a pair): every rendered file written in render order,
** "wrote <path>" each, then "ran <args>"; the record holds the action. */
#include "apply_test.h"

static const char	*g_names[3] = {
	"huewire-light.conf", "huewire-dark.conf", "huewire.conf"};

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	char		want[PATH_MAX_LEN * 5 + 64];
	char		path[PATH_MAX_LEN];
	char		action[PATH_MAX_LEN * 2];
	char		*rec;
	char		*got;
	size_t		len;
	t_err		e;
	uint32_t	i;
	int			k;

	hw_session_begin();
	s = at_pair(1, 2);
	at_log_init(&t);
	e = apply_run(at_tmux(), &s, &t.log);
	HW_CHECK(e == ERR_OK, "apply_run is not ERR_OK");
	at_action(action, sizeof(action));
	want[0] = '\0';
	for (k = 0; k < 3; k++)
	{
		at_path(path, sizeof(path), g_names[k]);
		HW_CHECK(at_exists(path), path);
		snprintf(want + strlen(want), sizeof(want) - strlen(want),
			"wrote %s\n", path);
	}
	snprintf(want + strlen(want), sizeof(want) - strlen(want),
		"ran %s\n", action);
	HW_CHECK(at_same(t.log.out.data, want, "out"), "out is not the wrote "
		"lines in render order, then the ran line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	snprintf(want, sizeof(want), "%s\n", action);
	HW_CHECK(rec != NULL && at_same(rec, want, "record"),
		"the record file does not hold exactly the action");
	free(rec);
	/* the bytes written are tmux_render's, byte for byte */
	rbuf = at_render(&s, &r);
	if (rbuf != NULL)
	{
		HW_CHECK(r.nfiles == 3, "tmux_render of a pair is not 3 files");
		for (i = 0; i < r.nfiles; i++)
		{
			got = at_read(render_path(&r, i), &len);
			HW_CHECK(got != NULL && len == r.file[i].len
				&& memcmp(got, render_data(&r, i), len) == 0,
				"a written file is not tmux_render's bytes");
			free(got);
		}
		free(rbuf);
	}
	return (hw_done());
}
