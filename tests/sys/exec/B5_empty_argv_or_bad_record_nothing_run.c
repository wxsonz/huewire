/* B5: an empty argv, or a record file that can't be appended to:
** ERR_BAD_INPUT or ERR_IO, nothing run. sys/exec/CONTRACT.md */
#include "exec_test.h"

static void	refused(const char *what, const char *const *argv)
{
	char	msg[512];
	int		status;
	t_err	err;

	status = -1;
	err = exec_run(argv, &status);
	snprintf(msg, sizeof(msg), "%s: got %s, want ERR_BAD_INPUT or ERR_IO",
		what, et_err(err));
	HW_CHECK(err == ERR_BAD_INPUT || err == ERR_IO, msg);
	snprintf(msg, sizeof(msg), "%s: the tool ran", what);
	HW_CHECK(!et_exists("mark"), msg);
}

static void	bad_record(const char *what, const char *rel)
{
	char	rec[ET_PATH_LEN];

	setenv("HUEWIRE_RECORD", et_path(rec, rel), 1);
	refused(what, (const char *[]){"hwtool", "x", NULL});
}

int	main(void)
{
	char	p[ET_PATH_LEN];
	char	got[256];
	char	msg[512];

	et_begin();
	et_marker_tool("hwtool", "mark");
	/* an empty argv */
	unsetenv("HUEWIRE_RECORD");
	refused("empty argv, record unset", (const char *[]){NULL});
	setenv("HUEWIRE_RECORD", "", 1);
	refused("empty argv, record empty", (const char *[]){NULL});
	et_write("record", "old\n", 0644);
	setenv("HUEWIRE_RECORD", et_path(p, "record"), 1);
	refused("empty argv, record set", (const char *[]){NULL});
	et_read("record", got, sizeof(got));
	snprintf(msg, sizeof(msg), "empty argv: record is [%s], want [old\\n]",
		got);
	HW_CHECK(strcmp(got, "old\n") == 0, msg);
	/* a record that can't be appended to */
	mkdir(et_path(p, "adir"), 0755);
	bad_record("record is a directory", "adir");
	bad_record("record's folder is missing", "no/such/record");
	et_write("afile", "x\n", 0644);
	bad_record("record's folder is a file", "afile/record");
	if (geteuid() != 0)
	{
		et_write("ro", "old\n", 0444);
		bad_record("record is read-only", "ro");
		et_read("ro", got, sizeof(got));
		HW_CHECK(strcmp(got, "old\n") == 0, "read-only record changed");
	}
	et_no_child("refused");
	return (hw_done());
}
