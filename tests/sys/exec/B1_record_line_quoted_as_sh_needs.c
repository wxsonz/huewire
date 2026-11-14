/* B1: with HUEWIRE_RECORD set, one line is appended: the arguments joined
** by one space, each quoted for POSIX sh ('...', ' as '\'') only when it
** holds anything but A-Za-z0-9 and _-./=:,@%+, or is empty ('').
** sys/exec/CONTRACT.md */
#include "exec_test.h"

#define OLD "an older line\n"

/* the record holds OLD; one exec_run must leave OLD then want and \n */
static void	line_is(const char *what, const char *const *argv,
	const char *want)
{
	char	rec[ET_PATH_LEN];
	char	got[4096];
	char	full[4096];
	char	msg[9000];

	et_write("record", OLD, 0644);
	setenv("HUEWIRE_RECORD", et_path(rec, "record"), 1);
	et_run_is(what, argv, ERR_OK, 0);
	et_read("record", got, sizeof(got));
	snprintf(full, sizeof(full), "%s%s\n", OLD, want);
	snprintf(msg, sizeof(msg), "%s: record is [%s], want [%s]", what, got,
		full);
	HW_CHECK(strcmp(got, full) == 0, msg);
}

static void	one_char(char c)
{
	char		arg[8];
	char		want[64];
	char		what[64];
	const char	*argv[] = {"hwtool", arg, NULL};

	snprintf(arg, sizeof(arg), "a%cb", c);
	snprintf(want, sizeof(want), "hwtool 'a%cb'", c);
	snprintf(what, sizeof(what), "char 0x%02x", (unsigned char)c);
	line_is(what, argv, want);
}

int	main(void)
{
	const char	*unsafe = " \t$*?\"\\;&|<>()~#!{}[]^`";
	size_t		i;

	et_begin();
	et_marker_tool("hwtool", "mark");
	et_marker_tool("hw tool", "mark");
	line_is("one word", (const char *[]){"true", NULL}, "true");
	line_is("safe chars only",
		(const char *[]){"hwtool", "--x=A-Za_z0.9/b:c,d@e%f+g", NULL},
		"hwtool --x=A-Za_z0.9/b:c,d@e%f+g");
	line_is("lone safe punctuation",
		(const char *[]){"hwtool", "=", "%", "+", "-", ".", "/", NULL},
		"hwtool = % + - . /");
	line_is("a space", (const char *[]){"hwtool", "a b", NULL},
		"hwtool 'a b'");
	line_is("mixed", (const char *[]){"hwtool", "x", "y z", "w", NULL},
		"hwtool x 'y z' w");
	line_is("a quote inside", (const char *[]){"hwtool", "it's", NULL},
		"hwtool 'it'\\''s'");
	line_is("a lone quote", (const char *[]){"hwtool", "'", NULL},
		"hwtool ''\\'''");
	line_is("two quotes", (const char *[]){"hwtool", "a''b", NULL},
		"hwtool 'a'\\'''\\''b'");
	line_is("an empty argument", (const char *[]){"hwtool", "", NULL},
		"hwtool ''");
	line_is("empty between", (const char *[]){"hwtool", "a", "", "b", NULL},
		"hwtool a '' b");
	line_is("a glob", (const char *[]){"hwtool", "*", NULL},
		"hwtool '*'");
	line_is("not ASCII", (const char *[]){"hwtool", "caf\xc3\xa9", NULL},
		"hwtool 'caf\xc3\xa9'");
	line_is("argv[0] quoted too", (const char *[]){"hw tool", "x", NULL},
		"'hw tool' x");
	for (i = 0; unsafe[i] != '\0'; i++)
		one_char(unsafe[i]);
	HW_CHECK(!et_exists("mark"), "a recorded tool ran");
	return (hw_done());
}
