/* B6: files_same is true only for a regular file (or a link to one) of
** exactly those bytes; a missing file, a folder or other bytes: false,
** ERR_OK; not absolute: ERR_BAD_INPUT; unreadable: ERR_IO. Nothing changes.
** sys/files/CONTRACT.md */
#include "files_test.h"

/* files_same(path, data, len) gives want_err, and *same == want_same when
** want_err is ERR_OK; *same is false in every other case */
static void	check(const char *what, const char *path, const char *data,
	size_t len, t_err want_err, bool want_same)
{
	char	msg[FT_PATH + 256];
	bool	same;
	t_err	err;

	same = !want_same;
	err = files_same(path, data, len, &same);
	snprintf(msg, sizeof(msg), "%s: files_same(\"%s\") got %s, want %s",
		what, path, ft_err(err), ft_err(want_err));
	HW_CHECK(err == want_err, msg);
	if (err != want_err)
		return;
	if (want_err != ERR_OK)
		want_same = false;
	snprintf(msg, sizeof(msg), "%s: *same is %s, want %s", what,
		same ? "true" : "false", want_same ? "true" : "false");
	HW_CHECK(same == want_same, msg);
}

/* a file holding data: same bytes, then one byte different, then longer
** and shorter files; the file is never changed */
static void	bytes(const char *what, const char *name, const char *data,
	size_t len)
{
	char		path[FT_PATH];
	char		msg[FT_PATH + 128];
	char		*other;
	struct stat	before;
	struct stat	after;

	ft_in(path, sizeof(path), name);
	ft_put(path, data, len, 0640);
	if (stat(path, &before) != 0)
		ft_die("stat", path);
	check(what, path, data, len, ERR_OK, true);
	/* one byte different: the first, the last, then the middle */
	other = malloc(len + 2);
	if (other == NULL)
		exit(2);
	memcpy(other, data, len);
	if (len > 0)
	{
		other[0] ^= 1;
		check(what, path, other, len, ERR_OK, false);
		other[0] ^= 1;
		other[len - 1] ^= 1;
		check(what, path, other, len, ERR_OK, false);
		other[len - 1] ^= 1;
		other[len / 2] ^= 1;
		check(what, path, other, len, ERR_OK, false);
		other[len / 2] ^= 1;
	}
	/* the asked bytes are longer (one more byte), or shorter */
	other[len] = 'x';
	check(what, path, other, len + 1, ERR_OK, false);
	if (len > 0)
		check(what, path, data, len - 1, ERR_OK, false);
	free(other);
	snprintf(msg, sizeof(msg), "%s: the file was changed", what);
	HW_CHECK(ft_holds(path, data, len), msg);
	if (stat(path, &after) != 0)
		ft_die("stat", path);
	snprintf(msg, sizeof(msg), "%s: the file's mtime, ctime or inode "
		"changed", what);
	HW_CHECK(after.st_ino == before.st_ino
		&& after.st_mtim.tv_sec == before.st_mtim.tv_sec
		&& after.st_mtim.tv_nsec == before.st_mtim.tv_nsec
		&& after.st_ctim.tv_sec == before.st_ctim.tv_sec
		&& after.st_ctim.tv_nsec == before.st_ctim.tv_nsec, msg);
}

/* a missing file, a path through a regular file, a dangling link */
static void	missing(void)
{
	char	path[FT_PATH];
	char	plain[FT_PATH];
	int		entries;

	ft_in(path, sizeof(path), "nothing.conf");
	check("a missing file", path, "x\n", 2, ERR_OK, false);
	check("a missing file, empty bytes", path, "", 0, ERR_OK, false);
	ft_in(plain, sizeof(plain), "plain");
	ft_put(plain, "x\n", 2, 0644);
	entries = ft_entries(g_ft_dir);
	ft_in(path, sizeof(path), "plain/f.conf");
	check("a parent that is a regular file", path, "x\n", 2, ERR_OK, false);
	ft_in(path, sizeof(path), "no-folder/f.conf");
	check("a missing parent folder", path, "x\n", 2, ERR_OK, false);
	ft_in(path, sizeof(path), "dangling");
	if (symlink("nowhere", path) != 0)
		ft_die("symlink", path);
	check("a link to nothing", path, "x\n", 2, ERR_OK, false);
	HW_CHECK(ft_entries(g_ft_dir) == entries + 1,
		"a missing file: something was made");
}

/* a folder is never the same, whatever the bytes (even none) */
static void	folder(void)
{
	char	path[FT_PATH];
	char	inside[FT_PATH];

	ft_in(path, sizeof(path), "dir");
	if (mkdir(path, 0755) != 0)
		ft_die("mkdir", path);
	check("an empty folder", path, "", 0, ERR_OK, false);
	check("an empty folder, some bytes", path, "x\n", 2, ERR_OK, false);
	ft_join(inside, sizeof(inside), path, "inside");
	ft_put(inside, "x\n", 2, 0644);
	check("a folder with a file in it", path, "x\n", 2, ERR_OK, false);
	HW_CHECK(ft_entries(path) == 1 && ft_holds(inside, "x\n", 2),
		"a folder: its content changed");
}

