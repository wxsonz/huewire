/* B5: with $HW_THEMES alone: count + skipped equals the number of theme
** files; dark entries all come before light ones; no name appears twice.
** sys/browse/CONTRACT.md */
#include "browse_test.h"
#include <dirent.h>

static uint32_t	count_theme_files(const char *themes)
{
	DIR				*dir;
	struct dirent	*e;
	struct stat		st;
	char			path[BT_PATH];
	uint32_t		n;

	dir = opendir(themes);
	if (dir == NULL)
		hw_skip("no theme folder (HW_THEMES)");
	n = 0;
	for (e = readdir(dir); e != NULL; e = readdir(dir))
	{
		if (e->d_name[0] == '.' || strlen(e->d_name) >= NAME_MAX_LEN)
			continue ;
		if (snprintf(path, sizeof(path), "%s/%s", themes, e->d_name)
			>= (int)sizeof(path))
			continue ;
		if (stat(path, &st) == 0 && S_ISREG(st.st_mode))
			n++;
	}
	closedir(dir);
	return (n);
}

int	main(void)
{
	const char	*themes;
	uint32_t	files;
	char		path[BT_PATH];
	char		link[BT_PATH + 16];
	t_browse	b;
	t_err		err;
	bool		saw_light;
	uint32_t	i;

	themes = getenv("HW_THEMES");
	if (themes == NULL || themes[0] == '\0')
		themes = "/usr/share/ghostty/themes";
	files = count_theme_files(themes);
	HW_CHECK(files > 0, "HW_THEMES has theme files");

	bt_session();
	snprintf(path, sizeof(path), "%s/dirs1/ghostty", g_hw_session);
	bt_mkdirs(path);
	snprintf(link, sizeof(link), "%s/themes", path);
	if (symlink(themes, link) != 0)
		return (2);

	err = browse_build(ACCENT_BLUE, &b);
	HW_CHECK(err == ERR_OK, "browse_build on HW_THEMES");
	HW_CHECK(b.count > 0, "browse_build produced entries");
	HW_CHECK(b.count + b.skipped == files,
		"count + skipped equals theme file count");

	saw_light = false;
	for (i = 0; i < b.count; i++)
	{
		if (!b.entry[i].item.is_dark)
			saw_light = true;
		else
			HW_CHECK(!saw_light, "dark entry after a light one");
		HW_CHECK(browse_find(&b, b.entry[i].item.name) == i,
			"name appears only once");
	}
	browse_free(&b);
	return (hw_done());
}
