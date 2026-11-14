/* B6 (B4 for ghostty): the gdbus action exits 3 (a fake gdbus first in
** PATH, HUEWIRE_RECORD unset): err "huewire: ghostty: <args> failed
** (exit 3)", reload_failed, ERR_OK. Ghostty has one action, so "the next
** ones still run" can't be seen here. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		bin[600];
	char		script[700];
	char		ran[700];
	char		want[1200];
	char		action[1024];
	char		*log;
	size_t		len;
	FILE		*f;

	hw_session_begin();
	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	snprintf(script, sizeof(script), "%s/gdbus", bin);
	snprintf(ran, sizeof(ran), "%s/gdbus-ran", g_hw_session);
	mkdir(bin, 0755);
	f = fopen(script, "w");
	if (f == NULL)
		hw_skip("test setup: could not write the fake gdbus");
	fprintf(f, "#!/bin/sh\nprintf '%%s\\n' \"$*\" >> '%s'\nexit 3\n", ran);
	fclose(f);
	chmod(script, 0755);
	setenv("PATH", bin, 1);
	unsetenv("HUEWIRE_RECORD");
	s = at_single(7);
	at_log_init(&t);
	HW_CHECK(apply_run(at_ghostty(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK when the action fails");
	HW_CHECK(t.log.reload_failed, "reload_failed is not set");
	at_gaction(action, sizeof(action));
	snprintf(want, sizeof(want), "huewire: ghostty: %s failed (exit 3)\n",
		action);
	HW_CHECK(at_same(t.log.err.data, want, "err"),
		"err does not name the failed action and its exit code");
	log = at_read(ran, &len);
	HW_CHECK(log != NULL, "the fake gdbus did not run");
	if (log != NULL)
	{
		at_gargs_plain(want, sizeof(want) - 1);
		strcat(want, "\n");
		HW_CHECK(at_same(log, want, "fake gdbus args"),
			"the fake gdbus did not run once with the action's args");
	}
	free(log);
	return (hw_done());
}
