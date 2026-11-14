/* B5: a path that is not absolute, a parent that can't be made, or a
** failed write or rename: ERR_BAD_INPUT (not absolute) or ERR_IO, no
** temporary file left behind, path as it was.
** sys/files/CONTRACT.md */
#include "files_test.h"
#include <signal.h>
#include <sys/resource.h>

/* a relative path: ERR_BAD_INPUT, nothing made in the current folder */
static void	relative(const char *path)
{
	char	msg[FT_PATH + 128];

	ft_write("a path that is not absolute", path, "x\n", 2, ERR_BAD_INPUT,
		false);
	snprintf(msg, sizeof(msg), "\"%s\": something was made in the current "
		"folder", path);
	HW_CHECK(ft_entries(".") == 0, msg);
}

/* the parent of path goes through the regular file at g_ft_dir/plain */
static void	through_file(const char *what, const char *rel)
{
	char	path[FT_PATH];
	char	plain[FT_PATH];
	char	msg[FT_PATH + 128];

	ft_in(path, sizeof(path), rel);
	ft_in(plain, sizeof(plain), "plain");
	ft_write(what, path, "x\n", 2, ERR_IO, false);
	snprintf(msg, sizeof(msg), "%s: the regular file in the way changed",
		what);
	HW_CHECK(ft_holds(plain, "in the way\n", 11), msg);
	snprintf(msg, sizeof(msg), "%s: a temporary file is left", what);
	HW_CHECK(ft_tmps(g_ft_dir) == 0, msg);
}

/* the write fails half way (file size limit): ERR_IO, old file whole */
static void	write_fails(void)
{
	struct rlimit	old;
	struct rlimit	lim;
	char			path[FT_PATH];
	char			*big;

	ft_in(path, sizeof(path), "limited.conf");
	ft_put(path, "old and whole\n", 14, 0644);
	big = malloc(65536);
	if (big == NULL || getrlimit(RLIMIT_FSIZE, &old) != 0)
		exit(2);
	memset(big, 'b', 65536);
	signal(SIGXFSZ, SIG_IGN);
	lim = old;
	lim.rlim_cur = 4096;
	if (setrlimit(RLIMIT_FSIZE, &lim) != 0)
		ft_die("setrlimit", path);
	ft_write("a write that fails half way (EFBIG)", path, big, 65536,
		ERR_IO, false);
	setrlimit(RLIMIT_FSIZE, &old);
	free(big);
	HW_CHECK(ft_holds(path, "old and whole\n", 14),
		"a failed write: path is not as it was");
	HW_CHECK(ft_tmps(g_ft_dir) == 0,
		"a failed write: a temporary file is left");
}

/* path is a folder: the rename fails; ERR_IO, the folder as it was */
static void	rename_fails(const char *what, const char *name, bool full)
{
	char		path[FT_PATH];
	char		inside[FT_PATH];
	char		msg[FT_PATH + 128];
	struct stat	st;

	ft_in(path, sizeof(path), name);
	if (mkdir(path, 0755) != 0)
		ft_die("mkdir", path);
	ft_join(inside, sizeof(inside), path, "inside");
	if (full)
		ft_put(inside, "keep\n", 5, 0644);
	ft_write(what, path, "x\n", 2, ERR_IO, false);
	snprintf(msg, sizeof(msg), "%s: the folder is not as it was", what);
	HW_CHECK(lstat(path, &st) == 0 && S_ISDIR(st.st_mode)
		&& ft_entries(path) == (full ? 1 : 0)
		&& (!full || ft_holds(inside, "keep\n", 5)), msg);
	snprintf(msg, sizeof(msg), "%s: a temporary file is left", what);
	HW_CHECK(ft_tmps(g_ft_dir) == 0 && ft_tmps(path) == 0, msg);
}

/* the folder can't be written: ERR_IO, the file as it was */
static void	folder_locked(void)
{
	char	dir[FT_PATH];
	char	path[FT_PATH];

	ft_in(dir, sizeof(dir), "locked");
	if (mkdir(dir, 0755) != 0)
		ft_die("mkdir", dir);
	ft_join(path, sizeof(path), dir, "f.conf");
	ft_put(path, "old\n", 4, 0644);
	chmod(dir, 0555);
	ft_write("a folder that can't be written", path, "new\n", 4, ERR_IO,
		false);
	HW_CHECK(ft_holds(path, "old\n", 4),
		"a folder that can't be written: path is not as it was");
	HW_CHECK(ft_tmps(dir) == 0,
		"a folder that can't be written: a temporary file is left");
	ft_join(path, sizeof(path), dir, "g/f.conf");
	ft_write("a parent that can't be made (folder not writable)", path,
		"x\n", 2, ERR_IO, false);
	HW_CHECK(ft_entries(dir) == 1,
		"a parent that can't be made: something was made");
	chmod(dir, 0755);
}

int	main(void)
{
	char	path[FT_PATH];
	char	cwd[FT_PATH];

	ft_session();
	/* not absolute, from an empty current folder in the session */
	ft_in(cwd, sizeof(cwd), "cwd");
	if (mkdir(cwd, 0755) != 0 || chdir(cwd) != 0)
		ft_die("mkdir/chdir", cwd);
	relative("f.conf");
	relative("./f.conf");
	relative("sub/f.conf");
	relative("");
	if (chdir(g_ft_dir) != 0)
		ft_die("chdir", g_ft_dir);
	/* a parent that can't be made: it goes through a regular file */
	ft_in(path, sizeof(path), "plain");
	ft_put(path, "in the way\n", 11, 0644);
	through_file("the parent is a regular file", "plain/f.conf");
	through_file("a grandparent is a regular file", "plain/sub/f.conf");
	write_fails();
	rename_fails("path is an empty folder", "dir-empty", false);
	rename_fails("path is a folder with a file in it", "dir-full", true);
	if (geteuid() != 0)
		folder_locked();
	else
		printf("note: running as root, unwritable-folder cases not run\n");
	return (hw_done());
}
