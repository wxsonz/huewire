/* tests/sys/devtools/devtools_test.h: a fake DevTools server for the
** sys/devtools tests (not a test). It listens on 127.0.0.1, port 0; a
** forked child accepts n connections and calls the test's handler on
** each; the parent waits for it. Nothing here touches Spotify (DESK-8). */
#ifndef DEVTOOLS_TEST_H
# define DEVTOOLS_TEST_H

# include "../../lib/hwtest.h"
# include "../../../sys/devtools/devtools.h"
# include <arpa/inet.h>
# include <errno.h>
# include <netinet/in.h>
# include <poll.h>
# include <signal.h>
# include <sys/socket.h>
# include <sys/wait.h>
# include <time.h>
# include <unistd.h>

# define FT_BIG 1048576
# define FT_EXTRA_MS 150
# define FT_CHILD_LIFE_S 30
# define FT_EXIT_EXTRA 3

/* the server's answer to connection number index (0 first); 0 = fine */
typedef int	(*t_ft_handler)(int conn, int index, void *arg);

static inline const char	*ft_err(t_err e)
{
	static const char	*names[] = {"ERR_OK", "not built (ERR_NOT_BUILT)",
		"ERR_BAD_INPUT", "ERR_NOT_FOUND", "ERR_NO_SPACE", "ERR_IO"};

	if ((unsigned)e < ERR_COUNT)
		return (names[e]);
	return ("unknown error");
}

static inline double	ft_now(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ((double)ts.tv_sec + (double)ts.tv_nsec / 1e9);
}

/* a listening socket on addr (host order), port *port (0: any, then the
** port is returned); -1 when it can't be bound */
static inline int	ft_listen_on(uint32_t addr, uint16_t *port)
{
	struct sockaddr_in	a;
	socklen_t			size;
	int					fd;

	fd = socket(AF_INET, SOCK_STREAM, 0);
	memset(&a, 0, sizeof(a));
	a.sin_family = AF_INET;
	a.sin_port = htons(*port);
	a.sin_addr.s_addr = htonl(addr);
	size = sizeof(a);
	if (fd < 0 || bind(fd, (struct sockaddr *)&a, sizeof(a)) != 0
		|| listen(fd, 16) != 0
		|| getsockname(fd, (struct sockaddr *)&a, &size) != 0)
	{
		if (fd >= 0)
			close(fd);
		return (-1);
	}
	*port = ntohs(a.sin_port);
	return (fd);
}

/* a listening socket on 127.0.0.1, any port; the port is returned */
static inline int	ft_listen(uint16_t *port)
{
	int	fd;

	*port = 0;
	fd = ft_listen_on(INADDR_LOOPBACK, port);
	if (fd < 0)
	{
		perror("ft_listen");
		exit(2);
	}
	return (fd);
}

/* a port nothing listens on */
static inline uint16_t	ft_dead_port(void)
{
	uint16_t	port;

	close(ft_listen(&port));
	return (port);
}

/* serves n connections with h, then waits FT_EXTRA_MS for one more: that
** is a connection nobody expected, and the exit code says so. The child
** ends by itself after FT_CHILD_LIFE_S. */
static inline pid_t	ft_spawn(int lfd, int n, t_ft_handler h, void *arg)
{
	pid_t			pid;
	int				i;
	int				conn;
	int				bad;
	struct pollfd	p;

	pid = fork();
	if (pid != 0)
	{
		close(lfd);
		return (pid);
	}
	alarm(FT_CHILD_LIFE_S);
	bad = 0;
	for (i = 0; i < n; i++)
	{
		conn = accept(lfd, NULL, NULL);
		if (conn < 0)
			_exit(2);
		if (h(conn, i, arg) != 0)
			bad = 1;
		close(conn);
	}
	p.fd = lfd;
	p.events = POLLIN;
	if (poll(&p, 1, FT_EXTRA_MS) > 0)
		bad = FT_EXIT_EXTRA;
	_exit(bad);
}

/* waits for the server; checks it served as the test expected */
static inline void	ft_reap(pid_t pid, const char *what)
{
	int		raw;
	char	msg[256];

	waitpid(pid, &raw, 0);
	snprintf(msg, sizeof(msg), "%s: the fake server's status is %d (1 = a "
		"request was not what B1-B3 say, 3 = an unexpected connection)",
		what, WIFEXITED(raw) ? WEXITSTATUS(raw) : -1);
	HW_CHECK(WIFEXITED(raw) && WEXITSTATUS(raw) == 0, msg);
}

/* ends a server that waits for ever (a hang test) */
static inline void	ft_kill(pid_t pid)
{
	kill(pid, SIGKILL);
	waitpid(pid, NULL, 0);
}

