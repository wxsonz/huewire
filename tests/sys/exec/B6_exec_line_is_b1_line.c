/* B6: exec_line appends exactly B1's line (no newline); ERR_NO_SPACE when
** out fills, ERR_BAD_INPUT for an empty argv. sys/exec/CONTRACT.md */
#include "exec_test.h"
#include "../../../core/text/text.h"

#define LINE_CAP 4096
#define PREFIX "before|"

/* exec_line(argv) into a text already holding PREFIX: ERR_OK and
** PREFIX then want, not full */
static void	line_is(const char *what, const char *const *argv,
	const char *want)
{
	char	buf[LINE_CAP];
	char	msg[9000];
	t_text	t;
	t_err	err;

	t = text_init(buf, sizeof(buf));
	text_put(&t, PREFIX);
	err = exec_line(argv, &t);
	snprintf(msg, sizeof(msg), "%s: got %s, want ERR_OK", what,
		et_err(err));
	HW_CHECK(err == ERR_OK, msg);
	snprintf(msg, sizeof(msg), "%s: text is [%s], want [%s%s]", what,
		buf, PREFIX, want);
	HW_CHECK(strncmp(buf, PREFIX, strlen(PREFIX)) == 0
		&& strcmp(buf + strlen(PREFIX), want) == 0, msg);
	snprintf(msg, sizeof(msg), "%s: len %zu, want %zu", what, t.len,
		strlen(PREFIX) + strlen(want));
	HW_CHECK(t.len == strlen(PREFIX) + strlen(want), msg);
	HW_CHECK(!t.full, "a line that fits left the text full");
}

/* the line exec_run records for argv, without its newline, into got */
static void	recorded(const char *const *argv, char *got, size_t cap)
{
	char	rec[ET_PATH_LEN];
	long	n;
	int		status;

	unlink(et_path(rec, "record"));
	setenv("HUEWIRE_RECORD", rec, 1);
	exec_run(argv, &status);
	unsetenv("HUEWIRE_RECORD");
	n = et_read("record", got, cap);
	if (n > 0 && got[n - 1] == '\n')
		got[n - 1] = '\0';
}

/* exec_line(argv) equals what exec_run records for the same argv */
static void	same_as_record(const char *what, const char *const *argv)
{
	char	rec[LINE_CAP];
	char	buf[LINE_CAP];
	char	msg[9000];
	t_text	t;

	recorded(argv, rec, sizeof(rec));
	t = text_init(buf, sizeof(buf));
	exec_line(argv, &t);
	snprintf(msg, sizeof(msg), "%s: exec_line [%s], record [%s]", what,
		buf, rec);
	HW_CHECK(strcmp(buf, rec) == 0, msg);
}

/* every cap below the line's size is ERR_NO_SPACE and full; the exact
** size (line + NUL) is ERR_OK */
static void	caps(const char *what, const char *const *argv,
	const char *want)
{
	char	buf[LINE_CAP];
	char	msg[512];
	size_t	cap;
	size_t	need;
	t_text	t;
	t_err	err;

	need = strlen(want) + 1;
	for (cap = 1; cap <= need; cap++)
	{
		t = text_init(buf, cap);
		err = exec_line(argv, &t);
		if (cap < need)
		{
			snprintf(msg, sizeof(msg), "%s, cap %zu of %zu: got %s, "
				"want ERR_NO_SPACE", what, cap, need, et_err(err));
			HW_CHECK(err == ERR_NO_SPACE && t.full, msg);
		}
		else
		{
			snprintf(msg, sizeof(msg), "%s, exact cap %zu: got %s, "
				"want ERR_OK", what, cap, et_err(err));
			HW_CHECK(err == ERR_OK && !t.full
				&& strcmp(buf, want) == 0, msg);
		}
	}
}

/* a text already full stays ERR_NO_SPACE */
static void	already_full(void)
{
	char	buf[4];
	t_text	t;
	t_err	err;

	t = text_init(buf, sizeof(buf));
	text_put(&t, "toolong");
	err = exec_line((const char *[]){"true", NULL}, &t);
	HW_CHECK(err == ERR_NO_SPACE, "a full text: want ERR_NO_SPACE");
}

static void	bad_input(void)
{
	char		buf[64];
	char		msg[256];
	const char	*empty[] = {NULL};
	t_text		t;
	t_err		err;

	t = text_init(buf, sizeof(buf));
	err = exec_line(empty, &t);
	snprintf(msg, sizeof(msg), "empty argv: got %s, want ERR_BAD_INPUT",
		et_err(err));
	HW_CHECK(err == ERR_BAD_INPUT, msg);
}

int	main(void)
{
	et_begin();
	et_marker_tool("hwtool", "mark");
	line_is("one word", (const char *[]){"true", NULL}, "true");
	line_is("safe chars", (const char *[]){"hwtool",
		"--x=A-Za_z0.9/b:c,d@e%f+g", NULL},
		"hwtool --x=A-Za_z0.9/b:c,d@e%f+g");
	line_is("a space", (const char *[]){"hwtool", "a b", NULL},
		"hwtool 'a b'");
	line_is("a quote", (const char *[]){"hwtool", "it's", NULL},
		"hwtool 'it'\\''s'");
	line_is("empty arg", (const char *[]){"hwtool", "", "x", NULL},
		"hwtool '' x");
	line_is("argv[0] quoted", (const char *[]){"hw tool", "$x", NULL},
		"'hw tool' '$x'");
	line_is("not in PATH", (const char *[]){"hw-no-such-tool", NULL},
		"hw-no-such-tool");
	same_as_record("plain", (const char *[]){"true", NULL});
	same_as_record("mixed", (const char *[]){"hwtool", "x", "y z", "",
		"it's", "caf\xc3\xa9", "a\tb", NULL});
	same_as_record("quotes", (const char *[]){"hwtool", "'", "a''b",
		NULL});
	caps("mixed", (const char *[]){"hwtool", "y z", "it's", "", NULL},
		"hwtool 'y z' 'it'\\''s' ''");
	already_full();
	bad_input();
	HW_CHECK(!et_exists("mark"), "exec_line or a record ran the tool");
	et_no_child("exec_line");
	return (hw_done());
}
