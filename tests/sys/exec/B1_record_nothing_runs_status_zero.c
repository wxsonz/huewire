/* B1: with HUEWIRE_RECORD set, nothing runs and *status is 0, whatever
** the tool would have done; a tool not in PATH is ERR_OK too (recording
** looks nothing up). sys/exec/CONTRACT.md */
#include "exec_test.h"

int	main(void)
{
	char	rec[ET_PATH_LEN];
	char	body[ET_PATH_LEN + 64];
	char	m[ET_PATH_LEN];

	et_begin();
	et_marker_tool("hwtool", "mark");
	snprintf(body, sizeof(body), "echo ran >> '%s'\nexit 3",
		et_path(m, "mark"));
	et_tool("hwfail", body);
	snprintf(body, sizeof(body), "echo ran >> '%s'\nkill -TERM $$",
		et_path(m, "mark"));
	et_tool("hwkilled", body);
	setenv("HUEWIRE_RECORD", et_path(rec, "record"), 1);
	et_run_is("a tool", (const char *[]){"hwtool", "x", NULL}, ERR_OK, 0);
	et_run_is("false", (const char *[]){"false", NULL}, ERR_OK, 0);
	et_run_is("a tool exiting 3", (const char *[]){"hwfail", NULL},
		ERR_OK, 0);
	et_run_is("a tool killing itself", (const char *[]){"hwkilled", NULL},
		ERR_OK, 0);
	et_run_is("sleep 30 (no wait)", (const char *[]){"sleep", "30", NULL},
		ERR_OK, 0);
	et_run_is("a tool not in PATH",
		(const char *[]){"hw-no-such-tool", "x", NULL}, ERR_OK, 0);
	HW_CHECK(!et_exists("mark"), "a recorded tool ran");
	HW_CHECK(!et_exists("mark.args"), "a recorded tool ran");
	et_no_child("recorded runs");
	return (hw_done());
}
