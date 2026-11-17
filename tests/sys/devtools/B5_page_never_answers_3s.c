/* B5: a page that takes the request and never answers costs 3 s; the
** next page is still tried and counted. sys/devtools/CONTRACT.md */
#include "devtools_test.h"

static int	serve(int conn, int index, void *arg)
{
	uint16_t	port;
	char		path[32];

	port = *(uint16_t *)arg;
	if (index == 0)
		return (ft_list_n(conn, port, 2));
	if (ft_page(conn, ft_path(path, index - 1), "1", 7) != 0)
		return (-1);
	if (index == 1)
	{
		ft_until_closed(conn);
		return (0);
	}
	return (ft_ok(conn));
}

int	main(void)
{
	uint16_t	port;
	pid_t		pid;
	double		t0;
	double		took;
	char		msg[128];

	unsetenv("HUEWIRE_RECORD");
	pid = ft_spawn(ft_listen(&port), 3, serve, &port);
	t0 = ft_now();
	ft_run_is("one page silent, one answering", port, "1", 1);
	took = ft_now() - t0;
	snprintf(msg, sizeof(msg), "took %.2f s, want 2.9 to 4.0", took);
	HW_CHECK(took >= 2.9 && took < 4.0, msg);
	ft_reap(pid, "silent page");
	return (hw_done());
}
