/* B2: no themes gives ERR_OK and count 0; only broken themes gives count 0
** and skipped > 0; overflowing the 1 MiB names buffer returns library_list's
** error (ERR_NO_SPACE) and leaves *out zeroed. sys/browse/CONTRACT.md */
#include "browse_test.h"
#include <fcntl.h>

static void	write_nul_theme(int kind, const char *name)
{
	char	path[BT_PATH];
	FILE	*f;

	bt_mkdirs(g_bt_dir[kind]);
	bt_in(path, sizeof(path), kind, name);
	f = fopen(path, "wb");
	if (f == NULL || fwrite("bad\0theme", 1, 9, f) != 9 || fclose(f) != 0)
	{
		perror("test setup: write_nul_theme");
		exit(2);
	}
}

static void	make_many_names(void)
{
	char		path[BT_PATH];
	char		name[NAME_MAX_LEN];
	char		prefix[16];
	uint32_t	i;
	int			fd;

	bt_mkdirs(g_bt_dir[BT_DIRS1]);
	memset(name, 'a', sizeof(name));
	name[NAME_MAX_LEN - 1] = '\0';
	for (i = 0; i < 4150; i++)
	{
		snprintf(prefix, sizeof(prefix), "t_%04u_", i);
		memcpy(name, prefix, 7);
		bt_in(path, sizeof(path), BT_DIRS1, name);
		fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
		if (fd < 0)
		{
			perror("test setup: open");
			exit(2);
		}
		close(fd);
	}
}

int	main(void)
{
	t_browse	b;
	t_browse	zero;
	t_err		err;
	char		msg[128];

	bt_session();
	memset(&zero, 0, sizeof(zero));

	/* 1. no themes at all */
	memset(&b, 0x5a, sizeof(b));
	err = browse_build(ACCENT_BLUE, &b);
	snprintf(msg, sizeof(msg), "empty: got %s, want ERR_OK", bt_err(err));
	HW_CHECK(err == ERR_OK, msg);
	HW_CHECK(b.count == 0 && b.skipped == 0 && b.names == NULL
		&& b.entry == NULL, "empty: out is zeroed");
	browse_free(&b);

	/* 2. only broken theme */
	write_nul_theme(BT_CONFIG, "only_broken");
	memset(&b, 0x5a, sizeof(b));
	err = browse_build(ACCENT_BLUE, &b);
	HW_CHECK(err == ERR_OK && b.count == 0 && b.skipped == 1,
		"all broken: ERR_OK, count 0, skipped 1");
	HW_CHECK(b.names == NULL && b.entry == NULL,
		"all broken: no memory held");
	browse_free(&b);

	/* 3. > 1 MiB of names forces library_list to return ERR_NO_SPACE */
	make_many_names();
	memset(&b, 0x5a, sizeof(b));
	err = browse_build(ACCENT_BLUE, &b);
	snprintf(msg, sizeof(msg), "overflow: got %s, want ERR_NO_SPACE",
		bt_err(err));
	HW_CHECK(err == ERR_NO_SPACE, msg);
	HW_CHECK(memcmp(&b, &zero, sizeof(b)) == 0,
		"error leaves *out zeroed");
	return (hw_done());
}
