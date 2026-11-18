/* B2, B4: a list reply with Content-Length (the name as Chromium writes it,
** no space after the colon) from a server that then keeps the socket open:
** the page is counted in well under the 1 s limit. A Content-Length over
** the body cap, the socket kept open: no pages, also well under 1 s.
** sys/devtools/CONTRACT.md */
#include "devtools_test.h"

#define HUGE_LEN 300000

typedef struct s_case
{
	uint16_t	port;
	size_t		length;	/* 0: the list's own length */
}	t_case;

/* connection 0: the list, then the socket stays open until the client
** closes; connection 1: the page */
static int	serve(int conn, int index, void *arg)
{
	t_case	*c;
	char	head[2048];
	char	list[512];
	char	out[1024];

	c = arg;
	if (index == 1)
	{
		if (ft_page(conn, "/p/0", "1", 7) != 0)
			return (-1);
		return (ft_ok(conn));
	}
	if (ft_head(conn, head, sizeof(head)) != 0)
		return (-1);
	snprintf(list, sizeof(list), "[{\"type\":\"page\",\"url\":\"xpui\","
		"\"webSocketDebuggerUrl\":\"ws://127.0.0.1:%u/p/0\"}]",
		(unsigned)c->port);
	snprintf(out, sizeof(out), "HTTP/1.1 200 OK\r\nContent-Type:application/"
		"json\r\ncontent-length:%zu\r\n\r\n%s",
		c->length != 0 ? c->length : strlen(list), list);
	if (ft_write(conn, out, strlen(out)) != 0)
		return (-1);
	ft_until_closed(conn);
	return (0);
}

static void	timed(const char *what, t_case *c, int conns, uint32_t want)
{
	pid_t	pid;
	double	t0;
	double	took;
	char	msg[128];

	pid = ft_spawn(ft_listen(&c->port), conns, serve, c);
	t0 = ft_now();
	ft_run_is(what, c->port, "1", want);
	took = ft_now() - t0;
	snprintf(msg, sizeof(msg), "%s: took %.2f s, want under 0.5", what, took);
	HW_CHECK(took < 0.5, msg);
	ft_reap(pid, what);
}

int	main(void)
{
	t_case	c;

	unsetenv("HUEWIRE_RECORD");
	c.length = 0;
	timed("a list kept open", &c, 2, 1);
	c.length = HUGE_LEN;
	timed("a Content-Length over the cap, kept open", &c, 1, 0);
	return (hw_done());
}
