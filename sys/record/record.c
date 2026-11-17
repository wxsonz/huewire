/* sys/record/record.c: what install changed, per app, so uninstall can put
** it back. sys/record/CONTRACT.md */
#include "record.h"
#include <string.h>

/* not built yet: the swarm task builds them */
t_err	record_load(const char *app, t_record *out)
{
	(void)app;
	memset(out, 0, sizeof(*out));
	return (ERR_NOT_BUILT);
}

t_err	record_save(const char *app, const t_record *r)
{
	(void)app;
	(void)r;
	return (ERR_NOT_BUILT);
}

t_err	record_keep(const char *app, uint32_t i, const char *data, size_t len)
{
	(void)app;
	(void)i;
	(void)data;
	(void)len;
	return (ERR_NOT_BUILT);
}

t_err	record_original(const char *app, uint32_t i, t_text *out)
{
	(void)app;
	(void)i;
	(void)out;
	return (ERR_NOT_BUILT);
}

t_err	record_drop(const char *app)
{
	(void)app;
	return (ERR_NOT_BUILT);
}
