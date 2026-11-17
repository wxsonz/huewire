/* tests/sys/record/record_test.h: shared by the sys/record tests (not a
** test). A session, the record folder's paths, records and error names. */
#ifndef RECORD_TEST_H
# define RECORD_TEST_H

# include "../../lib/hwtest.h"
# include "../../../sys/record/record.h"
# include "../../../core/text/text.h"
# include <fcntl.h>

static inline const char	*rt_err(t_err e)
{
	static const char	*names[] = {"ERR_OK", "not built (ERR_NOT_BUILT)",
		"ERR_BAD_INPUT", "ERR_NOT_FOUND", "ERR_NO_SPACE", "ERR_IO"};

	if ((unsigned)e < ERR_COUNT)
		return (names[e]);
	return ("unknown error");
}

/* the app's folder (name NULL) or a file in it, in the session */
static inline void	rt_path(const char *app, const char *name, char *out,
	size_t cap)
{
	if (name == NULL)
		snprintf(out, cap, "%s/huewire/install/%s",
			getenv("XDG_STATE_HOME"), app);
	else
		snprintf(out, cap, "%s/huewire/install/%s/%s",
			getenv("XDG_STATE_HOME"), app, name);
}

/* 1 when the path exists (a link is not followed) */
static inline int	rt_exists(const char *path)
{
	struct stat	st;

	return (lstat(path, &st) == 0);
}

/* the app's manifest holds len bytes of data (its folder made) */
static inline void	rt_put(const char *app, const char *data, size_t len)
{
	char	path[1024];
	char	cmd[1100];
	int		fd;

	rt_path(app, NULL, path, sizeof(path));
	snprintf(cmd, sizeof(cmd), "mkdir -p '%s'", path);
	if (system(cmd) != 0)
		exit(2);
	rt_path(app, "manifest", path, sizeof(path));
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0 || (len > 0 && write(fd, data, len) != (ssize_t)len))
	{
		perror("test setup: manifest");
		exit(2);
	}
	close(fd);
}

/* the app's manifest into buf; returns its length, -1 if none */
static inline long	rt_read(const char *app, char *buf, size_t cap)
{
	char	path[1024];
	FILE	*f;
	size_t	n;

	rt_path(app, "manifest", path, sizeof(path));
	f = fopen(path, "rb");
	if (f == NULL)
		return (-1);
	n = fread(buf, 1, cap - 1, f);
	fclose(f);
	buf[n] = '\0';
	return ((long)n);
}

/* record_load gives want_err, and count 0 when it isn't ERR_OK; returns 1
** when the error is as wanted */
static inline int	rt_loads(const char *what, const char *app, t_record *out,
	t_err want)
{
	char	msg[2048];
	t_err	err;

	memset(out, 0x55, sizeof(*out));
	err = record_load(app, out);
	snprintf(msg, sizeof(msg), "%s: record_load got %s, want %s", what,
		rt_err(err), rt_err(want));
	HW_CHECK(err == want, msg);
	if (err != ERR_OK)
	{
		snprintf(msg, sizeof(msg), "%s: out count is %u after an error",
			what, out->count);
		HW_CHECK(out->count == 0, msg);
	}
	return (err == want);
}

/* an entry: path (may be ""), whether it existed, a digest (may be "") */
static inline t_record_entry	rt_entry(const char *path, bool existed,
	const char *wrote)
{
	t_record_entry	e;

	memset(&e, 0, sizeof(e));
	snprintf(e.path, sizeof(e.path), "%s", path);
	e.existed = existed;
	e.has_orig = existed;
	snprintf(e.wrote, sizeof(e.wrote), "%s", wrote);
	return (e);
}

/* one more value on the entry; old NULL: it had none */
static inline void	rt_value(t_record_entry *e, const char *key,
	const char *old)
{
	t_record_value	*v;

	v = &e->value[e->nvalue++];
	snprintf(v->key, sizeof(v->key), "%s", key);
	v->had = (old != NULL);
	if (old != NULL)
		snprintf(v->old, sizeof(v->old), "%s", old);
}

/* load gives exactly the record want */
static inline void	rt_same(const char *what, const char *app,
	const t_record *want)
{
	char		msg[16384];
	t_record	got;
	uint32_t	i;
	uint32_t	v;

	if (!rt_loads(what, app, &got, ERR_OK))
		return ;
	snprintf(msg, sizeof(msg), "%s: ndir %u, want %u", what, got.ndir,
		want->ndir);
	HW_CHECK(got.ndir == want->ndir, msg);
	for (i = 0; i < want->ndir && got.ndir == want->ndir; i++)
	{
		snprintf(msg, sizeof(msg), "%s: dir %u differs (\"%s\", want \"%s\")",
			what, i, got.dir[i], want->dir[i]);
		HW_CHECK(strcmp(got.dir[i], want->dir[i]) == 0, msg);
	}
	snprintf(msg, sizeof(msg), "%s: count %u, want %u", what, got.count,
		want->count);
	HW_CHECK(got.count == want->count, msg);
	for (i = 0; i < want->count && got.count == want->count; i++)
	{
		snprintf(msg, sizeof(msg), "%s: entry %u differs (path \"%s\", "
			"want \"%s\")", what, i, got.entry[i].path, want->entry[i].path);
		HW_CHECK(strcmp(got.entry[i].path, want->entry[i].path) == 0
			&& got.entry[i].existed == want->entry[i].existed
			&& got.entry[i].has_orig == want->entry[i].has_orig
			&& strcmp(got.entry[i].wrote, want->entry[i].wrote) == 0
			&& got.entry[i].nvalue == want->entry[i].nvalue, msg);
		for (v = 0; v < want->entry[i].nvalue && v < got.entry[i].nvalue; v++)
		{
			snprintf(msg, sizeof(msg), "%s: entry %u value %u is %s=\"%s\" "
				"(had %d), want %s=\"%s\" (had %d)", what, i, v,
				got.entry[i].value[v].key, got.entry[i].value[v].old,
				got.entry[i].value[v].had, want->entry[i].value[v].key,
				want->entry[i].value[v].old, want->entry[i].value[v].had);
			HW_CHECK(strcmp(got.entry[i].value[v].key,
					want->entry[i].value[v].key) == 0
				&& got.entry[i].value[v].had == want->entry[i].value[v].had
				&& strcmp(got.entry[i].value[v].old,
					want->entry[i].value[v].old) == 0, msg);
		}
	}
}

#endif
