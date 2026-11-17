/* B5: a server that accepts and never answers costs at most 1 s for the
** list: ERR_OK, 0, back in under 1.5 s. sys/devtools/CONTRACT.md */
#include "devtools_test.h"

static int	serve(int conn, int index, void *arg)
{
	(void)index;
	(void)arg;
	ft_until_closed(conn);
	return (0);
}

int	main(void)
{
	uint16_t	port;
	pid_t		pid;
	double		t0;
	double		took;
	char		msg[128];

	unsetenv("HUEWIRE_RECORD");
	pid = ft_spawn(ft_listen(&port), 1, serve, NULL);
	t0 = ft_now();
	ft_run_is("a list that never comes", port, "1", 0);
	took = ft_now() - t0;
	snprintf(msg, sizeof(msg), "took %.2f s, want 0.9 to 1.5", took);
	HW_CHECK(took >= 0.9 && took < 1.5, msg);
	ft_reap(pid, "the server was closed on");
	return (hw_done());
}
