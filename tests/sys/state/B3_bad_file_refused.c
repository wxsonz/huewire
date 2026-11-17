/* B3: a file over 64 KiB, or a line not in the format: ERR_BAD_INPUT, out
** count 0; no final newline is fine. sys/state/CONTRACT.md */
#include "state_test.h"

static void	bad(const char *what, const char *data, size_t len)
{
	t_choice	got;

	st_put(data, len);
	st_loads(what, &got, ERR_BAD_INPUT);
}

static void	good(const char *what, const char *data, size_t len,
	const t_choice *want)
{
	st_put(data, len);
	st_same(what, want);
}

#define BAD(w, s) bad(w, s, sizeof(s) - 1)

int	main(void)
{
	static char	big[70000];
	t_choice	c;

	hw_session_begin();
	c = st_choice(1, "A", NULL);
	good("theme, no final newline", "theme A", 7, &c);
	c = st_choice(2, "A", "B");
	good("pair, no final newline", "light A\ndark B", 14, &c);
	BAD("unknown word", "colour A\n");
	BAD("keyword without a space", "themeA\n");
	BAD("keyword only", "theme\n");
	BAD("empty name", "theme \n");
	BAD("empty light name", "light \ndark B\n");
	BAD("dark before light", "dark B\nlight A\n");
	BAD("dark alone", "dark B\n");
	BAD("light alone", "light A\n");
	BAD("theme and light", "theme A\nlight B\n");
	BAD("theme and dark", "theme A\ndark B\n");
	BAD("two themes", "theme A\ntheme B\n");
	BAD("a third line", "light A\ndark B\ndark C\n");
	BAD("a blank line", "theme A\n\n");
	BAD("a leading blank line", "\ntheme A\n");
	BAD("a NUL in a name", "theme A\0B\n");
	BAD("a NUL after the lines", "theme A\n\0");
	BAD("upper case keyword", "Theme A\n");
	memset(big, 'x', sizeof(big));
	memcpy(big, "theme ", 6);
	big[sizeof(big) - 1] = '\n';
	bad("over 64 KiB", big, 65537);
	bad("well over 64 KiB", big, sizeof(big));
	return (hw_done());
}
