/* cli/install/install.c: `huewire install` and `huewire uninstall`.
** cli/install/CONTRACT.md */
#include "../cli.h"

/* not built yet: the swarm task builds them */
t_code	cli_install(int argc, char *const *argv)
{
	(void)argc;
	(void)argv;
	return (cli_fail_text("install: not built yet"));
}

t_code	cli_uninstall(int argc, char *const *argv)
{
	(void)argc;
	(void)argv;
	return (cli_fail_text("uninstall: not built yet"));
}