static inline int	ft_write(int fd, const void *buf, size_t len)
{
	const char	*p;
	ssize_t		n;

	p = buf;
	while (len > 0)
	{
		n = send(fd, p, len, MSG_NOSIGNAL);
		if (n < 0 && errno == EINTR)
			continue ;
		if (n <= 0)
			return (-1);
		p += n;
		len -= (size_t)n;
	}
	return (0);
}

static inline int	ft_read(int fd, void *buf, size_t len)
{
	char	*p;
	ssize_t	n;

	p = buf;
	while (len > 0)
	{
		n = recv(fd, p, len, 0);
		if (n < 0 && errno == EINTR)
			continue ;
		if (n <= 0)
			return (-1);
		p += n;
		len -= (size_t)n;
	}
	return (0);
}

/* the request head up to and with the blank line, NUL-terminated */
static inline int	ft_head(int conn, char *buf, size_t cap)
{
	size_t	len;

	len = 0;
	while (len + 1 < cap)
	{
		if (ft_read(conn, buf + len, 1) != 0)
			return (-1);
		len++;
		buf[len] = '\0';
		if (len >= 4 && strcmp(buf + len - 4, "\r\n\r\n") == 0)
			return (0);
	}
	return (-1);
}

/* the GET /json/list request of B2, checked, and the answer: status line
** (e.g. "200 OK") and body; closes by the caller's close */
static inline int	ft_list(int conn, uint16_t port, const char *status,
			const char *body, size_t len)
{
	char	head[2048];
	char	want[256];
	char	out[256];

	if (ft_head(conn, head, sizeof(head)) != 0)
		return (-1);
	snprintf(want, sizeof(want), "GET /json/list HTTP/1.1\r\n"
		"Host: 127.0.0.1:%u\r\n", (unsigned)port);
	if (strncmp(head, want, strlen(want)) != 0
		|| strstr(head, "\r\nConnection: close\r\n") == NULL)
	{
		fprintf(stderr, "fake: bad list request [%s]\n", head);
		return (-1);
	}
	snprintf(out, sizeof(out), "HTTP/1.1 %s\r\nContent-Type: application/"
		"json\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n",
		status, len);
	if (ft_write(conn, out, strlen(out)) != 0)
		return (-1);
	return (ft_write(conn, body, len));
}

/* the list answer for n xpui pages, with paths /p/0 to /p/<n-1> */
static inline int	ft_list_n(int conn, uint16_t port, int n)
{
	char	list[8192];
	int		i;
	size_t	len;

	len = (size_t)snprintf(list, sizeof(list), "[");
	for (i = 0; i < n; i++)
		len += (size_t)snprintf(list + len, sizeof(list) - len,
				"%s{\"type\":\"page\",\"url\":\"spotify:app:xpui\","
				"\"webSocketDebuggerUrl\":\"ws://127.0.0.1:%u/p/%d\"}",
				i ? "," : "", (unsigned)port, i);
	len += (size_t)snprintf(list + len, sizeof(list) - len, "]");
	return (ft_list(conn, port, "200 OK", list, len));
}

/* the path of page number k (k from 0) */
static inline const char	*ft_path(char *buf, int k)
{
	snprintf(buf, 32, "/p/%d", k);
	return (buf);
}

/* a WebSocket upgrade for path, checked (B3), answered 101 */
static inline int	ft_upgrade(int conn, const char *path)
{
	static const char	SWITCHING[] = "HTTP/1.1 101 Switching Protocols\r\n"
		"Upgrade: websocket\r\nConnection: Upgrade\r\n"
		"Sec-WebSocket-Accept: x\r\n\r\n";
	char				head[2048];
	char				want[256];
	const char			*key;

	if (ft_head(conn, head, sizeof(head)) != 0)
		return (-1);
	snprintf(want, sizeof(want), "GET %s HTTP/1.1\r\nHost: ", path);
	key = strstr(head, "\r\nSec-WebSocket-Key: ");
	if (strncmp(head, want, strlen(want)) != 0 || key == NULL
		|| strstr(head, "\r\nUpgrade: websocket\r\n") == NULL
		|| strstr(head, "\r\nSec-WebSocket-Version: 13\r\n") == NULL
		|| key[21 + 22] != '=' || key[21 + 23] != '=' || key[21 + 24] != '\r')
	{
		fprintf(stderr, "fake: bad upgrade [%s]\n", head);
		return (-1);
	}
	return (ft_write(conn, SWITCHING, strlen(SWITCHING)));
}

