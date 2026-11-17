/* B6: with $HW_THEMES as the only theme folder, library_list gives
** exactly its file names, sorted by strcmp. sys/library/CONTRACT.md */
#include "library_test.h"
#include <dirent.h>

#define LIST_CAP (1 << 20)

static int	cmp(const void *a, const void *b)
{
	return (strcmp(*(char *const *)a, *(char *const *)b));
}

int	main(void)
{
	static char		want[LIST_CAP];
	char			*names[8192];
	const char		*themes;
	char			path[LT_PATH];
	char			link[LT_PATH + 16];
	struct stat		st;
	struct dirent	*e;
	DIR				*dir;
	size_t			n;
	size_t			i;
	size_t			len;

	themes = getenv("HW_THEMES");
	if (themes == NULL || themes[0] == '\0')
		themes = "/usr/share/ghostty/themes";
	dir = opendir(themes);
	if (dir == NULL)
		hw_skip("no theme folder (HW_THEMES)");
	/* the file names, as ls shows them (the folder's own order, sorted) */
	n = 0;
	len = 0;
	e = readdir(dir);
	for (; e != NULL; e = readdir(dir))
	{
		snprintf(path, sizeof(path), "%s/%s", themes, e->d_name);
		if (e->d_name[0] == '.' || stat(path, &st) != 0
			|| !S_ISREG(st.st_mode) || n == 8192)
			continue ;
		names[n++] = strdup(e->d_name);
	}
	closedir(dir);
	qsort(names, n, sizeof(names[0]), cmp);
	for (i = 0; i < n; i++)
	{
		len += (size_t)snprintf(want + len, sizeof(want) - len, "%s,",
			names[i]);
		free(names[i]);
	}
	if (len > 0)
		want[len - 1] = '\0';
	/* the folder is the only one: a link where XDG_DATA_DIRS looks */
	lt_session();
	snprintf(path, sizeof(path), "%s/dirs1/ghostty", g_hw_session);
	lt_mkdirs(path);
	snprintf(link, sizeof(link), "%s/themes", path);
	if (symlink(themes, link) != 0)
		return (2);
	HW_CHECK(n > 0, "no themes in HW_THEMES");
	lt_lists("$HW_THEMES alone", want);
	return (hw_done());
}