/* a link to a file: same when the target is */
static void	links(void)
{
	char	target[FT_PATH];
	char	path[FT_PATH];

	ft_in(target, sizeof(target), "target.conf");
	ft_put(target, "linked\n", 7, 0644);
	ft_in(path, sizeof(path), "link.conf");
	if (symlink(target, path) != 0)
		ft_die("symlink", path);
	check("a link to a same file", path, "linked\n", 7, ERR_OK, true);
	check("a link to a file of other bytes", path, "other!\n", 7, ERR_OK,
		false);
	check("a link to a longer file", path, "linked", 6, ERR_OK, false);
	ft_in(path, sizeof(path), "link-link.conf");
	if (symlink("link.conf", path) != 0)
		ft_die("symlink", path);
	check("a relative link to a link to a same file", path, "linked\n", 7,
		ERR_OK, true);
	ft_in(path, sizeof(path), "link-dir.conf");
	if (symlink(g_ft_dir, path) != 0)
		ft_die("symlink", path);
	check("a link to a folder", path, "", 0, ERR_OK, false);
	HW_CHECK(lstat(path, &(struct stat){0}) == 0
		&& ft_holds(target, "linked\n", 7), "a link: something changed");
}

/* a path that is not absolute is refused before anything is read */
static void	relative(void)
{
	char	cwd[FT_PATH];

	ft_in(cwd, sizeof(cwd), "cwd");
	if (mkdir(cwd, 0755) != 0 || chdir(cwd) != 0)
		ft_die("mkdir/chdir", cwd);
	ft_put("f.conf", "x\n", 2, 0644);
	check("a relative path to a same file", "f.conf", "x\n", 2,
		ERR_BAD_INPUT, false);
	check("a relative path, ./", "./f.conf", "x\n", 2, ERR_BAD_INPUT,
		false);
	check("a relative path, sub/", "sub/f.conf", "x\n", 2, ERR_BAD_INPUT,
		false);
	check("an empty path", "", "x\n", 2, ERR_BAD_INPUT, false);
	if (chdir(g_ft_dir) != 0)
		ft_die("chdir", g_ft_dir);
}

/* a file that can't be read: ERR_IO (root reads anything: not run) */
static void	unreadable(void)
{
	char	path[FT_PATH];
	char	msg[FT_PATH + 128];

	if (geteuid() == 0)
	{
		printf("note: running as root, unreadable-file case not run\n");
		return;
	}
	ft_in(path, sizeof(path), "secret.conf");
	ft_put(path, "x\n", 2, 0000);
	check("an unreadable file (mode 000)", path, "x\n", 2, ERR_IO, false);
	check("an unreadable file, other bytes", path, "y\n", 2, ERR_IO, false);
	snprintf(msg, sizeof(msg), "an unreadable file: its mode changed");
	HW_CHECK(chmod(path, 0644) == 0 && ft_holds(path, "x\n", 2), msg);
}

/* contract silent on path length limit: PATH_MAX_LEN or longer is
** ERR_BAD_INPUT, *same is false */
static void	too_long(void)
{
	char	path[PATH_MAX_LEN + 16];
	size_t	base;

	base = (size_t)snprintf(path, sizeof(path), "%s/", g_ft_dir);
	memset(path + base, 'a', PATH_MAX_LEN - base);
	path[PATH_MAX_LEN] = '\0';
	check("a path of PATH_MAX_LEN bytes", path, "x\n", 2,
		ERR_BAD_INPUT, false);
}

/* contract silent on FIFOs: a FIFO or a link to one never blocks (checked
** with a 2s timeout) and is ERR_BAD_INPUT, *same is false */
static void	fifo_cases(void)
{
	char		fifo[FT_PATH];
	char		link[FT_PATH];
	struct stat	st;

	ft_in(fifo, sizeof(fifo), "pipe.fifo");
	if (mkfifo(fifo, 0644) != 0)
		ft_die("mkfifo", fifo);
	ft_in(link, sizeof(link), "pipe.link");
	if (symlink(fifo, link) != 0)
		ft_die("symlink", link);
	alarm(2);
	check("a FIFO", fifo, "x\n", 2, ERR_BAD_INPUT, false);
	check("a FIFO, empty bytes", fifo, "", 0, ERR_BAD_INPUT, false);
	check("a link to a FIFO", link, "x\n", 2, ERR_BAD_INPUT, false);
	alarm(0);
	HW_CHECK(lstat(fifo, &st) == 0 && S_ISFIFO(st.st_mode),
		"a FIFO: the FIFO changed");
	HW_CHECK(lstat(link, &st) == 0 && S_ISLNK(st.st_mode),
		"a link to a FIFO: the link changed");
}

int	main(void)
{
	static const char	nul[] = "a\0b\0\0c\n";
	char				*big;
	size_t				i;

	ft_session();
	bytes("a short text file", "short.conf", "set -g x 1\n", 11);
	bytes("an empty file, len 0", "empty.conf", "", 0);
	bytes("bytes with NULs in them", "nul.bin", nul, sizeof(nul) - 1);
	big = malloc(300000);
	if (big == NULL)
		return (2);
	for (i = 0; i < 300000; i++)
		big[i] = (char)('a' + i % 26);
	bytes("300000 bytes", "big.txt", big, 300000);
	free(big);
	missing();
	folder();
	links();
	relative();
	too_long();
	fifo_cases();
	unreadable();
	return (hw_done());
}
