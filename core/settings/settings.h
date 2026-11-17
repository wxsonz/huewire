/* core/settings/settings.h: one setting in an app's own config text, read,
** set or taken out, every other byte kept. core/settings/CONTRACT.md */
#ifndef SETTINGS_H
# define SETTINGS_H

# include "../types.h"

/* the text (NULL: no file) and which setting: section and key (toml, json),
** or the program (exec); value: what to set (NULL: take it out), or the
** flag (exec, flags) */
typedef struct s_setting_in
{
	const char	*text;
	size_t		len;
	const char	*section;
	const char	*key;
	const char	*value;
}	t_setting_in;

t_err	settings_toml_value(const t_setting_in *in, t_text *out);
t_err	settings_toml_set(const t_setting_in *in, t_text *out);
t_err	settings_json_string(const t_setting_in *in, t_text *out, t_text *old);
t_err	settings_exec_flag(const t_setting_in *in, bool add, t_text *out);
t_err	settings_flag_list(const t_setting_in *in, bool add, t_text *out);

#endif
