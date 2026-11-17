/* core/settings/settings.c: one setting in an app's own config text, read,
** set or taken out, every other byte kept. core/settings/CONTRACT.md */
#include "settings.h"

/* not built yet: the swarm task builds them */
t_err	settings_toml_value(const t_setting_in *in, t_text *out)
{
	(void)in;
	(void)out;
	return (ERR_NOT_BUILT);
}

t_err	settings_toml_set(const t_setting_in *in, t_text *out)
{
	(void)in;
	(void)out;
	return (ERR_NOT_BUILT);
}

t_err	settings_json_string(const t_setting_in *in, t_text *out, t_text *old)
{
	(void)in;
	(void)out;
	(void)old;
	return (ERR_NOT_BUILT);
}

t_err	settings_exec_flag(const t_setting_in *in, bool add, t_text *out)
{
	(void)in;
	(void)add;
	(void)out;
	return (ERR_NOT_BUILT);
}

t_err	settings_flag_list(const t_setting_in *in, bool add, t_text *out)
{
	(void)in;
	(void)add;
	(void)out;
	return (ERR_NOT_BUILT);
}
