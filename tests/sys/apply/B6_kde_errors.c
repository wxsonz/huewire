/* B6, B10 (B5 for kde): render failure (count 0 or 3), kdeglobals over 1 MiB,
** and write failure (color-schemes is a regular file) return the error, name
** kde (and path on write failure) in one err line, write nothing and record
** nothing. */
#include "kde_test.h"

static void	check_render_fail(uint32_t count)
{
	t_schemes	s;
	t_tlog		t;
	char		path[PATH_MAX_LEN];

	s = at_pair(1, 2);
	s.count = count;
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_BAD_INPUT,
		"bad count did not return ERR_BAD_INPUT");
	HW_CHECK(strstr(t.log.err.data, "kde") != NULL,
		"render err does not name kde");
	HW_CHECK(at_one_line(&t.log.err), "render err is not one line");
	HW_CHECK(t.log.out.len == 0, "render failure wrote to out");
	snprintf(path, sizeof(path), "%s/color-schemes", getenv("XDG_DATA_HOME"));
	HW_CHECK(!at_exists(path), "render failure wrote color-schemes");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"render failure recorded an action");
}

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		*big;
	size_t		n;
	char		kpath[PATH_MAX_LEN];
	char		cpath[PATH_MAX_LEN];
	char		want_file[PATH_MAX_LEN + 64];
	FILE		*f;

	hw_session_begin();
	/* 1. render failures */
	check_render_fail(0);
	check_render_fail(3);
	/* 2. kdeglobals over 1 MiB */
	n = (1u << 20) + 1;
	big = malloc(n);
	if (big == NULL)
		hw_skip("test setup: no memory");
	memset(big, 'x', n);
	snprintf(kpath, sizeof(kpath), "%s/kdeglobals", getenv("XDG_CONFIG_HOME"));
	ak_write_bytes(kpath, big, n, 0644);
	free(big);
	s = at_single(4);
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_BAD_INPUT,
		"oversized kdeglobals did not return ERR_BAD_INPUT");
	HW_CHECK(strstr(t.log.err.data, "kde") != NULL,
		"read err does not name kde");
	HW_CHECK(at_one_line(&t.log.err), "read err is not one line");
	HW_CHECK(t.log.out.len == 0, "read failure wrote to out");
	snprintf(cpath, sizeof(cpath), "%s/color-schemes", getenv("XDG_DATA_HOME"));
	HW_CHECK(!at_exists(cpath), "read failure wrote color-schemes");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"read failure recorded an action");
	/* 3. write failure: <data>/color-schemes is a regular file */
	unlink(kpath);
	f = fopen(cpath, "w");
	if (f == NULL)
		hw_skip("test setup: could not create blocking color-schemes file");
	fclose(f);
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_IO,
		"write failure did not return ERR_IO");
	snprintf(want_file, sizeof(want_file), "%s/HuewireA.colors", cpath);
	HW_CHECK(strstr(t.log.err.data, "kde") != NULL,
		"write err does not name kde");
	HW_CHECK(strstr(t.log.err.data, want_file) != NULL,
		"write err does not name the failed path");
	HW_CHECK(at_one_line(&t.log.err), "write err is not one line");
	HW_CHECK(t.log.out.len == 0, "write failure wrote to out");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"write failure recorded an action");
	return (hw_done());
}
