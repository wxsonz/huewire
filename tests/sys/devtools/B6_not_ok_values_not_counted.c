/* B6: a reply whose value is not "ok" is not counted: "no", "OK", true,
** an exceptionDetails, an error, no result at all. Only the last page
** (a real "ok") counts. sys/devtools/CONTRACT.md */
#include "devtools_test.h"

static const char *const	REPLY[] = {
	"{\"id\":1,\"result\":{\"result\":{\"type\":\"string\",\"value\":\"no\"}}}",
	"{\"id\":1,\"result\":{\"result\":{\"type\":\"string\",\"value\":\"OK\"}}}",
	"{\"id\":1,\"result\":{\"result\":{\"type\":\"boolean\",\"value\":true}}}",
	"{\"id\":1,\"result\":{\"result\":{\"type\":\"object\",\"subtype\":"
	"\"error\"},\"exceptionDetails\":{\"exceptionId\":1,\"text\":\"Uncaught\","
	"\"value\":\"ok\"}}}",
	"{\"id\":1,\"error\":{\"code\":-32000,\"message\":\"ok\"}}",
	"{\"id\":1}",
	"{\"id\":1,\"value\":\"ok\",\"result\":{\"value\":\"ok\"}}",
	"{\"id\":1,\"result\":{\"result\":{\"type\":\"string\",\"value\":\"ok\"}}}",
};
#define REPLIES 8

static int	serve(int conn, int index, void *arg)
{
	uint16_t	port;
	char		path[32];

	port = *(uint16_t *)arg;
	if (index == 0)
		return (ft_list_n(conn, port, REPLIES));
	if (ft_page(conn, ft_path(path, index - 1), "1", 7) != 0)
		return (-1);
	return (ft_text(conn, REPLY[index - 1]));
}

int	main(void)
{
	uint16_t	port;
	pid_t		pid;

	unsetenv("HUEWIRE_RECORD");
	pid = ft_spawn(ft_listen(&port), REPLIES + 1, serve, &port);
	ft_run_is("seven replies that aren't ok, one that is", port, "1", 1);
	ft_reap(pid, "replies");
	return (hw_done());
}
