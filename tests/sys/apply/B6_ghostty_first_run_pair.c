/* B6 (B1 for ghostty): first run (a pair): huewire-light, huewire-dark,
** huewire.conf under XDG_CONFIG_HOME/ghostty written in render order,
** "wrote <path>" each, then "ran <gdbus args>"; the record holds it. */
#include "apply_test.h"

static const char	*g_names[3] = {
	"huewire-light", "huewire-dark", "huewire.conf"};

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	char		want[PATH_MAX_LEN * 5 + 64];
	char		path[PATH_MAX_LEN];
	char		action[1024];
	char		*rec;
	char		*got;
	size_t		len;
	uint32_t	i;
	int			k;

	hw_session_begin();
	s = at_pair(1, 2);
	at_log_init(&t);
	HW_CHECK(apply_run(at_ghostty(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	at_gaction(action, sizeof(action));
	want[0] = '\0';
	for (k = 0; k < 3; k++)
	{
		at_gpath(path, sizeof(path), g_names[k]);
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
		"the record file does not hold exactly the gdbus action");
	free(rec);
	snprintf(path, sizeof(path), "%s/tmux", getenv("XDG_CONFIG_HOME"));
	HW_CHECK(!at_exists(path), "the ghostty target wrote tmux's files");
	/* the bytes written are ghostty_render's, byte for byte */
	rbuf = at_grender(&s, &r);
	if (rbuf != NULL)
	{
		HW_CHECK(r.nfiles == 3, "ghostty_render of a pair is not 3 files");
		for (i = 0; i < r.nfiles; i++)
		{
			got = at_read(render_path(&r, i), &len);
			HW_CHECK(got != NULL && len == r.file[i].len
				&& memcmp(got, render_data(&r, i), len) == 0,
				"a written file is not ghostty_render's bytes");
			free(got);
		}
		free(rbuf);
	}
	return (hw_done());
}
