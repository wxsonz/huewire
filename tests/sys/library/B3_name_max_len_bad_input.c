/* B3: a name of NAME_MAX_LEN bytes or more: ERR_BAD_INPUT; one byte
** less is a name. sys/library/CONTRACT.md */
#include "library_test.h"

/* n bytes of 'a' */
static void	fill(char *name, size_t n)
{
	memset(name, 'a', n);
	name[n] = '\0';
}

int	main(void)
{
	static char	name[2 * NAME_MAX_LEN];
	char		path[LT_PATH];
	size_t		n;

	lt_session();
	/* NAME_MAX_LEN - 1 bytes: the longest name; found and loaded */
	fill(name, NAME_MAX_LEN - 1);
	lt_in(path, sizeof(path), LT_CONFIG, name);
	lt_theme(path, 0x91);
	lt_finds("NAME_MAX_LEN - 1 bytes", name, path);
	lt_loads("NAME_MAX_LEN - 1 bytes", name, path, 0x91);
	/* NAME_MAX_LEN bytes and longer: ERR_BAD_INPUT, a file or not */
	for (n = NAME_MAX_LEN; n <= NAME_MAX_LEN + 40; n += 20)
	{
		fill(name, n);
		lt_find_fails("a relative name too long", name, ERR_BAD_INPUT);
		lt_load_fails("a relative name too long", name, ERR_BAD_INPUT);
	}
	/* an absolute name of NAME_MAX_LEN bytes or more, for a file that
	** is there. The contract is silent on library_find (B2: the name is
	** the path), so this tests what it does now: it finds the file.
	** library_load can't keep such a name in t_raw.name: ERR_BAD_INPUT */
	fill(name, NAME_MAX_LEN - 1);
	lt_in(path, sizeof(path), LT_CONFIG, name);
	HW_CHECK(strlen(path) >= NAME_MAX_LEN, "setup: the path is long");
	lt_finds("a long absolute name", path, path);
	lt_load_fails("a long absolute name", path, ERR_BAD_INPUT);
	return (hw_done());
}
