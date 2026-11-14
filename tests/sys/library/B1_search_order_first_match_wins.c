/* B1: the theme folders are searched in order (config ghostty, data
** huewire, each XDG_DATA_DIRS dir's ghostty) and the first match wins; the
** path is the folder, "/", name. sys/library/CONTRACT.md */
#include "library_test.h"

/* name in each folder kind whose bit is set in mask; bg = 0xc0 + kind */
static void	put(const char *name, unsigned mask)
{
	char	path[LT_PATH];
	int		k;

	for (k = 0; k < LT_DIR_COUNT; k++)
	{
		if ((mask & (1u << k)) == 0)
			continue ;
		lt_in(path, sizeof(path), k, name);
		lt_theme(path, 0xc0u + (unsigned)k);
	}
}

/* name, found in folder kind want, by find and by load */
static void	expect(const char *what, const char *name, int want)
{
	char	path[LT_PATH];

	lt_in(path, sizeof(path), want, name);
	lt_finds(what, name, path);
	lt_loads(what, name, path, 0xc0u + (unsigned)want);
}

int	main(void)
{
	lt_session();
	/* first, while the other theme folders don't exist yet */
	put("only-dirs2", 1u << LT_DIRS2);
	expect("only in the last XDG_DATA_DIRS dir, others missing",
		"only-dirs2", LT_DIRS2);
	put("only-config", 1u << LT_CONFIG);
	expect("only in config", "only-config", LT_CONFIG);
	put("only-data", 1u << LT_DATA);
	expect("only in data", "only-data", LT_DATA);
	put("only-dirs1", 1u << LT_DIRS1);
	expect("only in the first XDG_DATA_DIRS dir", "only-dirs1", LT_DIRS1);
	put("everywhere", 0xfu);
	expect("in every folder: config wins", "everywhere", LT_CONFIG);
	put("not-config", 0xeu);
	expect("data before XDG_DATA_DIRS", "not-config", LT_DATA);
	put("dirs-only", 0xcu);
	expect("first XDG_DATA_DIRS dir before the second", "dirs-only",
		LT_DIRS1);
	put("config-dirs2", 0x9u);
	expect("config before the last dir", "config-dirs2", LT_CONFIG);
	put("data-dirs2", 0xau);
	expect("data before the last dir", "data-dirs2", LT_DATA);
	put("My Theme (dark) 2", 1u << LT_DIRS1);
	expect("a name with spaces", "My Theme (dark) 2", LT_DIRS1);
	put(".hidden", 1u << LT_DATA);
	expect("a name starting with a dot", ".hidden", LT_DATA);
	return (hw_done());
}
