/* B7: exec_read runs argv, with its stdout on a pipe appended to out;
** past out's room the rest is read and dropped, out->full set. Stderr
** is not captured. Missing tool gives ERR_NOT_FOUND. Recorded: nothing
** appended. sys/exec/CONTRACT.md */
#include "exec_test.h"
#include "../../../core/text/text.h"
#include <string.h>

/* printf 'a\nb' gives exactly those bytes */
static void	test_printf_bytes(void)
{
	char	buf[128];
	t_text	out;

	out = text_init(buf, sizeof(buf));
	et_read_is("printf a\\nb", (const char *[]){"printf", "a\nb", NULL},
		&out, ERR_OK, 0);
	HW_CHECK(out.len == 3, "wrong len for 'a\\nb'");
	HW_CHECK(strcmp(out.data, "a\nb") == 0, "wrong data for 'a\\nb'");
	HW_CHECK(!out.full, "out marked full for small output");
	/* appends to whatever out already holds */
	out = text_init(buf, sizeof(buf));
	text_put(&out, "pre:");
	et_read_is("appends to out", (const char *[]){"printf", "a\nb", NULL},
		&out, ERR_OK, 0);
	HW_CHECK(strcmp(out.data, "pre:a\nb") == 0, "did not append to out");
	et_no_child("printf");
}

/* 1 MiB of output into a 4 KiB buffer is full and the process still ends */
static void	test_big_output_dropped(void)
{
	char	buf[4096];
	t_text	out;
	double	t0;
	double	took;
	char	msg[256];

	et_tool("hwbig", "head -c 1048576 /dev/zero | tr '\\0' 'x'");
	out = text_init(buf, sizeof(buf));
	t0 = et_now();
	et_read_is("1 MiB into 4 KiB", (const char *[]){"hwbig", NULL},
		&out, ERR_OK, 0);
	took = et_now() - t0;
	snprintf(msg, sizeof(msg), "took %.1f s, want under 5 s", took);
	HW_CHECK(took < 5.0, msg);
	HW_CHECK(out.len == 4095, "out.len != 4095");
	HW_CHECK(out.full, "out.full not set");
	HW_CHECK(out.data[4095] == '\0', "not NUL terminated");
	HW_CHECK(out.data[0] == 'x' && out.data[4094] == 'x', "bad content");
	et_no_child("1 MiB output");
}

/* stderr isn't captured */
static void	test_stderr_not_captured(void)
{
	char	buf[128];
	t_text	out;

	et_tool("hwstderr", "echo err-text >&2\necho out-text");
	out = text_init(buf, sizeof(buf));
	et_read_is("stderr separated", (const char *[]){"hwstderr", NULL},
		&out, ERR_OK, 0);
	HW_CHECK(strcmp(out.data, "out-text\n") == 0,
		"captured stderr or wrong stdout");
	et_tool("hwonlyerr", "echo only-err >&2");
	out = text_init(buf, sizeof(buf));
	et_read_is("stderr only", (const char *[]){"hwonlyerr", NULL},
		&out, ERR_OK, 0);
	HW_CHECK(out.len == 0, "captured stderr text");
	HW_CHECK(out.data[0] == '\0', "out not empty");
	HW_CHECK(!out.full, "out marked full");
	et_no_child("stderr");
}

/* recorded (nothing appended) */
static void	test_recorded(void)
{
	char	buf[128];
	char	rec[ET_PATH_LEN];
	char	got[256];
	t_text	out;

	et_marker_tool("hwtool", "mark");
	setenv("HUEWIRE_RECORD", et_path(rec, "record"), 1);
	out = text_init(buf, sizeof(buf));
	text_put(&out, "keep");
	et_read_is("recorded read",
		(const char *[]){"hwtool", "x", "y z", NULL},
		&out, ERR_OK, 0);
	HW_CHECK(strcmp(out.data, "keep") == 0,
		"recorded read modified out");
	HW_CHECK(out.len == 4, "recorded read changed out.len");
	HW_CHECK(!out.full, "recorded read marked out full");
	HW_CHECK(!et_exists("mark"), "recorded tool ran");
	et_read("record", got, sizeof(got));
	HW_CHECK(strcmp(got, "hwtool x 'y z'\n") == 0,
		"record file wrong");
	unsetenv("HUEWIRE_RECORD");
	et_no_child("recorded");
}

/* a missing tool is ERR_NOT_FOUND */
static void	test_missing_tool(void)
{
	char	buf[128];
	t_text	out;

	out = text_init(buf, sizeof(buf));
	text_put(&out, "keep");
	et_read_is("missing tool",
		(const char *[]){"hw-no-such-tool-ever", NULL},
		&out, ERR_NOT_FOUND, -1);
	HW_CHECK(strcmp(out.data, "keep") == 0, "out modified on error");
	HW_CHECK(out.len == 4, "out.len changed on error");
	HW_CHECK(!out.full, "out marked full on error");
	et_no_child("missing tool");
}

int	main(void)
{
	et_begin();
	test_printf_bytes();
	test_big_output_dropped();
	test_stderr_not_captured();
	test_recorded();
	test_missing_tool();
	return (hw_done());
}
