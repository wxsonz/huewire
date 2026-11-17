/* sys/install/install.h: each configured app made to read huewire's files,
** recorded; and put back. sys/install/CONTRACT.md */
#ifndef INSTALL_H
# define INSTALL_H

# include "../apply/apply.h"

t_err	install_run(t_apply_log *log);
t_err	uninstall_run(t_apply_log *log);

#endif
