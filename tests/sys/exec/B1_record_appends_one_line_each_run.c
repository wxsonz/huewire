/* B1: with HUEWIRE_RECORD set, each run appends one line (the file is
** made if missing, older lines kept). sys/exec/CONTRACT.md */
#include "exec_test.h"

int	main(void)
{
	char	rec[ET_PATH_LEN];
	char	got[4096];
	char	msg[5000];

	et_begin();
	et_marker_tool("hwtool", "mark");
	setenv("HUEWIRE_RECORD", et_path(rec, "record"), 1);
	et_run_is("first, file missing", (const char *[]){"hwtool", "a", NULL},
		ERR_OK, 0);
	et_run_is("second", (const char *[]){"hwtool", "b c", NULL}, ERR_OK, 0);
	et_run_is("third", (const char *[]){"true", NULL}, ERR_OK, 0);
	et_read("record", got, sizeof(got));
	snprintf(msg, sizeof(msg), "record is [%s], want three lines", got);
	HW_CHECK(strcmp(got, "hwtool a\nhwtool 'b c'\ntrue\n") == 0, msg);
	HW_CHECK(!et_exists("mark"), "a recorded tool ran");
	return (hw_done());
}
