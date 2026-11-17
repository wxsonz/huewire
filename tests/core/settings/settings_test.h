/* tests/core/settings/settings_test.h: shared by the core/settings tests
** (not a test): run a call into a buffer and compare its text. */
#ifndef SETTINGS_TEST_H
# define SETTINGS_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/text/text.h"
# include "../../../core/settings/settings.h"

# define ST_CAP 4096

/* one result: the error and the text the call built */
typedef struct s_st
{
	t_err	err;
	char	buf[ST_CAP];
	char	old[ST_CAP];
}	t_st;

static inline t_setting_in	st_in(const char *text, const char *section,
								const char *key, const char *value)
{
	t_setting_in	in;

	in.text = text;
	in.len = text == NULL ? 0 : strlen(text);
	in.section = section;
	in.key = key;
	in.value = value;
	return (in);
}

static inline void	st_toml_set(t_st *r, const t_setting_in *in)
{
	t_text	out;

	out = text_init(r->buf, ST_CAP);
	r->err = settings_toml_set(in, &out);
}

static inline void	st_toml_value(t_st *r, const t_setting_in *in)
{
	t_text	out;

	out = text_init(r->buf, ST_CAP);
	r->err = settings_toml_value(in, &out);
}

static inline void	st_json(t_st *r, const t_setting_in *in)
{
	t_text	out;
	t_text	old;

	out = text_init(r->buf, ST_CAP);
	old = text_init(r->old, ST_CAP);
	r->err = settings_json_string(in, &out, &old);
}

static inline void	st_exec(t_st *r, const t_setting_in *in, bool add)
{
	t_text	out;

	out = text_init(r->buf, ST_CAP);
	r->err = settings_exec_flag(in, add, &out);
}

static inline void	st_flags(t_st *r, const t_setting_in *in, bool add)
{
	t_text	out;

	out = text_init(r->buf, ST_CAP);
	r->err = settings_flag_list(in, add, &out);
}

/* 1 when the call returned want_err and (on ERR_OK) built exactly want */
static inline int	st_is(const t_st *r, t_err want_err, const char *want,
						const char *what)
{
	if (r->err != want_err)
	{
		fprintf(stderr, "%s: err %d, want %d\n", what, r->err, want_err);
		return (0);
	}
	if (want_err != ERR_OK || strcmp(r->buf, want) == 0)
		return (1);
	fprintf(stderr, "%s: got [%s], want [%s]\n", what, r->buf, want);
	return (0);
}

#endif
