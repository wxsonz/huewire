/* B2: HUEWIRE_RECORD unset or empty: the process runs (argv[0] from
** PATH, arguments as given), exec_run waits, *status is its exit code.
** sys/exec/CONTRACT.md */
#include "exec_test.h"

static void	runs(const char *how)
{
	char	what[256];
	char	sh[ET_PATH_LEN + 64];
	char	p[ET_PATH_LEN];
	char	got[4096];
	char	msg[5000];

	snprintf(what, sizeof(what), "%s: true", how);
	et_run_is(what, (const char *[]){"true", NULL}, ERR_OK, 0);
	snprintf(what, sizeof(what), "%s: false", how);
	et_run_is(what, (const char *[]){"false", NULL}, ERR_OK, 1);
	snprintf(what, sizeof(what), "%s: exit 42", how);
	et_run_is(what, (const char *[]){"sh", "-c", "exit 42", NULL}, ERR_OK,
		42);
	snprintf(what, sizeof(what), "%s: exit 255", how);
	et_run_is(what, (const char *[]){"sh", "-c", "exit 255", NULL}, ERR_OK,
		255);
	snprintf(what, sizeof(what), "%s: a tool found in PATH exits 7", how);
	et_run_is(what, (const char *[]){"hwseven", NULL}, ERR_OK, 7);
	/* arguments reach the tool unchanged, none split or joined */
	remove(et_path(p, "mark"));
	snprintf(what, sizeof(what), "%s: arguments", how);
	et_run_is(what, (const char *[]){"hwtool", "a b", "", "it's", "$HOME",
		"*", "--x=y", NULL}, ERR_OK, 0);
	et_read("mark", got, sizeof(got));
	snprintf(msg, sizeof(msg), "%s: tool ran [%s], want once", how, got);
	HW_CHECK(strcmp(got, "ran\n") == 0, msg);
	et_read("mark.args", got, sizeof(got));
	snprintf(msg, sizeof(msg), "%s: tool got [%s]", how, got);
	HW_CHECK(strcmp(got, "a b\n\nit's\n$HOME\n*\n--x=y\n") == 0, msg);
	/* it waits: what the process does last is done on return */
	remove(et_path(p, "late"));
	snprintf(sh, sizeof(sh), "sleep 1; echo done > '%s'", p);
	snprintf(what, sizeof(what), "%s: waits", how);
	et_run_is(what, (const char *[]){"sh", "-c", sh, NULL}, ERR_OK, 0);
	snprintf(msg, sizeof(msg), "%s: returned before the process ended", how);
	HW_CHECK(et_read("late", got, sizeof(got)) == 5, msg);
	et_no_child(how);
}

int	main(void)
{
	et_begin();
	et_tool("hwseven", "exit 7");
	et_marker_tool("hwtool", "mark");
	unsetenv("HUEWIRE_RECORD");
	runs("record unset");
	setenv("HUEWIRE_RECORD", "", 1);
	runs("record empty");
	return (hw_done());
}
