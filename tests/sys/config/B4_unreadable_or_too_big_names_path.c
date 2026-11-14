/* B4: a file that can't be read, or over 1 MiB: ERR_IO or ERR_BAD_INPUT,
** err names the path. sys/config/CONTRACT.md */
#include "config_test.h"

#define MIB 1048576

static t_err	load(const char *what)
{
	t_config	c;
	t_text		err;
	t_err		r;

	err = ct_reset(&c);
	r = config_load(&c, &err);
	fprintf(stderr, "%s: returned %d, err '%.300s'\n", what, (int)r,
		g_err_buf);
	return (r);
}

static void	check_names_path(const char *msg)
{
	char	path[PATH_MAX_LEN];

	ct_config_path(path, sizeof(path));
	HW_CHECK(ct_has(g_err_buf, path), msg);
}

/* a file of exactly n bytes: comment lines, then a last good line */
static void	write_sized(size_t n)
{
	const char	*last = "accent = \"red\"\n";
	char		*buf;
	size_t		i;
	size_t		tail;

	buf = malloc(n);
	if (buf == NULL)
		exit(2);
	memset(buf, ' ', n);
	tail = strlen(last);
	for (i = 0; i + 64 <= n - tail; i += 64)
	{
		buf[i] = '#';
		buf[i + 63] = '\n';
	}
	buf[n - tail - 1] = '\n';
	memcpy(buf + n - tail, last, tail);
	if (i < n - tail)
		buf[i] = '#';
	ct_write_config(buf, n);
	free(buf);
}

int	main(void)
{
	char	path[PATH_MAX_LEN];
	t_err	r;

	hw_session_begin();
	ct_config_path(path, sizeof(path));
	/* config.toml is a folder: can't be read */
	ct_mkdir_huewire();
	mkdir(path, 0755);
	r = load("a folder");
	HW_CHECK(r == ERR_IO, "a config.toml that is a folder: ERR_IO");
	check_names_path("err names the path (folder)");
	rmdir(path);
	/* no read permission (root reads anything: skip that case) */
	ct_write_config_str("accent = \"red\"\n");
	chmod(path, 0);
	if (geteuid() != 0)
	{
		r = load("mode 000");
		HW_CHECK(r == ERR_IO, "an unreadable file: ERR_IO");
		check_names_path("err names the path (mode 000)");
	}
	chmod(path, 0644);
	/* one byte over 1 MiB */
	write_sized(MIB + 1);
	r = load("1 MiB + 1");
	HW_CHECK(r == ERR_BAD_INPUT, "a file over 1 MiB: ERR_BAD_INPUT");
	check_names_path("err names the path (over 1 MiB)");
	/* far over: the size is checked, not just a prefix read */
	write_sized(4 * MIB);
	r = load("4 MiB");
	HW_CHECK(r == ERR_BAD_INPUT, "a 4 MiB file: ERR_BAD_INPUT");
	check_names_path("err names the path (4 MiB)");
	/* exactly 1 MiB is not over: it loads */
	write_sized(MIB);
	r = load("exactly 1 MiB");
	HW_CHECK(r == ERR_OK, "a file of exactly 1 MiB loads");
	return (hw_done());
}
