/* B3: frames before the reply are skipped: an event without an id, a
** frame with id 2 (even holding "ok"), a ping, a binary frame. Only the
** text frame with "id": 1 counts. sys/devtools/CONTRACT.md */
#include "devtools_test.h"

#define OK_ID2 "{\"id\":2,\"result\":{\"result\":{\"value\":\"ok\"}}}"

static int	serve(int conn, int index, void *arg)
{
	uint16_t	port;
	const char	*ok;

	port = *(uint16_t *)arg;
	if (index == 0)
		return (ft_list_n(conn, port, 1));
	ok = "{\"id\":1,\"result\":{\"result\":{\"value\":\"ok\"}}}";
	if (ft_page(conn, "/p/0", "1", 7) != 0
		|| ft_text(conn, "{\"method\":\"Page.frameNavigated\",\"params\":{}}")
		|| ft_text(conn, OK_ID2)
		|| ft_frame(conn, 9, 1, 0, "hi", 2)
		|| ft_frame(conn, 2, 1, 0, ok, strlen(ok))
		|| ft_text(conn, "{\"id\":10,\"result\":{\"result\":{\"value\":\"ok\"}}}"))
		return (-1);
	return (ft_text(conn, ok));
}

int	main(void)
{
	uint16_t	port;
	pid_t		pid;

	unsetenv("HUEWIRE_RECORD");
	pid = ft_spawn(ft_listen(&port), 2, serve, &port);
	ft_run_is("events before the reply", port, "1", 1);
	ft_reap(pid, "events");
	return (hw_done());
}
