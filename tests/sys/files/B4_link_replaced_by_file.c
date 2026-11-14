/* B4: when path is a link, the link is replaced by a file (gcs did the
** same: Path.replace).
** sys/files/CONTRACT.md */
#include "files_test.h"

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
	return (hw_done());
}
