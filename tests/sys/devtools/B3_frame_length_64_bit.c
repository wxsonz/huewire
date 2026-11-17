/* B3: a request over 65535 bytes goes out with the 64-bit length field;
** a 70000-byte event and a reply, both in the 64-bit form, are read.
** sys/devtools/CONTRACT.md */
#include "devtools_test.h"

#define EXPR_LEN 70000

static int	serve(int conn, int index, void *arg)
{
	uint16_t	port;
	char		*expr;
	char		*event;
	int			bad;
	const char	*ok;

	port = *(uint16_t *)arg;
	if (index == 0)
		return (ft_list_n(conn, port, 1));
	expr = malloc(EXPR_LEN + 1);
	event = malloc(EXPR_LEN);
	memset(expr, 'x', EXPR_LEN);
	expr[EXPR_LEN] = '\0';
	memset(event, 'z', EXPR_LEN);
	memcpy(event, "{\"method\":\"e\",\"params\":{\"p\":\"", 29);
	memcpy(event + EXPR_LEN - 3, "\"}}", 3);
	ok = "{\"id\":1,\"result\":{\"result\":{\"value\":\"ok\"}}}";
	bad = ft_page(conn, "/p/0", expr, 127) != 0
		|| ft_frame(conn, 1, 1, 64, event, EXPR_LEN) != 0
		|| ft_frame(conn, 1, 1, 64, ok, strlen(ok)) != 0;
	free(expr);
	free(event);
	return (bad ? -1 : 0);
}

int	main(void)
{
	uint16_t	port;
	pid_t		pid;
	char		*expr;

	unsetenv("HUEWIRE_RECORD");
	expr = malloc(EXPR_LEN + 1);
	memset(expr, 'x', EXPR_LEN);
	expr[EXPR_LEN] = '\0';
	pid = ft_spawn(ft_listen(&port), 2, serve, &port);
	ft_run_is("70000-byte expr, 64-bit frames", port, expr, 1);
	ft_reap(pid, "64-bit frames");
	free(expr);
	return (hw_done());
}
