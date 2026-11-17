/* B2: of twenty matching pages, the first sixteen are talked to.
** sys/devtools/CONTRACT.md */
#include "devtools_test.h"

static int	serve(int conn, int index, void *arg)
{
	uint16_t	port;
	char		path[32];

	port = *(uint16_t *)arg;
	if (index == 0)
		return (ft_list_n(conn, port, 20));
	if (ft_page(conn, ft_path(path, index - 1), "1", 7) != 0)
		return (-1);
	return (ft_ok(conn));
}

int	main(void)
{
	uint16_t	port;
	pid_t		pid;

	unsetenv("HUEWIRE_RECORD");
	pid = ft_spawn(ft_listen(&port), 17, serve, &port);
	ft_run_is("twenty pages", port, "1", 16);
	ft_reap(pid, "sixteen pages");
	return (hw_done());
}
