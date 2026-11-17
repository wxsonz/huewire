/* core/toml/toml.h: TOML-subset text, one callback per value.
** core/toml/CONTRACT.md */
#ifndef TOML_H
# define TOML_H

# include "../types.h"

typedef enum e_toml_kind
{
	TOML_STRING,
	TOML_BOOL,
	TOML_INT,
	TOML_ARRAY,
	TOML_TABLE,
	TOML_KIND_COUNT
}	t_toml_kind;

/* one value (header: its [table] header's line, 0 at the top); its
** pointers are valid during the callback only */
typedef struct s_toml_item
{
	const char	*table;
	const char	*key;
	const char	*parent;
	t_toml_kind	kind;
	const char	*str;
	int64_t		num;
	bool		boolean;
	uint32_t	line;
	uint32_t	header;
}	t_toml_item;

typedef struct s_toml_cb
{
	t_err	(*fn)(void *ctx, const t_toml_item *item);
	void	*ctx;
}	t_toml_cb;

t_err	toml_read(const char *text, size_t len, const t_toml_cb *cb,
			t_text *err);

#endif
