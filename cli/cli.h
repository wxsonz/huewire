/* cli/cli.h: what the command's files share: exit codes, the error lines,
** the choice an argument list names, and one function per command.
** cli/CONTRACT.md */
#ifndef CLI_H
# define CLI_H

# include "../core/types.h"

/* the exit codes of cli/CONTRACT.md */
typedef enum e_code
{
	CODE_DONE = 0,
	CODE_USAGE = 2,
	CODE_NOT_FOUND = 3,
	CODE_BAD_INPUT = 4,
	CODE_INTERNAL = 5,
	CODE_RELOAD = 6
}	t_code;

/* a choice as the arguments name it: a theme, or a light and a dark one;
** has_accent: --accent was given, else the command's own default */
typedef struct s_pick
{
	const char	*theme;
	const char	*light;
	const char	*dark;
	bool		has_accent;
	t_accent	accent;
}	t_pick;

/* report.c: the error lines (one on stderr, `huewire: <what>`) and codes */
t_code	cli_code_of_err(t_err err);
t_code	cli_fail_theme(t_err err, const char *theme);
t_code	cli_fail_usage(const char *what, const char *name);
t_code	cli_fail_text(const char *what);
t_code	cli_fail_state(t_err err);
t_code	cli_stdout_done(void);

/* choice.c: <theme> | --light A --dark B, --accent; one parser */
t_code	cli_option_value(int argc, char *const *argv, int *arg,
			const char **value);
t_code	cli_pick_arg(int argc, char *const *argv, int *arg, t_pick *pick);
t_code	cli_pick_check(const t_pick *pick, const char *command);
t_code	cli_pick_accent(t_pick *pick);
t_code	cli_pick_schemes(const t_pick *pick, t_schemes *s);

/* one function per command (cli/, choose/, list/, install/, marks/): argv from
** the command's own name on */
t_code	cli_dump(int argc, char *const *argv);
t_code	cli_apply(int argc, char *const *argv);
t_code	cli_set(int argc, char *const *argv);
t_code	cli_preview(int argc, char *const *argv);
t_code	cli_revert(int argc, char *const *argv);
t_code	cli_current(int argc, char *const *argv);
t_code	cli_next(int argc, char *const *argv);
t_code	cli_prev(int argc, char *const *argv);
t_code	cli_list(int argc, char *const *argv);
t_code	cli_install(int argc, char *const *argv);
t_code	cli_uninstall(int argc, char *const *argv);
t_code	cli_fav(int argc, char *const *argv);
t_code	cli_unfav(int argc, char *const *argv);
t_code	cli_hide(int argc, char *const *argv);
t_code	cli_unhide(int argc, char *const *argv);
t_code	cli_marks(int argc, char *const *argv);

/* choose/set.c: `set` for a choice already made (next and prev) */
t_code	cli_set_pick(const t_pick *pick);

#endif
