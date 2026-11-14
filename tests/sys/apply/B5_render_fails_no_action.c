/* B5: a render that fails (schemes with a count of 0 or 3, which
** tmux_render refuses): that error (ERR_BAD_INPUT) returned, err names
** the target, nothing written or run. */
#include "apply_test.h"

static void	one(uint32_t count)
{
	t_schemes	s;
	t_tlog		t;
	char		dir[PATH_MAX_LEN];

	s = at_pair(1, 2);
	s.count = count;
	at_log_init(&t);
	HW_CHECK(apply_run(at_tmux(), &s, &t.log) == ERR_BAD_INPUT,
		"apply_run is not ERR_BAD_INPUT (tmux_render's error)");
	HW_CHECK(strstr(t.log.err.data, "tmux") != NULL,
		"err does not name the target");
	HW_CHECK(t.log.err.len > 0 && t.log.err.data[t.log.err.len - 1] == '\n'
		&& strchr(t.log.err.data, '\n') == t.log.err.data + t.log.err.len - 1,
		"err is not one line");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL, "out says a file was "
		"written");
	snprintf(dir, sizeof(dir), "%s/tmux", getenv("XDG_CONFIG_HOME"));
	HW_CHECK(!at_exists(dir), "something was written");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
}

int	main(void)
{
	hw_session_begin();
	one(0);
	one(3);
	return (hw_done());
}
