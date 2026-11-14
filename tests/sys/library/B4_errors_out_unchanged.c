/* B4: no match ERR_NOT_FOUND; a file that can't be read ERR_IO; a file
** over 1 MiB, or one theme_parse refuses (a NUL byte in it), ERR_BAD_INPUT;
** out unchanged on every error.
** sys/library/CONTRACT.md */
#include "library_test.h"

#define MIB 1048576L

/* a valid theme followed by blank lines, size bytes in all */
static void	big_theme(const char *path, long size)
{
	FILE	*f;
	long	n;

	lt_theme(path, 0x81);
	f = fopen(path, "a");
	if (f == NULL)
		exit(2);
	n = ftell(f);
	while (n++ < size)
		fputc('\n', f);
	fclose(f);
}

/* "background = #000000\n", one NUL byte, "x\n" */
static void	nul_theme(const char *path)
{
	static const char	data[] = "background = #000000\n\0x\n";
	FILE				*f;

	lt_write(path, "");
	f = fopen(path, "wb");
	if (f == NULL || fwrite(data, 1, sizeof(data) - 1, f) != sizeof(data) - 1
		|| fclose(f) != 0)
		exit(2);
}

int	main(void)
{
	char		path[LT_PATH];
	struct stat	st;

	lt_session();
	/* nothing anywhere, theme folders missing */
	lt_find_fails("no theme folders", "nowhere", ERR_NOT_FOUND);
	lt_load_fails("no theme folders", "nowhere", ERR_NOT_FOUND);
	/* folders there, name not in any */
	lt_in(path, sizeof(path), LT_CONFIG, "other");
	lt_theme(path, 0x80);
	lt_in(path, sizeof(path), LT_DIRS2, "other");
	lt_theme(path, 0x80);
	lt_find_fails("not in any folder", "nowhere", ERR_NOT_FOUND);
	lt_load_fails("not in any folder", "nowhere", ERR_NOT_FOUND);
	lt_find_fails("names are case-sensitive", "OTHER", ERR_NOT_FOUND);
	/* over 1 MiB */
	lt_in(path, sizeof(path), LT_CONFIG, "big");
	big_theme(path, MIB + 1);
	HW_CHECK(stat(path, &st) == 0 && st.st_size == MIB + 1,
		"setup: big file is 1 MiB + 1 byte");
	lt_load_fails("a file of 1 MiB + 1 byte", "big", ERR_BAD_INPUT);
	/* theme_parse refuses it: a NUL byte inside */
	lt_in(path, sizeof(path), LT_CONFIG, "has-nul");
	nul_theme(path);
	HW_CHECK(stat(path, &st) == 0 && st.st_size == 24,
		"setup: NUL file is 24 bytes");
	lt_finds("a file theme_parse refuses is still a match", "has-nul", path);
	lt_load_fails("a file with a NUL byte", "has-nul", ERR_BAD_INPUT);
	/* a file that can't be read (root reads anything: skip that case) */
	lt_in(path, sizeof(path), LT_DATA, "locked");
	lt_theme(path, 0x82);
	chmod(path, 0);
	if (geteuid() != 0)
	{
		lt_finds("an unreadable regular file is still a match", "locked",
			path);
		lt_load_fails("an unreadable file", "locked", ERR_IO);
	}
	else
		printf("note: running as root, unreadable-file case not run\n");
	chmod(path, 0644);
	return (hw_done());
}
