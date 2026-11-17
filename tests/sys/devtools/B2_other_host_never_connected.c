/* B2: a page whose webSocketDebuggerUrl has another host or port (or a
** path with a space) is skipped and never connected to; localhost is
** reached at 127.0.0.1. Fakes on 127.0.0.2 and on another port see no
** connection. sys/devtools/CONTRACT.md */
#include "devtools_test.h"

/* the port of the real server, and of another one nobody may reach */
typedef struct s_ports
{
	uint16_t	port;
	uint16_t	other;
}	t_ports;

static int	serve(int conn, int index, void *arg)
{
	uint16_t	port;
	uint16_t	other;
	char		list[2048];

	port = ((t_ports *)arg)->port;
	other = ((t_ports *)arg)->other;
	if (index == 0)
	{
		snprintf(list, sizeof(list), "["
			"{\"type\":\"page\",\"url\":\"xpui\",\"webSocketDebuggerUrl\":"
			"\"ws://127.0.0.2:%u/p/1\"},"
			"{\"type\":\"page\",\"url\":\"xpui\",\"webSocketDebuggerUrl\":"
			"\"ws://example.invalid:%u/p/2\"},"
			"{\"type\":\"page\",\"url\":\"xpui\",\"webSocketDebuggerUrl\":"
			"\"ws://127.0.0.1:%u/p/3\"},"
			"{\"type\":\"page\",\"url\":\"xpui\",\"webSocketDebuggerUrl\":"
			"\"ws://127.0.0.1:%u0/p/4\"},"
			"{\"type\":\"page\",\"url\":\"xpui\",\"webSocketDebuggerUrl\":"
			"\"ws://127.0.0.1:%u/p /5\"},"
			"{\"type\":\"page\",\"url\":\"xpui\",\"webSocketDebuggerUrl\":"
			"\"wss://127.0.0.1:%u/p/6\"},"
			"{\"type\":\"page\",\"url\":\"xpui\",\"webSocketDebuggerUrl\":"
			"\"ws://localhost:%u/p/7\"}]", (unsigned)port,
			(unsigned)port, (unsigned)other,
			(unsigned)port, (unsigned)port, (unsigned)port, (unsigned)port);
		return (ft_list(conn, port, "200 OK", list, strlen(list)));
	}
	if (ft_page(conn, "/p/7", "1", 7) != 0)
		return (-1);
	return (ft_ok(conn));
}

int	main(void)
{
	t_ports		p;
	uint16_t	same;
	int			lfd[3];
	pid_t		pid[3];

	unsetenv("HUEWIRE_RECORD");
	/* the real server; the same port on 127.0.0.2; another port */
	lfd[0] = ft_listen(&p.port);
	same = p.port;
	lfd[1] = ft_listen_on(0x7f000002, &same);
	if (lfd[1] < 0)
		hw_skip("127.0.0.2 can't be bound");
	lfd[2] = ft_listen(&p.other);
	pid[0] = ft_spawn(lfd[0], 2, serve, &p);
	pid[1] = ft_spawn(lfd[1], 0, NULL, NULL);
	pid[2] = ft_spawn(lfd[2], 0, NULL, NULL);
	ft_run_is("seven pages, one reachable", p.port, "1", 1);
	ft_reap(pid[0], "the real server");
	ft_reap(pid[1], "127.0.0.2");
	ft_reap(pid[2], "the other port");
	return (hw_done());
}
