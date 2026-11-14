/* B3: argv[0] not found in PATH: ERR_NOT_FOUND. sys/exec/CONTRACT.md */
#include "exec_test.h"

int	main(void)
{
	char	bin[ET_PATH_LEN];

	et_begin();
	et_tool("hwthere", "exit 0");
	et_run_is("found (control)", (const char *[]){"hwthere", NULL}, ERR_OK,
		0);
	et_run_is("missing", (const char *[]){"hw-no-such-tool", NULL},
		ERR_NOT_FOUND, -1);
	et_run_is("missing, with arguments",
		(const char *[]){"hw-no-such-tool", "a", "b c", NULL},
		ERR_NOT_FOUND, -1);
	setenv("HUEWIRE_RECORD", "", 1);
	et_run_is("missing, record empty",
		(const char *[]){"hw-no-such-tool", NULL}, ERR_NOT_FOUND, -1);
	/* only PATH counts: a tool in the session's bin is gone from a PATH
	** that leaves bin out */
	setenv("PATH", "/usr/bin:/bin", 1);
	et_run_is("not in this PATH", (const char *[]){"hwthere", NULL},
		ERR_NOT_FOUND, -1);
	setenv("PATH", et_path(bin, "bin"), 1);
	et_run_is("true not in a PATH of bin only", (const char *[]){"true",
		NULL}, ERR_NOT_FOUND, -1);
	/* hw_session_end needs rm from PATH */
	setenv("PATH", "/usr/bin:/bin", 1);
	et_no_child("not found");
	return (hw_done());
}
