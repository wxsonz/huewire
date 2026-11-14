/* B1: when path already holds exactly data, nothing is written (not even
** its mtime changes), *changed is false, ERR_OK.
** sys/files/CONTRACT.md */
#include "files_test.h"

#define OLD 1000000000

/* sets the mtime and atime of path to OLD */
static void	age(const char *path)
{
	struct timespec	ts[2];

	ts[0].tv_sec = OLD;
	ts[0].tv_nsec = 0;
	ts[1] = ts[0];
	if (utimensat(AT_FDCWD, path, ts, AT_SYMLINK_NOFOLLOW) != 0)
		ft_die("utimensat", path);
}

/* path holds data (mode 0640, old mtime); files_write of the same bytes
** must leave the file and its folder untouched */
static void	same(const char *what, const char *name, const char *data,
	size_t len)
{
	char		path[FT_PATH];
	char		msg[FT_PATH + 128];
	struct stat	before;
	struct stat	after;
	struct stat	dbefore;
	struct stat	dafter;

	ft_in(path, sizeof(path), name);
	ft_put(path, data, len, 0640);
	age(path);
	age(g_ft_dir);
	if (stat(path, &before) != 0 || stat(g_ft_dir, &dbefore) != 0)
		ft_die("stat", path);
	ft_write(what, path, data, len, ERR_OK, false);
	snprintf(msg, sizeof(msg), "%s: %s no longer holds the same bytes",
		what, path);
	HW_CHECK(ft_holds(path, data, len), msg);
	if (stat(path, &after) != 0 || stat(g_ft_dir, &dafter) != 0)
		ft_die("stat", path);
	snprintf(msg, sizeof(msg), "%s: the file was replaced (inode changed)",
		what);
	HW_CHECK(after.st_ino == before.st_ino, msg);
	snprintf(msg, sizeof(msg), "%s: the file's mtime changed", what);
	HW_CHECK(after.st_mtim.tv_sec == before.st_mtim.tv_sec
		&& after.st_mtim.tv_nsec == before.st_mtim.tv_nsec, msg);
	snprintf(msg, sizeof(msg), "%s: the file's ctime changed (written or "
		"chmod-ed)", what);
	HW_CHECK(after.st_ctim.tv_sec == before.st_ctim.tv_sec
		&& after.st_ctim.tv_nsec == before.st_ctim.tv_nsec, msg);
	snprintf(msg, sizeof(msg), "%s: the file's mode changed", what);
	HW_CHECK(after.st_mode == before.st_mode, msg);
	snprintf(msg, sizeof(msg), "%s: the folder's mtime changed (a temporary "
		"file was made?)", what);
	HW_CHECK(dafter.st_mtim.tv_sec == dbefore.st_mtim.tv_sec
		&& dafter.st_mtim.tv_nsec == dbefore.st_mtim.tv_nsec, msg);
	snprintf(msg, sizeof(msg), "%s: a temporary file is left", what);
	HW_CHECK(ft_tmps(g_ft_dir) == 0, msg);
}

int	main(void)
{
	static const char	nul[] = "a\0b\0\0c\n";
	char				*big;
	size_t				i;

	ft_session();
	same("a short text file", "short.conf", "set -g x 1\n", 11);
	same("an empty file, len 0", "empty.conf", "", 0);
	same("bytes with NULs in them", "nul.bin", nul, sizeof(nul) - 1);
	big = malloc(300000);
	if (big == NULL)
		return (2);
	for (i = 0; i < 300000; i++)
		big[i] = (char)('a' + i % 26);
	same("300000 bytes", "big.txt", big, 300000);
	free(big);
	return (hw_done());
}
