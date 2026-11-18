/* sys/record/record.h: what install changed, per app, so uninstall can put
** it back. sys/record/CONTRACT.md */
#ifndef RECORD_H
# define RECORD_H

# include "../../core/types.h"

# define RECORD_ENTRIES_MAX 8
# define RECORD_VALUES_MAX 4
# define RECORD_KEY_LEN 32
# define RECORD_VALUE_LEN 1024
# define RECORD_ORIG_MAX 1048576
# define RECORD_DIRS_MAX 32

/* one old setting: its key, and its value before install (had: it had one) */
typedef struct s_record_value
{
	char	key[RECORD_KEY_LEN];
	char	old[RECORD_VALUE_LEN];
	bool	had;
}	t_record_value;

/* one file (or setting) install changed */
typedef struct s_record_entry
{
	char			path[PATH_MAX_LEN];
	bool			existed;
	bool			has_orig;
	char			wrote[65];
	uint32_t		nvalue;
	t_record_value	value[RECORD_VALUES_MAX];
}	t_record_entry;

/* dir: folders install found missing, which huewire's files will make;
** uninstall removes each one that is then empty */
typedef struct s_record
{
	uint32_t		count;
	t_record_entry	entry[RECORD_ENTRIES_MAX];
	uint32_t		ndir;
	char			dir[RECORD_DIRS_MAX][PATH_MAX_LEN];
}	t_record;

t_err	record_load(const char *app, t_record *out);
t_err	record_save(const char *app, const t_record *r);
t_err	record_keep(const char *app, uint32_t i, const char *data, size_t len);
t_err	record_original(const char *app, uint32_t i, t_text *out);
t_err	record_drop(const char *app);

#endif
