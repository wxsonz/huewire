/* B3, B4: a page that is refused (no 101), closes, sends a fragmented
** message, sends a frame over 1 MiB, or sends bad JSON, ends with no
** count; the next page is still tried. sys/devtools/CONTRACT.md */
#include "devtools_test.h"

#define OK_REPLY "{\"id\":1,\"result\":{\"result\":{\"value\":\"ok\"}}}"

static int	serve(int conn, int index, void *arg)
{
	uint16_t	port;
	char		path[32];
	char		head[2048];
	uint8_t		big[10];
	int			k;

	port = *(uint16_t *)arg;
	if (index == 0)
		return (ft_list_n(conn, port, 6));
	k = index - 1;
	if (k == 0)
		return (ft_head(conn, head, sizeof(head)) != 0
			|| ft_write(conn, "HTTP/1.1 404 Not Found\r\n\r\n", 26) != 0);
	if (ft_page(conn, ft_path(path, k), "1", 7) != 0)
		return (-1);
	if (k == 1)
		return (ft_frame(conn, 8, 1, 0, "", 0));
	if (k == 2)
		return (ft_frame(conn, 1, 0, 0, OK_REPLY, strlen(OK_REPLY)));
	if (k == 3)
	{
		memset(big, 0, sizeof(big));
		big[0] = 0x81;
		big[1] = 127;
		big[7] = 0x10;
		big[8] = 0;
		big[9] = 1;
		return (ft_write(conn, big, 10) != 0);
	}
	if (k == 4)
		return (ft_text(conn, "{\"id\":1,\"result\":") != 0);
	return (ft_text(conn, OK_REPLY));
}

int	main(void)
{
	uint16_t	port;
	pid_t		pid;

	unsetenv("HUEWIRE_RECORD");
	pid = ft_spawn(ft_listen(&port), 7, serve, &port);
	ft_run_is("5 pages that fail, a sixth that works", port, "1", 1);
	ft_reap(pid, "failing pages");
	return (hw_done());
}
