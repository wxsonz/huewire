/* sys/devtools/devtools_net.c: blocking-looking socket calls on 127.0.0.1
** that stop at a deadline. sys/devtools/CONTRACT.md B4, B5 */
#define _GNU_SOURCE
#include "devtools_internal.h"
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

int64_t	devtools_now_ms(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ((int64_t)ts.tv_sec * 1000 + (int64_t)ts.tv_nsec / 1000000);
}

/* waits until fd has events; false at the deadline or on a poll error */
static bool	wait_for(int fd, short events, int64_t deadline_ms)
{
	struct pollfd	pfd;
	int64_t			left;
	int				rc;

	pfd.fd = fd;
	pfd.events = events;
	pfd.revents = 0;
	left = deadline_ms - devtools_now_ms();
	if (left <= 0)
		return (false);
	rc = poll(&pfd, 1, (int)left);
	if (rc < 0 && errno == EINTR)
		return (true);
	return (rc > 0);
}

/* a connected non-blocking socket to 127.0.0.1:port, or -1 */
int	devtools_net_open(uint16_t port, int64_t deadline_ms)
{
	int					fd;
	struct sockaddr_in	addr;
	int					err;
	socklen_t			size;

	/* 1. the socket, and the address: only ever the loopback */
	fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
	if (fd < 0)
		return (-1);
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	/* 2. connect: done now, or wait for the answer */
	if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) == 0)
		return (fd);
	if (errno != EINPROGRESS && errno != EINTR)
	{
		close(fd);
		return (-1);
	}
	err = 0;
	size = sizeof(err);
	if (!wait_for(fd, POLLOUT, deadline_ms)
		|| getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &size) != 0
		|| err != 0)
	{
		close(fd);
		return (-1);
	}
	return (fd);
}

bool	devtools_net_send(int fd, const char *buf, size_t len,
			int64_t deadline_ms)
{
	size_t	done;
	ssize_t	n;

	done = 0;
	while (done < len)
	{
		n = send(fd, buf + done, len - done, MSG_NOSIGNAL);
		if (n >= 0)
			done += (size_t)n;
		else if (errno == EAGAIN || errno == EWOULDBLOCK)
		{
			if (!wait_for(fd, POLLOUT, deadline_ms))
				return (false);
		}
		else if (errno != EINTR)
			return (false);
	}
	return (true);
}

/* one recv that waits for data: bytes, 0 at the peer's close, -1 at the
** deadline or on an error */
static ssize_t	read_some(int fd, char *buf, size_t len, int64_t deadline_ms)
{
	ssize_t	n;

	while (1)
	{
		n = recv(fd, buf, len, 0);
		if (n >= 0)
			return (n);
		if (errno == EAGAIN || errno == EWOULDBLOCK)
		{
			if (!wait_for(fd, POLLIN, deadline_ms))
				return (-1);
		}
		else if (errno != EINTR)
			return (-1);
	}
}

bool	devtools_net_read(int fd, char *buf, size_t len, int64_t deadline_ms)
{
	size_t	done;
	ssize_t	n;

	done = 0;
	while (done < len)
	{
		n = read_some(fd, buf + done, len - done, deadline_ms);
		if (n <= 0)
			return (false);
		done += (size_t)n;
	}
	return (true);
}

/* where the head ends (after its blank line) in data[0..len), or 0; from
** is where the last search stopped */
static size_t	head_end(const char *data, size_t len, size_t from)
{
	size_t	i;

	for (i = from; i + 4 <= len; i++)
		if (memcmp(data + i, "\r\n\r\n", 4) == 0)
			return (i + 4);
	return (0);
}

/* the Content-Length of a head of head_len bytes (name in any case, with
** or without a space after the colon); false when there is none or it is
** not a number */
static bool	head_length(const char *head, size_t head_len, size_t *length)
{
	const char	*line;
	const char	*end;
	size_t		n;
	int			digits;

	end = head + head_len;
	line = memchr(head, '\n', head_len);
	while (line != NULL && line + 1 < end)
	{
		line++;
		if (strncasecmp(line, "content-length:", 15) == 0)
		{
			line += 15;
			while (*line == ' ' || *line == '\t')
				line++;
			n = 0;
			for (digits = 0; *line >= '0' && *line <= '9' && digits < 12;
				digits++)
				n = n * 10 + (size_t)(*line++ - '0');
			*length = n;
			return (digits > 0 && (*line == '\r' || *line == ' '));
		}
		line = memchr(line, '\n', (size_t)(end - line));
	}
	return (false);
}

bool	devtools_net_read_all(int fd, t_text *buf, int64_t deadline_ms)
{
	char	extra;
	ssize_t	n;
	size_t	head;
	size_t	total;
	size_t	from;
	size_t	body = 0;

	/* 1. fill the buffer until the peer closes or the body is all there */
	buf->len = 0;
	n = 1;
	head = 0;
	total = 0;
	while (n > 0 && buf->len + 1 < buf->cap)
	{
		from = buf->len > 3 ? buf->len - 3 : 0;
		n = read_some(fd, buf->data + buf->len, buf->cap - 1 - buf->len,
				deadline_ms);
		if (n <= 0)
			break ;
		buf->len += (size_t)n;
		if (head == 0)
		{
			head = head_end(buf->data, buf->len, from);
			if (head != 0 && head_length(buf->data, head, &body))
				total = head + body;
		}
		if (total != 0 && total + 1 > buf->cap)
			n = -1;
		else if (total != 0 && buf->len >= total)
		{
			buf->len = total;
			buf->data[buf->len] = '\0';
			return (true);
		}
	}
	buf->data[buf->len] = '\0';
	if (n < 0)
		return (false);
	if (n == 0)
		return (true);
	/* 2. full: only a closed peer is within the cap */
	return (read_some(fd, &extra, 1, deadline_ms) == 0);
}
