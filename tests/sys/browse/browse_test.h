/* tests/sys/browse/browse_test.h: shared helpers for the sys/browse tests
** (not a test). Session setup, theme files, and error names. */
#ifndef BROWSE_TEST_H
# define BROWSE_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/scheme/scheme.h"
# include "../../../sys/browse/browse.h"
# include "../../../sys/library/library.h"
# include <errno.h>

# define BT_PATH 1024

enum e_bt_dir
{
	BT_CONFIG,
	BT_DATA,
	BT_DIRS1,
	BT_DIRS2,
	BT_DIR_COUNT
};

static char	g_bt_dir[BT_DIR_COUNT][BT_PATH];

static inline const char	*bt_err(t_err e)
{
	static const char	*names[] = {"ERR_OK", "not built (ERR_NOT_BUILT)",
		"ERR_BAD_INPUT", "ERR_NOT_FOUND", "ERR_NO_SPACE", "ERR_IO"};

	if ((unsigned)e < ERR_COUNT)
		return (names[e]);
	return ("unknown error");
}

static inline void	bt_mkdirs(const char *path)
{
	char	buf[BT_PATH];
	size_t	i;

	snprintf(buf, sizeof(buf), "%s", path);
	for (i = 1; buf[i] != '\0'; i++)
	{
		if (buf[i] != '/')
			continue ;
		buf[i] = '\0';
		mkdir(buf, 0755);
		buf[i] = '/';
	}
	mkdir(buf, 0755);
}

static inline void	bt_in(char *path, size_t cap, int kind, const char *name)
{
	if (snprintf(path, cap, "%s/%s", g_bt_dir[kind], name) >= (int)cap)
	{
		fprintf(stderr, "test setup: path too long\n");
		exit(2);
	}
}

static inline void	bt_write(int kind, const char *name, const char *content)
{
	char	path[BT_PATH];
	char	dir[BT_PATH];
	char	*slash;
	FILE	*f;

	bt_in(path, sizeof(path), kind, name);
	snprintf(dir, sizeof(dir), "%s", path);
	slash = strrchr(dir, '/');
	if (slash != NULL)
	{
		*slash = '\0';
		bt_mkdirs(dir);
	}
	f = fopen(path, "w");
	if (f == NULL || fputs(content, f) < 0 || fclose(f) != 0)
	{
		fprintf(stderr, "test setup: cannot write %s: %s\n", path,
			strerror(errno));
		exit(2);
	}
}

static inline void	bt_session(void)
{
	char	dirs[2 * BT_PATH + 2];

	hw_session_begin();
	snprintf(g_bt_dir[BT_CONFIG], BT_PATH, "%s/ghostty/themes",
		getenv("XDG_CONFIG_HOME"));
	snprintf(g_bt_dir[BT_DATA], BT_PATH, "%s/huewire/themes",
		getenv("XDG_DATA_HOME"));
	snprintf(g_bt_dir[BT_DIRS1], BT_PATH, "%s/dirs1/ghostty/themes",
		g_hw_session);
	snprintf(g_bt_dir[BT_DIRS2], BT_PATH, "%s/dirs2/ghostty/themes",
		g_hw_session);
	snprintf(dirs, sizeof(dirs), "%s/dirs1:%s/dirs2", g_hw_session,
		g_hw_session);
	setenv("XDG_DATA_DIRS", dirs, 1);
}

#endif
