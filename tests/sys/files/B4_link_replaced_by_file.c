/* B4: when path is a link, the link is replaced by a file (gcs did the
** same: Path.replace).
** sys/files/CONTRACT.md */
#include "files_test.h"

#define OLD 1000000000

/* sets the mtime and atime of path to OLD without following symlinks */
static void	age(const char *path)
{
	struct timespec	ts[2];

	ts[0].tv_sec = OLD;
	ts[0].tv_nsec = 0;
	ts[1] = ts[0];
	if (utimensat(AT_FDCWD, path, ts, AT_SYMLINK_NOFOLLOW) != 0)
		ft_die("utimensat", path);
}

/* B4 when target already holds data, B1 holds: link stays a link, target
** and folder are untouched, *changed is false */
static void	link_same(void)
{
	char		path[FT_PATH];
	char		tpath[FT_PATH];
	struct stat	before;
	struct stat	after;
	struct stat	dbefore;
	struct stat	dafter;
	struct stat	lstat_after;

	ft_in(path, sizeof(path), "d.conf");
	ft_in(tpath, sizeof(tpath), "d.target");
	ft_put(tpath, "same\n", 5, 0640);
	if (symlink(tpath, path) != 0)
		ft_die("symlink", path);
	age(tpath);
	age(path);
	age(g_ft_dir);
	if (stat(tpath, &before) != 0 || stat(g_ft_dir, &dbefore) != 0)
		ft_die("stat", tpath);
	ft_write("a link whose target holds the data", path, "same\n", 5,
		ERR_OK, false);
	HW_CHECK(lstat(path, &lstat_after) == 0 && S_ISLNK(lstat_after.st_mode),
		"a link whose target holds data: link was replaced");
	HW_CHECK(ft_holds(tpath, "same\n", 5),
		"a link whose target holds data: target bytes changed");
	if (stat(tpath, &after) != 0 || stat(g_ft_dir, &dafter) != 0)
		ft_die("stat", tpath);
	HW_CHECK(after.st_ino == before.st_ino,
		"a link whose target holds data: target inode changed");
	HW_CHECK(after.st_mtim.tv_sec == before.st_mtim.tv_sec
		&& after.st_mtim.tv_nsec == before.st_mtim.tv_nsec,
		"a link whose target holds data: target mtime changed");
	HW_CHECK(after.st_ctim.tv_sec == before.st_ctim.tv_sec
		&& after.st_ctim.tv_nsec == before.st_ctim.tv_nsec,
		"a link whose target holds data: target ctime changed");
	HW_CHECK(after.st_mode == before.st_mode,
		"a link whose target holds data: target mode changed");
	HW_CHECK(dafter.st_mtim.tv_sec == dbefore.st_mtim.tv_sec
		&& dafter.st_mtim.tv_nsec == dbefore.st_mtim.tv_nsec,
		"a link whose target holds data: folder mtime changed");
	HW_CHECK(ft_tmps(g_ft_dir) == 0,
		"a link whose target holds data: a temporary file is left");
}

/* path is a symlink to target (target holding tdata, or missing):
** files_write must leave a regular file at path and the target as it was */
static void	link_case(const char *what, const char *name, const char *target,
	const char *tdata)
{
	char	path[FT_PATH];
	char	tpath[FT_PATH];
	char	msg[FT_PATH + 128];

	ft_in(path, sizeof(path), name);
	ft_in(tpath, sizeof(tpath), target);
	if (tdata != NULL)
		ft_put(tpath, tdata, strlen(tdata), 0644);
	if (symlink(tpath, path) != 0)
		ft_die("symlink", path);
	ft_write(what, path, "generated\n", 10, ERR_OK, true);
	snprintf(msg, sizeof(msg), "%s: %s is not a regular file holding the "
		"bytes (still a link?)", what, path);
	HW_CHECK(ft_holds(path, "generated\n", 10), msg);
	if (tdata != NULL)
	{
		snprintf(msg, sizeof(msg), "%s: the link's target %s changed", what,
			tpath);
		HW_CHECK(ft_holds(tpath, tdata, strlen(tdata)), msg);
	}
	else
	{
		snprintf(msg, sizeof(msg), "%s: the dangling link's target %s was "
			"made", what, tpath);
		HW_CHECK(access(tpath, F_OK) != 0, msg);
	}
	snprintf(msg, sizeof(msg), "%s: a temporary file is left", what);
	HW_CHECK(ft_tmps(g_ft_dir) == 0, msg);
}

int	main(void)
{
	char		path[FT_PATH];
	char		tdir[FT_PATH];
	struct stat	st;

	ft_session();
	link_case("a link to a file of other bytes", "a.conf", "a.target",
		"theirs\n");
	link_case("a dangling link", "b.conf", "b.missing", NULL);
	/* a link to a folder: the folder and what is in it stay */
	ft_in(tdir, sizeof(tdir), "c.dir");
	if (mkdir(tdir, 0755) != 0)
		ft_die("mkdir", tdir);
	ft_in(path, sizeof(path), "c.dir/inside");
	ft_put(path, "keep\n", 5, 0644);
	ft_in(path, sizeof(path), "c.conf");
	if (symlink(tdir, path) != 0)
		ft_die("symlink", path);
	ft_write("a link to a folder", path, "generated\n", 10, ERR_OK, true);
	HW_CHECK(ft_holds(path, "generated\n", 10),
		"a link to a folder: path is not a regular file holding the bytes");
	HW_CHECK(lstat(tdir, &st) == 0 && S_ISDIR(st.st_mode)
		&& ft_entries(tdir) == 1,
		"a link to a folder: the folder or its file changed");
	ft_in(path, sizeof(path), "c.dir/inside");
	HW_CHECK(ft_holds(path, "keep\n", 5),
		"a link to a folder: the file in the folder changed");
	HW_CHECK(ft_tmps(tdir) == 0, "a temporary file was left in the folder");
	link_same();
	return (hw_done());
}
