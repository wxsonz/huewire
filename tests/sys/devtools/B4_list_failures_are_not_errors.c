/* B4: a reset connection, a reply that isn't HTTP 200, a body over
** 256 KiB, a body that isn't JSON (or isn't an array, or is cut short, or breaks
** after a good page):
** ERR_OK and ok_pages 0, with no connection to any page.
** sys/devtools/CONTRACT.md */
#include "devtools_test.h"

#define BIG_BODY 300000
#define CASES 8

typedef struct s_case
{
	int			which;
	uint16_t	port;
}	t_case;

static int	serve(int conn, int index, void *arg)
{
	t_case			*c;
	struct linger	l;
	char			*big;
	char			junk[512];

	(void)index;
	c = arg;
	if (c->which == 0)
	{
		l.l_onoff = 1;
		l.l_linger = 0;
		setsockopt(conn, SOL_SOCKET, SO_LINGER, &l, sizeof(l));
	}
	else if (c->which == 1)
		(void)ft_list(conn, c->port, "404 Not Found", "[]", 2);
	else if (c->which == 2)
		(void)ft_list(conn, c->port, "200 OK", "not json", 8);
	else if (c->which == 3)
		(void)ft_list(conn, c->port, "200 OK", "{\"a\":1}", 7);
	else if (c->which == 4)
		(void)ft_list(conn, c->port, "200 OK", "[{\"type\":\"page\"", 15);
	else if (c->which == 5)
	{
		big = malloc(BIG_BODY);
		memset(big, 'a', BIG_BODY);
		memcpy(big, "[\"", 2);
		memcpy(big + BIG_BODY - 2, "\"]", 2);
		(void)ft_list(conn, c->port, "200 OK", big, BIG_BODY);
		free(big);
	}
	else if (c->which == 6)
	{
		snprintf(junk, sizeof(junk), "[{\"type\":\"page\",\"url\":\"xpui\","
			"\"webSocketDebuggerUrl\":\"ws://127.0.0.1:%u/p/0\"}, {]",
			(unsigned)c->port);
		(void)ft_list(conn, c->port, "200 OK", junk, strlen(junk));
	}
	else
	{
		snprintf(junk, sizeof(junk), "garbage\r\n\r\n[]");
		(void)ft_write(conn, junk, strlen(junk));
	}
	return (0);
}

int	main(void)
{
	t_case	c;
	pid_t	pid;
	char	what[64];
	int		lfd;

	unsetenv("HUEWIRE_RECORD");
	for (c.which = 0; c.which < CASES; c.which++)
	{
		lfd = ft_listen(&c.port);
		pid = ft_spawn(lfd, 1, serve, &c);
		snprintf(what, sizeof(what), "list failure %d", c.which);
		ft_run_is(what, c.port, "1", 0);
		ft_reap(pid, what);
	}
	return (hw_done());
}
