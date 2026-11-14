/* B2: otherwise the bytes go to a temporary file in the same folder
** (.<name>.huewire-tmp), synced and renamed over path; *changed is true.
** A reader never sees half a file.
** sys/files/CONTRACT.md */
#include "files_test.h"

/* path holds old (mode 0644); files_write of data must replace it by a
** new file, and a reader who opened the old one still reads it whole */
static void	replaced(const char *what, const char *name, const char *old,
	size_t oldlen, const char *data, size_t len)
{
	char		path[FT_PATH];
	char		msg[FT_PATH + 128];
	struct stat	before;
	struct stat	after;
	char		*buf;
	int			fd;

	ft_in(path, sizeof(path), name);
	ft_put(path, old, oldlen, 0644);
	if (stat(path, &before) != 0)
		ft_die("stat", path);
	fd = open(path, O_RDONLY);
	if (fd < 0)
		ft_die("open", path);
	ft_write(what, path, data, len, ERR_OK, true);
	snprintf(msg, sizeof(msg), "%s: %s does not hold exactly the new bytes",
		what, path);
	HW_CHECK(ft_holds(path, data, len), msg);
	snprintf(msg, sizeof(msg), "%s: the file was written in place, not "
		"renamed over (same inode)", what);
	HW_CHECK(stat(path, &after) == 0 && after.st_ino != before.st_ino, msg);
	buf = malloc(oldlen + 1);
	if (buf == NULL)
		exit(2);
	snprintf(msg, sizeof(msg), "%s: a reader of the old file saw it change "
		"(not whole any more)", what);
	HW_CHECK(read(fd, buf, oldlen + 1) == (ssize_t)oldlen
		&& memcmp(buf, old, oldlen) == 0, msg);
	free(buf);
	close(fd);
	snprintf(msg, sizeof(msg), "%s: a temporary file is left", what);
	HW_CHECK(ft_tmps(g_ft_dir) == 0, msg);
}

/* path does not exist; files_write makes it */
static void	made(const char *what, const char *name, const char *data,
	size_t len)
{
	char	path[FT_PATH];
	char	msg[FT_PATH + 128];

	ft_in(path, sizeof(path), name);
	ft_write(what, path, data, len, ERR_OK, true);
	snprintf(msg, sizeof(msg), "%s: %s does not hold exactly the bytes",
		what, path);
	HW_CHECK(ft_holds(path, data, len), msg);
	snprintf(msg, sizeof(msg), "%s: a temporary file is left", what);
	HW_CHECK(ft_tmps(g_ft_dir) == 0, msg);
}

int	main(void)
{
	static const char	nul[] = "x\0y\n";
	char				*big;
	size_t				i;
	int					before;

	ft_session();
	made("a new file", "new.conf", "set -g x 1\n", 11);
	made("a new empty file, len 0", "new-empty.conf", "", 0);
	made("a new file of bytes with NULs", "new.bin", nul, sizeof(nul) - 1);
	replaced("one byte differs", "a.conf", "colour #000000\n", 15,
		"colour #000001\n", 15);
	replaced("new bytes are longer (old is a prefix)", "b.conf", "abc", 3,
		"abcdef", 6);
	replaced("new bytes are shorter (a prefix of old)", "c.conf", "abcdef",
		6, "abc", 3);
	replaced("new bytes are empty, len 0", "d.conf", "abc\n", 4, "", 0);
	replaced("old file is empty", "e.conf", "", 0, "abc\n", 4);
	replaced("only a NUL byte differs", "f.bin", "a\0b", 3, "a\0c", 3);
	big = malloc(1048576);
	if (big == NULL)
		return (2);
	for (i = 0; i < 1048576; i++)
		big[i] = (char)(i * 7 % 251);
	replaced("1 MiB over a short file", "g.bin", "short\n", 6, big,
		1048576);
	free(big);
	/* data is len bytes, not a string: bytes past len are not written */
	made("len shorter than the string", "h.conf", "abcdef", 3);
	/* a second run with the same bytes changes nothing (B1 after B2) */
	before = ft_entries(g_ft_dir);
	made("the same file again with new bytes", "new.conf", "two\n", 4);
	{
		char	path[FT_PATH];

		ft_in(path, sizeof(path), "new.conf");
		ft_write("a second run with the same bytes", path, "two\n", 4,
			ERR_OK, false);
	}
	HW_CHECK(ft_entries(g_ft_dir) == before,
		"the folder gained or lost entries (only the file may be there)");
	return (hw_done());
}
