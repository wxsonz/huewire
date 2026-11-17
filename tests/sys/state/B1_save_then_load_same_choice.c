/* B1: save then load gives the same choice back (one theme, a pair, names
** with spaces, # and UTF-8); the file holds exactly the lines.
** sys/state/CONTRACT.md */
#include "state_test.h"

static void	trip(const char *what, t_choice c, const char *file)
{
	char	buf[4096];
	char	msg[8192];
	long	n;
	t_err	err;

	st_clear();
	err = state_save(&c);
	snprintf(msg, sizeof(msg), "%s: state_save got %s", what, st_err(err));
	HW_CHECK(err == ERR_OK, msg);
	n = st_read(buf, sizeof(buf));
	snprintf(msg, sizeof(msg), "%s: the file holds \"%s\", want \"%s\"",
		what, n < 0 ? "(no file)" : buf, file);
	HW_CHECK(n == (long)strlen(file) && strcmp(buf, file) == 0, msg);
	st_same(what, &c);
}

int	main(void)
{
	hw_session_begin();
	trip("one theme", st_choice(1, "Catppuccin Mocha", NULL),
		"theme Catppuccin Mocha\n");
	trip("a pair", st_choice(2, "Rose Pine Dawn", "Rose Pine"),
		"light Rose Pine Dawn\ndark Rose Pine\n");
	trip("spaces kept", st_choice(1, "  a  b  ", NULL), "theme   a  b  \n");
	trip("a #", st_choice(1, "# not a comment", NULL),
		"theme # not a comment\n");
	trip("UTF-8", st_choice(2, "Ünïcode 日本語", "ダーク 🌙"),
		"light Ünïcode 日本語\ndark ダーク 🌙\n");
	trip("a name that is a keyword", st_choice(2, "dark ", "light "),
		"light dark \ndark light \n");
	return (hw_done());
}
