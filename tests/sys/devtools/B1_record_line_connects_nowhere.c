/* B1: with HUEWIRE_RECORD set, one line is appended per call and nothing
** connects (a fake server on the port sees no connection); *ok_pages is 0.
** sys/devtools/CONTRACT.md */
#include "devtools_test.h"

int	main(void)
{
	uint16_t	port;
	int			lfd;
	pid_t		pid;
	uint32_t	ok;
	t_err		err;
	char		got[1024];
	char		want[1024];

	hw_session_begin();
	lfd = ft_listen(&port);
	pid = ft_spawn(lfd, 0, NULL, NULL);
	ok = 99;
	err = devtools_evaluate(port, "xpui", "document.title", &ok);
	HW_CHECK(err == ERR_OK && ok == 0, "first call: want ERR_OK and 0");
	ok = 99;
	err = devtools_evaluate(port, "a", "f('x y', 2)", &ok);
	HW_CHECK(err == ERR_OK && ok == 0, "second call: want ERR_OK and 0");
	ft_slurp(getenv("HUEWIRE_RECORD"), got, sizeof(got));
	snprintf(want, sizeof(want), "devtools 127.0.0.1:%u xpui document.title\n"
		"devtools 127.0.0.1:%u a f('x y', 2)\n", (unsigned)port,
		(unsigned)port);
	HW_CHECK(strcmp(got, want) == 0, "the record is not the two lines B1 says");
	ft_reap(pid, "record mode");
	return (hw_done());
}
