/* B2, B3: of a list with two xpui pages and one other page, only the two
** are talked to, in the list's order; other keys, non-string values and
** escapes in the list are read. The request is checked (7-bit length).
** sys/devtools/CONTRACT.md */
#include "devtools_test.h"

static int	serve(int conn, int index, void *arg)
{
	uint16_t	port;
	char		list[4096];

	port = *(uint16_t *)arg;
	if (index == 0)
	{
		snprintf(list, sizeof(list),
			"[\n {\"description\":\"\",\"id\":\"1\",\"type\":\"page\","
			"\"url\":\"spotify:app:xpui/index.html\",\"x\":{\"a\":[1,-2.5e3,"
			"true,false,null,\"s\\\"q\"],\"b\":{}},\"n\":-3,"
			"\"webSocketDebuggerUrl\":\"ws://127.0.0.1:%u/devtools/page/A\"},\n"
			" {\"type\":\"background_page\",\"url\":\"xpui\","
			"\"webSocketDebuggerUrl\":\"ws://127.0.0.1:%u/devtools/page/B\"},\n"
			" {\"type\":\"page\",\"url\":\"https://open.spotify.com/\","
			"\"webSocketDebuggerUrl\":\"ws://127.0.0.1:%u/devtools/page/C\"},\n"
			" {\"webSocketDebuggerUrl\":\"ws://localhost:%u/devtools/page/D\","
			"\"url\":\"http:\\/\\/x\\u0070ui\\/p\",\"type\":\"page\"},\n"
			" {\"type\":\"page\",\"url\":\"xpui\",\"webSocketDebuggerUrl\":null},\n"
			" {\"type\":\"page\",\"url\":\"xpui\"}, {\"type\":7,\"url\":\"xpui\"},\n"
			" {\"type\":\"page\",\"url\":5,\"webSocketDebuggerUrl\":\"ws://"
			"127.0.0.1:%u/devtools/page/E\"}, \"junk\", 7, [1,[2]], []\n]\n",
			(unsigned)port, (unsigned)port, (unsigned)port, (unsigned)port,
			(unsigned)port);
		return (ft_list(conn, port, "200 OK", list, strlen(list)));
	}
	if (ft_page(conn, index == 1 ? "/devtools/page/A" : "/devtools/page/D",
			"document.title", 7) != 0)
		return (-1);
	return (ft_ok(conn));
}

int	main(void)
{
	uint16_t	port;
	int			lfd;
	pid_t		pid;

	unsetenv("HUEWIRE_RECORD");
	lfd = ft_listen(&port);
	pid = ft_spawn(lfd, 3, serve, &port);
	ft_run_is("two xpui pages, one other", port, "document.title", 2);
	ft_reap(pid, "two xpui pages");
	return (hw_done());
}
