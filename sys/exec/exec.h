/* sys/exec/exec.h: the one way to start a process, recorded in tests.
** sys/exec/CONTRACT.md */
#ifndef EXEC_H
# define EXEC_H

# include "../../core/types.h"

t_err	exec_run(const char *const *argv, int *status);
t_err	exec_read(const char *const *argv, t_text *out, int *status);
t_err	exec_line(const char *const *argv, t_text *out);

#endif
