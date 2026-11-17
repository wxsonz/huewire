/* sys/record/record.c: what install changed, per app, so uninstall can put
** it back: a manifest and orig.<i> copies under XDG_STATE_HOME.
** sys/record/CONTRACT.md */
#define _POSIX_C_SOURCE 200809L

#include "record.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "../../core/text/text.h"
#include "../files/files.h"
#include "../paths/paths.h"
#include "record_internal.h"

#define RECORD_CHUNK 4096

/* 1 when app can be one folder name: not empty, no '/', not . or .. */
static bool	app_ok(const char *app)
{
	size_t	n;

	n = strnlen(app, NAME_MAX_LEN);
	return (n > 0 && n < NAME_MAX_LEN && strchr(app, '/') == NULL
		&& strcmp(app, ".") != 0 && strcmp(app, "..") != 0);
}

/* path = <XDG_STATE_HOME>/huewire/install[/<app>[/<name>]]; app NULL: the
** install folder alone. ERR_NOT_FOUND without a home. */
static t_err	record_path(const char *app, const char *name, t_text *path)
{
	t_err	err;

	err = paths_dir(XDG_STATE, path);
	if (err != ERR_OK)
		return (err);
	text_put(path, "/huewire/install");
	if (app != NULL)
		text_putf(path, "/%s", app);
	if (name != NULL)
		text_putf(path, "/%s", name);
	if (path->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

/* the file's bytes appended to out, at most cap of them; a missing file is
** *found false. More than cap bytes is ERR_BAD_INPUT. */
static t_err	file_slurp(const char *path, t_text *out, size_t cap,
			bool *found)
{
	char	chunk[RECORD_CHUNK];
	size_t	total;
	ssize_t	got;
	int		fd;

	*found = false;
	/* 1. open it; O_NONBLOCK so a pipe in the way can't hang us */
	fd = open(path, O_RDONLY | O_NONBLOCK);
	if (fd < 0 && (errno == ENOENT || errno == ENOTDIR))
		return (ERR_OK);
	if (fd < 0)
		return (ERR_IO);
	*found = true;
	got = 0;
	/* 2. a chunk at a time, until the end or one byte past the cap */
	total = 0;
	while (total <= cap)
	{
		got = read(fd, chunk, sizeof(chunk));
		if (got < 0 && errno == EINTR)
			continue;
		if (got <= 0)
			break ;
		total += (size_t)got;
		text_putn(out, chunk, (size_t)got);
	}
	close(fd);
	if (got < 0)
		return (ERR_IO);
	if (total > cap)
		return (ERR_BAD_INPUT);
	return (ERR_OK);
}

t_err	record_load(const char *app, t_record *out)
{
	char	pathbuf[PATH_MAX_LEN];
	char	buf[RECORD_MANIFEST_MAX + 1];
	t_text	path;
	t_text	data;
	bool	found;
	t_err	err;

	memset(out, 0, sizeof(*out));
	if (!app_ok(app))
		return (ERR_BAD_INPUT);
	/* 1. where the manifest is, and its bytes */
	path = text_init(pathbuf, sizeof(pathbuf));
	data = text_init(buf, sizeof(buf));
	err = record_path(app, "manifest", &path);
	if (err == ERR_OK)
		err = file_slurp(path.data, &data, RECORD_MANIFEST_MAX, &found);
	/* 2. no manifest: nothing recorded */
	if (err == ERR_OK && found)
		err = record_manifest_parse(data.data, data.len, out);
	/* 3. a refused manifest leaves nothing behind */
	if (err != ERR_OK)
		memset(out, 0, sizeof(*out));
	return (err);
}

t_err	record_save(const char *app, const t_record *r)
{
	char	pathbuf[PATH_MAX_LEN];
	char	databuf[RECORD_MANIFEST_MAX + 1];
	t_text	path;
	t_text	data;
	bool	changed;
	t_err	err;

	if (!app_ok(app))
		return (ERR_BAD_INPUT);
	/* 1. the manifest's text */
	data = text_init(databuf, sizeof(databuf));
	err = record_manifest_format(r, &data);
	if (err != ERR_OK)
		return (err);
	/* 2. where it goes, then written only if the bytes change */
	path = text_init(pathbuf, sizeof(pathbuf));
	err = record_path(app, "manifest", &path);
	if (err != ERR_OK)
		return (err);
	return (files_write(path.data, data.data, data.len, &changed));
}

t_err	record_keep(const char *app, uint32_t i, const char *data, size_t len)
{
	char	pathbuf[PATH_MAX_LEN];
	char	name[32];
	t_text	path;
	bool	changed;
	t_err	err;

	if (!app_ok(app) || i >= RECORD_ENTRIES_MAX)
		return (ERR_BAD_INPUT);
	if (len > RECORD_ORIG_MAX)
		return (ERR_NO_SPACE);
	path = text_init(pathbuf, sizeof(pathbuf));
	snprintf(name, sizeof(name), "orig.%u", i);
	err = record_path(app, name, &path);
	if (err != ERR_OK)
		return (err);
	if (len == 0)
		data = "";
	return (files_write(path.data, data, len, &changed));
}

t_err	record_original(const char *app, uint32_t i, t_text *out)
{
	char	pathbuf[PATH_MAX_LEN];
	char	name[32];
	t_text	path;
	size_t	start;
	bool	was_full;
	bool	found;
	t_err	err;

	if (!app_ok(app) || i >= RECORD_ENTRIES_MAX)
		return (ERR_BAD_INPUT);
	/* 1. where the copy is, and its bytes appended to out */
	path = text_init(pathbuf, sizeof(pathbuf));
	snprintf(name, sizeof(name), "orig.%u", i);
	err = record_path(app, name, &path);
	if (err != ERR_OK)
		return (err);
	start = out->len;
	was_full = out->full;
	err = file_slurp(path.data, out, RECORD_ORIG_MAX, &found);
	if (err == ERR_OK && !found)
		err = ERR_NOT_FOUND;
	if (err == ERR_OK && out->full && !was_full)
		err = ERR_NO_SPACE;
	/* 2. a refused read leaves out as it was */
	if (err != ERR_OK)
	{
		out->len = start;
		out->data[start] = '\0';
		out->full = was_full;
	}
	return (err);
}

/* every file in the folder removed, then the folder; a missing folder is
** fine. A link or a folder in the way is ERR_IO. */
static t_err	folder_remove(const char *path)
{
	struct dirent	*ent;
	DIR				*dir;
	int				fd;

	fd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
	if (fd < 0 && errno == ENOENT)
		return (ERR_OK);
	if (fd < 0)
		return (ERR_IO);
	dir = fdopendir(fd);
	if (dir == NULL)
	{
		close(fd);
		return (ERR_IO);
	}
	for (ent = readdir(dir); ent != NULL; ent = readdir(dir))
	{
		if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0)
			continue ;
		if (unlinkat(fd, ent->d_name, 0) != 0 && errno != ENOENT)
		{
			closedir(dir);
			return (ERR_IO);
		}
	}
	closedir(dir);
	if (rmdir(path) != 0 && errno != ENOENT)
		return (ERR_IO);
	return (ERR_OK);
}

t_err	record_drop(const char *app)
{
	char	pathbuf[PATH_MAX_LEN];
	t_text	path;
	t_err	err;

	if (!app_ok(app))
		return (ERR_BAD_INPUT);
	/* 1. the app's folder */
	path = text_init(pathbuf, sizeof(pathbuf));
	err = record_path(app, NULL, &path);
	if (err == ERR_OK)
		err = folder_remove(path.data);
	if (err != ERR_OK)
		return (err);
	/* 2. install/ too, when nothing is left in it */
	path = text_init(pathbuf, sizeof(pathbuf));
	err = record_path(NULL, NULL, &path);
	if (err == ERR_OK && rmdir(path.data) != 0 && errno != ENOENT
		&& errno != ENOTEMPTY && errno != EEXIST)
		err = ERR_IO;
	return (err);
}
