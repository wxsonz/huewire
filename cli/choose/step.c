/* cli/choose/step.c: `next` and `prev`: the saved theme's neighbour in
** browse order (sys/browse), then as `set`. cli/CONTRACT.md B10 */
#include "../cli.h"

/* not built yet: the swarm task builds it */
t_code	cli_next(int argc, char *const *argv)
{
	(void)argc;
	(void)argv;
	return (cli_fail_text("next: not built yet"));
}

t_code	cli_prev(int argc, char *const *argv)
{
	(void)argc;
	(void)argv;
	return (cli_fail_text("prev: not built yet"));
}
