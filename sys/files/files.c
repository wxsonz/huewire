/* sys/files/files.c: atomic writes of generated files, only on change.
** sys/files/CONTRACT.md */
# define _POSIX_C_SOURCE 200809L

#include "files.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define FILES_CHUNK 4096

/* whether path (a link is followed) is a regular file holding exactly the
** len bytes of data: files_write (B1) and files_same (B6) both ask this.
** A missing file, a folder, any other non-FIFO non-regular file, or other
** bytes are *same false with ERR_OK; a FIFO is ERR_BAD_INPUT; a file that
** can't be read is ERR_IO. Nothing is written. */
static t_err	path_compare(const char *path, const char *data, size_t len,
			bool *same)
{
	struct stat	st;
	int			fd;

	*same = false;
	/* 1. stat first so we never open a non-regular file (a FIFO would
	** block without O_NONBLOCK); a FIFO is refused */
	if (stat(path, &st) != 0)
	{
		if (errno == ENOENT || errno == ENOTDIR || errno == ELOOP)
			return (ERR_OK);
		return (ERR_IO);
	}
	if (S_ISFIFO(st.st_mode))
		return (ERR_BAD_INPUT);
	if (!S_ISREG(st.st_mode))
		return (ERR_OK);
	/* 2. open O_NONBLOCK and fstat in case path changed since stat */
	fd = open(path, O_RDONLY | O_NONBLOCK);
	if (fd < 0)
	{
		if (errno == ENOENT || errno == ENOTDIR || errno == ELOOP)
			return (ERR_OK);
		return (ERR_IO);
	}
	if (fstat(fd, &st) != 0)
	{
		close(fd);
		return (ERR_IO);
	}
	if (S_ISFIFO(st.st_mode))
	{
		close(fd);
		return (ERR_BAD_INPUT);
	}
	*same = S_ISREG(st.st_mode) && (size_t)st.st_size == len;
	/* 3. compare a chunk at a time */
	char	buf[FILES_CHUNK];
	size_t	done;

	done = 0;
	while (*same && done < len)
	{
		size_t	want;
		ssize_t	got;

		want = len - done;
		if (want > FILES_CHUNK)
			want = FILES_CHUNK;
		got = read(fd, buf, want);
		if (got < 0 && errno == EINTR)
			continue;
		if (got < 0)
		{
			close(fd);
			*same = false;
			return (ERR_IO);
		}
		/* 0: the file got shorter since fstat */
		*same = got > 0 && memcmp(buf, data + done, (size_t)got) == 0;
		done += (size_t)got;
	}
	close(fd);
	return (ERR_OK);
}

/* 1 when all len bytes went into fd */
static bool	write_all(int fd, const char *data, size_t len)
{
	size_t	done;
	ssize_t	put;

	done = 0;
	while (done < len)
	{
		put = write(fd, data + done, len - done);
		if (put < 0 && errno == EINTR)
			continue;
		if (put <= 0)
			return (false);
		done += (size_t)put;
	}
	return (true);
}

t_err	files_write(const char *path, const char *data, size_t len,
			bool *changed)
{
	char		tmp[PATH_MAX_LEN];
	size_t		dirlen;
	bool		existing;
	bool		same;
	mode_t		mode;
	int			fd;

	*changed = false;
	/* 1. only an absolute path names one file, whatever the cwd is */
	if (path[0] != '/' || strlen(path) >= PATH_MAX_LEN)
		return (ERR_BAD_INPUT);
	/* 2. path already holds exactly data: nothing is written (B1); a FIFO
	** is refused; a file that can't be read is replaced */
	t_err		err;

	err = path_compare(path, data, len, &same);
	if (err == ERR_BAD_INPUT)
		return (ERR_BAD_INPUT);
	if (err == ERR_OK && same)
		return (ERR_OK);
	/* 3. the temporary file (.<name>.huewire-tmp) goes beside path */
	int		n;

	dirlen = (size_t)(strrchr(path, '/') - path) + 1;
	n = snprintf(tmp, sizeof(tmp), "%.*s.%s.huewire-tmp", (int)dirlen,
			path, path + dirlen);
	if (n < 0 || (size_t)n >= sizeof(tmp))
		return (ERR_BAD_INPUT);
	/* 4. make each missing parent folder, mode 0755 under the umask (B3) */
	char	prefix[PATH_MAX_LEN];
	size_t	i;

	for (i = 1; i < dirlen; i++)
	{
		if (path[i] == '/')
		{
			memcpy(prefix, path, i);
			prefix[i] = '\0';
			if (mkdir(prefix, 0755) != 0 && errno != EEXIST)
				return (ERR_IO);
		}
	}
	/* 5. an existing regular file keeps its mode (B3); a new file, or a
	** link that gets replaced (B4), is made 0644 under the umask */
	struct stat	st;

	existing = lstat(path, &st) == 0 && S_ISREG(st.st_mode);
	mode = 0644;
	if (existing)
		mode = st.st_mode & 07777;
	/* 6. create the temporary file; a stale one from a crash goes first */
	unlink(tmp);
	fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0644);
	if (fd < 0)
		return (ERR_IO);
	/* 7. write it, give it the mode, sync it, rename it over path (B2) */
	bool	ok;

	ok = write_all(fd, data, len);
	if (ok && existing)
		ok = fchmod(fd, mode) == 0;
	if (ok)
		ok = fsync(fd) == 0;
	if (close(fd) != 0)
		ok = false;
	if (ok)
		ok = rename(tmp, path) == 0;
	if (ok)
	{
		*changed = true;
		return (ERR_OK);
	}
	/* 8. a failed write or rename leaves no temporary file (B5) */
	unlink(tmp);
	return (ERR_IO);
}

t_err	files_same(const char *path, const char *data, size_t len,
			bool *same)
{
	*same = false;
	/* 1. only an absolute path within PATH_MAX_LEN names one file */
	if (path[0] != '/' || strlen(path) >= PATH_MAX_LEN)
		return (ERR_BAD_INPUT);
	/* 2. the one comparison files_write uses too (B6) */
	return (path_compare(path, data, len, same));
}
