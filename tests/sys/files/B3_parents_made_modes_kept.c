/* B3: missing parent folders are made (mode 0755); a file is made with
** mode 0644, and an existing file keeps its mode.
** sys/files/CONTRACT.md */
#include "files_test.h"

/* 1 when path is a folder of exactly mode */
static int	is_dir(const char *path, mode_t mode)
{
	struct stat	st;

	return (lstat(path, &st) == 0 && S_ISDIR(st.st_mode)
		&& (st.st_mode & 07777) == mode);
}

/* 1 when path is a regular file of exactly mode */
static int	is_file(const char *path, mode_t mode)
{
	struct stat	st;

	return (lstat(path, &st) == 0 && S_ISREG(st.st_mode)
		&& (st.st_mode & 07777) == mode);
}

/* parents a/b/c missing: each made dmode, the file fmode */
static void	new_parents(const char *what, const char *top, mode_t dmode,
	mode_t fmode)
{
	char	path[FT_PATH];
	char	dir[FT_PATH];
	char	msg[FT_PATH + 128];

	ft_join(dir, sizeof(dir), g_ft_dir, top);
	ft_join(path, sizeof(path), dir, "b/c/f.conf");
	if (!ft_write(what, path, "x\n", 2, ERR_OK, true))
		return ;
	HW_CHECK(ft_holds(path, "x\n", 2), "the file does not hold the bytes");
	snprintf(msg, sizeof(msg), "%s: %s is not a folder of mode %04o", what,
		dir, (unsigned)dmode);
	HW_CHECK(is_dir(dir, dmode), msg);
	ft_join(path, sizeof(path), dir, "b");
	snprintf(msg, sizeof(msg), "%s: %s is not a folder of mode %04o", what,
		path, (unsigned)dmode);
	HW_CHECK(is_dir(path, dmode), msg);
	ft_join(path, sizeof(path), dir, "b/c");
	snprintf(msg, sizeof(msg), "%s: %s is not a folder of mode %04o", what,
		path, (unsigned)dmode);
	HW_CHECK(is_dir(path, dmode), msg);
	ft_join(path, sizeof(path), dir, "b/c/f.conf");
	snprintf(msg, sizeof(msg), "%s: the new file is not of mode %04o",
		what, (unsigned)fmode);
	HW_CHECK(is_file(path, fmode), msg);
	ft_join(path, sizeof(path), dir, "b/c");
	snprintf(msg, sizeof(msg), "%s: a temporary file is left", what);
	HW_CHECK(ft_tmps(path) == 0, msg);
}

/* an existing file of mode keeps it when its bytes change */
static void	kept(const char *name, mode_t mode)
{
	char	path[FT_PATH];
	char	msg[FT_PATH + 128];

	ft_in(path, sizeof(path), name);
	ft_put(path, "old\n", 4, mode);
	snprintf(msg, sizeof(msg), "a file of mode %04o", (unsigned)mode);
	if (!ft_write(msg, path, "new\n", 4, ERR_OK, true))
		return ;
	HW_CHECK(ft_holds(path, "new\n", 4), "the file does not hold the bytes");
	snprintf(msg, sizeof(msg), "a file of mode %04o lost its mode",
		(unsigned)mode);
	HW_CHECK(is_file(path, mode), msg);
}

int	main(void)
{
	char	path[FT_PATH];
	char	dir[FT_PATH];

	ft_session();
	/* umask 0: the modes must come from files_write, not be 0777/0666 */
	umask(0);
	new_parents("three missing parents, umask 000", "u0", 0755, 0644);
	/* the usual umask */
	umask(022);
	new_parents("three missing parents, umask 022", "u22", 0755, 0644);
	/* restrictive umask 077 masks group/other off new folders and files */
	umask(077);
	new_parents("three missing parents, umask 077", "u77", 0700, 0600);
	kept("m644_u77.conf", 0644);
	kept("m640_u77.conf", 0640);
	umask(0);
	/* an existing parent keeps its mode; only the missing one is made */
	ft_in(dir, sizeof(dir), "keep");
	if (mkdir(dir, 0700) != 0)
		ft_die("mkdir", dir);
	ft_join(path, sizeof(path), dir, "sub/f.conf");
	if (ft_write("one parent of two missing", path, "y\n", 2, ERR_OK, true))
	{
		HW_CHECK(is_dir(dir, 0700), "an existing parent's mode changed");
		ft_join(dir, sizeof(dir), g_ft_dir, "keep/sub");
		HW_CHECK(is_dir(dir, 0755), "the missing parent is not 0755");
		HW_CHECK(is_file(path, 0644), "the new file is not 0644");
	}
	/* a new file in an existing folder */
	ft_in(path, sizeof(path), "plain.conf");
	if (ft_write("a new file, parent there", path, "z\n", 2, ERR_OK, true))
		HW_CHECK(is_file(path, 0644), "the new file is not 0644");
	kept("m600.conf", 0600);
	kept("m755.conf", 0755);
	kept("m444.conf", 0444);
	kept("m640.conf", 0640);
	return (hw_done());
}