/* the client's frame: one masked FIN text frame. Its unmasked payload
** goes to buf (cap bytes, NUL-terminated), its 7-bit length field (the
** length itself, 126 or 127) to *form. */
static inline int	ft_request(int conn, char *buf, size_t cap, int *form)
{
	uint8_t		h[14];
	uint64_t	n;
	size_t		i;
	size_t		ext;

	if (ft_read(conn, h, 2) != 0 || h[0] != 0x81 || !(h[1] & 0x80))
		return (-1);
	*form = h[1] & 0x7f;
	n = (uint64_t)*form;
	ext = (*form == 126) ? 2 : (*form == 127 ? 8 : 0);
	if (ft_read(conn, h + 2, ext + 4) != 0)
		return (-1);
	if (ext > 0)
		n = 0;
	for (i = 0; i < ext; i++)
		n = (n << 8) | h[2 + i];
	if (n + 1 > cap || ft_read(conn, buf, (size_t)n) != 0)
		return (-1);
	for (i = 0; i < n; i++)
		buf[i] = (char)((uint8_t)buf[i] ^ h[2 + ext + i % 4]);
	buf[n] = '\0';
	return (0);
}

/* the request B3 says for expr (a plain string: no escapes) */
static inline void	ft_want(char *buf, size_t cap, const char *expr)
{
	snprintf(buf, cap, "{\"id\":1,\"method\":\"Runtime.evaluate\","
		"\"params\":{\"expression\":\"%s\"}}", expr);
}

/* one server frame (not masked). form 0 gives the shortest length field;
** 16 or 64 force that one. fin 0 starts a fragmented message. */
static inline int	ft_frame(int conn, int opcode, int fin, int form,
			const char *data, size_t len)
{
	uint8_t	h[10];
	size_t	n;
	size_t	i;

	h[0] = (uint8_t)((fin ? 0x80 : 0) | opcode);
	n = 2;
	if (form == 0)
		form = (len < 126) ? 7 : (len < 65536 ? 16 : 64);
	if (form == 7)
		h[1] = (uint8_t)len;
	else if (form == 16)
	{
		h[1] = 126;
		h[2] = (uint8_t)(len >> 8);
		h[3] = (uint8_t)len;
		n = 4;
	}
	else
	{
		h[1] = 127;
		for (i = 0; i < 8; i++)
			h[2 + i] = (uint8_t)((uint64_t)len >> (56 - 8 * i));
		n = 10;
	}
	if (ft_write(conn, h, n) != 0)
		return (-1);
	return (ft_write(conn, data, len));
}

static inline int	ft_text(int conn, const char *json)
{
	return (ft_frame(conn, 1, 1, 0, json, strlen(json)));
}

/* the reply of a page that took the colours */
static inline int	ft_ok(int conn)
{
	return (ft_text(conn, "{\"id\":1,\"result\":{\"result\":"
			"{\"type\":\"string\",\"value\":\"ok\"}}}"));
}

/* the start of a page exchange: the upgrade, then the request, checked
** against expr and the length field the client must use (7, 126 or 127) */
static inline int	ft_page(int conn, const char *path, const char *expr,
			int want_form)
{
	char	got[FT_BIG / 8];
	char	want[FT_BIG / 8];
	int		form;

	if (ft_upgrade(conn, path) != 0
		|| ft_request(conn, got, sizeof(got), &form) != 0)
		return (-1);
	if (form != want_form && !(want_form == 7 && form < 126))
	{
		fprintf(stderr, "fake: length field %d, want %d\n", form, want_form);
		return (-1);
	}
	ft_want(want, sizeof(want), expr);
	if (strcmp(got, want) != 0)
	{
		fprintf(stderr, "fake: request [%.200s], want [%.200s]\n", got, want);
		return (-1);
	}
	return (0);
}

/* waits until the client closes: a server that never answers */
static inline void	ft_until_closed(int conn)
{
	char	c;

	while (recv(conn, &c, 1, 0) > 0)
		;
}

/* the file's bytes into buf (NUL-terminated); "" when there is none */
static inline void	ft_slurp(const char *path, char *buf, size_t cap)
{
	FILE	*f;
	size_t	n;

	buf[0] = '\0';
	f = fopen(path, "rb");
	if (f == NULL)
		return ;
	n = fread(buf, 1, cap - 1, f);
	buf[n] = '\0';
	fclose(f);
}

/* devtools_evaluate with the result and the count checked */
static inline void	ft_run_is(const char *what, uint16_t port,
			const char *expr, uint32_t want)
{
	uint32_t	ok;
	t_err		err;
	char		msg[256];

	ok = 99;
	err = devtools_evaluate(port, "xpui", expr, &ok);
	snprintf(msg, sizeof(msg), "%s: %s, ok_pages %u; want ERR_OK, %u", what,
		ft_err(err), (unsigned)ok, (unsigned)want);
	HW_CHECK(err == ERR_OK && ok == want, msg);
}

#endif
