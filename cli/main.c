/* cli/main.c: the huewire command: the usage and the choice of command. Each
** command is a file of its own (here, choose/, list/, install/); every
** decision is in core or sys.
** cli/CONTRACT.md */
#include "cli.h"
#include <stdio.h>
#include <string.h>

/* a command by name (FLOW-4) */
typedef struct s_command
{
	const char	*name;
	t_code		(*run)(int argc, char *const *argv);
}	t_command;

static const t_command	COMMANDS[] = {
	{"dump", cli_dump},
	{"apply", cli_apply},
	{"set", cli_set},
	{"preview", cli_preview},
	{"revert", cli_revert},
	{"current", cli_current},
	{"list", cli_list},
	{"next", cli_next},
	{"prev", cli_prev},
	{"install", cli_install},
	{"uninstall", cli_uninstall},
	{"fav", cli_fav},
	{"unfav", cli_unfav},
	{"hide", cli_hide},
	{"unhide", cli_unhide},
	{"marks", cli_marks}
};

/* B4: the usage text; it depends on nothing in the session */
static t_code	usage(void)
{
	fprintf(stderr, "usage: huewire --version\n");
	fprintf(stderr, "       huewire dump <theme> [--accent NAME]\n");
	fprintf(stderr, "       huewire apply --target T (<theme> | --light A"
		" --dark B) [--accent NAME]\n");
	fprintf(stderr, "       huewire set (<theme> | --light A --dark B)"
		" [--accent NAME]\n");
	fprintf(stderr, "       huewire preview (<theme> | --light A --dark B)"
		" [--accent NAME] [--tier live|settled|all]\n");
	fprintf(stderr, "       huewire revert\n");
	fprintf(stderr, "       huewire current [--json]\n");
	fprintf(stderr, "       huewire list [--json] [--all]\n");
	fprintf(stderr, "       huewire next\n");
	fprintf(stderr, "       huewire prev\n");
	fprintf(stderr, "       huewire install\n");
	fprintf(stderr, "       huewire uninstall\n");
	fprintf(stderr, "       huewire fav|unfav|hide|unhide <theme>\n");
	fprintf(stderr, "       huewire marks [--json]\n");
	return (CODE_USAGE);
}

int	main(int argc, char **argv)
{
	size_t	i;

	if (argc < 2)
		return (usage());
	if (strcmp(argv[1], "--version") == 0)
	{
		if (argc > 2)
			return (cli_fail_usage("unexpected argument", argv[2]));
		printf("huewire 0.1.0\n");
		return (cli_stdout_done());
	}
	for (i = 0; i < sizeof(COMMANDS) / sizeof(COMMANDS[0]); i++)
		if (strcmp(argv[1], COMMANDS[i].name) == 0)
			return (COMMANDS[i].run(argc, argv));
	return (cli_fail_usage("unknown command", argv[1]));
}
