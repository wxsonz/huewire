/* tests/sys/de_kde/de_kde_test.h: shared helpers for sys/de_kde tests.
** sys/de_kde/CONTRACT.md */
#ifndef DE_KDE_TEST_H
# define DE_KDE_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/kde/kde.h"
# include "../../../core/panelsvg/panelsvg.h"
# include "../../../core/text/text.h"
# include "../../../sys/de_kde/de_kde.h"
# include "../../../sys/exec/exec.h"
# include <errno.h>
# include <zlib.h>

# define DK_PATH_LEN 1024

static inline const char	*dk_err(t_err e)
{
	static const char	*names[] = {"ERR_OK", "not built (ERR_NOT_BUILT)",
		"ERR_BAD_INPUT", "ERR_NOT_FOUND", "ERR_NO_SPACE", "ERR_IO"};

	if ((unsigned)e < ERR_COUNT)
		return (names[e]);
	return ("unknown error");
}

static inline void	dk_mkdir_p(const char *path)
{
	char	tmp[DK_PATH_LEN];
	size_t	i;
	size_t	len;

	len = strlen(path);
	if (len >= sizeof(tmp))
		exit(2);
	memcpy(tmp, path, len + 1);
	for (i = 1; i <= len; i++)
	{
		if (tmp[i] == '/' || tmp[i] == '\0')
		{
			char	saved;

			saved = tmp[i];
			tmp[i] = '\0';
			if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
			{
				perror(tmp);
				exit(2);
			}
			tmp[i] = saved;
		}
	}
}

static inline void	dk_write_bytes(const char *path, const void *data,
			size_t len, mode_t mode)
{
	FILE	*f;

	f = fopen(path, "wb");
	if (f == NULL || (len > 0 && fwrite(data, 1, len, f) != len)
		|| fclose(f) != 0)
	{
		perror(path);
		exit(2);
	}
	chmod(path, mode);
}

static inline size_t	dk_read_file(const char *path, char *buf, size_t cap)
{
	FILE	*f;
	size_t	n;

	f = fopen(path, "rb");
	if (f == NULL)
	{
		buf[0] = '\0';
		return (0);
	}
	n = fread(buf, 1, cap - 1, f);
	buf[n] = '\0';
	fclose(f);
	return (n);
}

static inline size_t	dk_gzip(const char *raw, size_t raw_len, char *out,
			size_t cap)
{
	z_stream	zs;
	int			r;

	memset(&zs, 0, sizeof(zs));
	r = deflateInit2(&zs, 6, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY);
	if (r != Z_OK)
		return (0);
	zs.next_in = (Bytef *)(uintptr_t)raw;
	zs.avail_in = (uInt)raw_len;
	zs.next_out = (Bytef *)out;
	zs.avail_out = (uInt)cap;
	r = deflate(&zs, Z_FINISH);
	deflateEnd(&zs);
	return (r == Z_STREAM_END ? (size_t)zs.total_out : 0);
}

#endif
