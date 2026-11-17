/* B3: a request of 126 to 65535 bytes goes out with the 16-bit length
** field; frames of the 16-bit form (a 300-byte event, and a small reply
** sent in that form) are read. sys/devtools/CONTRACT.md */
#include "devtools_test.h"

static int	serve(int conn, int index, void *arg)
{
	uint16_t	port;
	char		expr[201];
	char		event[400];
	const char	*ok;

	port = *(uint16_t *)arg;
	memset(expr, 'x', 200);
	expr[200] = '\0';
	/* an event of 300 bytes: {"method":"e","params":{"p":"zz...z"}} */
	memset(event, 'z', sizeof(event));
	memcpy(event, "{\"method\":\"e\",\"params\":{\"p\":\"", 29);
	memcpy(event + 297, "\"}}", 3);
	ok = "{\"id\":1,\"result\":{\"result\":{\"value\":\"ok\"}}}";
	if (index == 0)
		return (ft_list_n(conn, port, 1));
	if (ft_page(conn, "/p/0", expr, 126) != 0
		|| ft_frame(conn, 1, 1, 0, event, 300) != 0)
		return (-1);
	return (ft_frame(conn, 1, 1, 16, ok, strlen(ok)));
}

int	main(void)
{
	uint16_t	port;
	pid_t		pid;
	char		expr[201];

	unsetenv("HUEWIRE_RECORD");
	memset(expr, 'x', 200);
	expr[200] = '\0';
	pid = ft_spawn(ft_listen(&port), 2, serve, &port);
	ft_run_is("200-byte expr, 16-bit frames", port, expr, 1);
	ft_reap(pid, "16-bit frames");
	return (hw_done());
}
