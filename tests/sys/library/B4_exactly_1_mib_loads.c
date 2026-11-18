/* B4: a file of exactly 1 MiB is not over the limit: it loads (B4's
** other side: 1 MiB + 1 byte is in B4_errors_out_unchanged.c).
** sys/library/CONTRACT.md */
#include "library_test.h"

#define MIB 1048576L

/* a valid theme followed by blank lines, size bytes in all */
static void	big_theme(const char *path, long size)
{
	FILE	*f;
	long	n;

	lt_theme(path, 0x83);
	f = fopen(path, "a");
	if (f == NULL)
		exit(2);
	n = ftell(f);
	while (n++ < size)
		fputc('\n', f);
	fclose(f);
}

int	main(void)
{
	char		path[LT_PATH];
	struct stat	st;

	lt_session();
	lt_in(path, sizeof(path), LT_CONFIG, "exact");
	big_theme(path, MIB);
	HW_CHECK(stat(path, &st) == 0 && st.st_size == MIB,
		"setup: the file is exactly 1 MiB");
	lt_loads("a file of exactly 1 MiB", "exact", path, 0x83);
	return (hw_done());
}
