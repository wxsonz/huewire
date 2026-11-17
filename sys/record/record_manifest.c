/* sys/record/record_manifest.c: a record as the manifest's plain text, and
** back. sys/record/CONTRACT.md (FLOW-7) */
#define _POSIX_C_SOURCE 200809L

#include <string.h>

#include "../../core/text/text.h"
#include "record_internal.h"

/* how far an entry's lines have come; a line may only move it forward */
typedef enum e_stage
{
	STAGE_NONE,
	STAGE_FILE,
	STAGE_EXISTED,
	STAGE_ORIG,
	STAGE_WROTE,
	STAGE_VALUE
}	t_stage;

/* 1 when the string is one line of at most cap - 1 bytes */
static bool	line_ok(const char *s, size_t cap)
{
	return (strnlen(s, cap) < cap && strchr(s, '\n') == NULL);
}

/* 1 when every part of r reads back the same */
static bool	record_ok(const t_record *r)
{
	uint32_t	i;
	uint32_t	v;
	const t_record_entry	*e;
	const t_record_value	*val;

	if (r->count > RECORD_ENTRIES_MAX || r->ndir > RECORD_DIRS_MAX)
		return (false);
	for (i = 0; i < r->ndir; i++)
	{
		if (!line_ok(r->dir[i], PATH_MAX_LEN) || r->dir[i][0] == '\0')
			return (false);
	}
	for (i = 0; i < r->count; i++)
	{
		e = &r->entry[i];
		if (!line_ok(e->path, PATH_MAX_LEN) || !line_ok(e->wrote, 65)
			|| e->nvalue > RECORD_VALUES_MAX)
			return (false);
		for (v = 0; v < e->nvalue; v++)
		{
			val = &e->value[v];
			if (!line_ok(val->key, RECORD_KEY_LEN) || val->key[0] == '\0'
				|| strchr(val->key, ' ') != NULL
				|| (val->had && !line_ok(val->old, RECORD_VALUE_LEN)))
				return (false);
		}
	}
	return (true);
}

t_err	record_manifest_format(const t_record *r, t_text *out)
{
	uint32_t	i;
	uint32_t	v;
	const t_record_entry	*e;

	/* 1. nothing that would not read back */
	if (!record_ok(r))
		return (ERR_BAD_INPUT);
	/* 2. missing folders before the first entry */
	for (i = 0; i < r->ndir; i++)
		text_putf(out, "dir %s\n", r->dir[i]);
	/* 3. each entry: file, existed, orig, wrote, then its values */
	for (i = 0; i < r->count; i++)
	{
		e = &r->entry[i];
		if (e->path[0] == '\0')
			text_put(out, "file\n");
		else
			text_putf(out, "file %s\n", e->path);
		text_putf(out, "existed %s\norig %s\n", e->existed ? "yes" : "no",
			e->has_orig ? "yes" : "no");
		if (e->wrote[0] != '\0')
			text_putf(out, "wrote %s\n", e->wrote);
		for (v = 0; v < e->nvalue; v++)
		{
			if (e->value[v].had)
				text_putf(out, "value %s %s\n", e->value[v].key,
					e->value[v].old);
			else
				text_putf(out, "value %s\n", e->value[v].key);
		}
	}
	if (out->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

/* what follows a line's first word: NULL for the bare word */
typedef struct s_rest
{
	const char	*s;
	size_t		n;
}	t_rest;

/* 1 when the line is kw, or kw and a space and more; *rest is what follows
** the space */
static bool	keyword(const char *line, size_t n, const char *kw,
			t_rest *rest)
{
	size_t	klen;

	klen = strlen(kw);
	if (n < klen || memcmp(line, kw, klen) != 0)
		return (false);
	rest->s = NULL;
	rest->n = 0;
	if (n == klen)
		return (true);
	if (line[klen] != ' ')
		return (false);
	rest->s = line + klen + 1;
	rest->n = n - klen - 1;
	return (true);
}

/* "yes" or "no" as a flag; ERR_BAD_INPUT for anything else */
static t_err	flag_parse(const char *rest, size_t rn, bool *flag)
{
	if (rest != NULL && rn == 3 && memcmp(rest, "yes", 3) == 0)
		*flag = true;
	else if (rest != NULL && rn == 2 && memcmp(rest, "no", 2) == 0)
		*flag = false;
	else
		return (ERR_BAD_INPUT);
	return (ERR_OK);
}

/* "value <key>" or "value <key> <old>": into the entry's next value */
static t_err	value_parse(const char *rest, size_t rn, t_record_entry *e)
{
	t_record_value	*val;
	const char		*sp;
	size_t			klen;

	if (rest == NULL || e->nvalue == RECORD_VALUES_MAX)
		return (ERR_BAD_INPUT);
	val = &e->value[e->nvalue];
	sp = memchr(rest, ' ', rn);
	klen = rn;
	if (sp != NULL)
		klen = (size_t)(sp - rest);
	if (klen == 0 || klen >= RECORD_KEY_LEN)
		return (ERR_BAD_INPUT);
	memcpy(val->key, rest, klen);
	if (sp != NULL)
	{
		if (rn - klen - 1 >= RECORD_VALUE_LEN)
			return (ERR_BAD_INPUT);
		memcpy(val->old, sp + 1, rn - klen - 1);
		val->had = true;
	}
	e->nvalue++;
	return (ERR_OK);
}

/* "dir <path>" before the first file: one missing folder */
static t_err	dir_parse(const char *rest, size_t rn, t_record *r,
			t_stage stage)
{
	if (stage != STAGE_NONE || r->ndir == RECORD_DIRS_MAX
		|| rest == NULL || rn == 0 || rn >= PATH_MAX_LEN)
		return (ERR_BAD_INPUT);
	memcpy(r->dir[r->ndir], rest, rn);
	r->dir[r->ndir][rn] = '\0';
	r->ndir++;
	return (ERR_OK);
}

/* "file" opens the next entry; "file <path>" too, with its path */
static t_err	file_parse(const char *rest, size_t rn, t_record *r,
			t_stage *stage)
{
	t_record_entry	*e;

	if ((*stage != STAGE_NONE && *stage < STAGE_ORIG)
		|| r->count == RECORD_ENTRIES_MAX
		|| (rest != NULL && (rn == 0 || rn >= PATH_MAX_LEN)))
		return (ERR_BAD_INPUT);
	e = &r->entry[r->count];
	if (rest != NULL)
		memcpy(e->path, rest, rn);
	r->count++;
	*stage = STAGE_FILE;
	return (ERR_OK);
}

/* one line (without its '\n') into r, if its word may come now */
static t_err	line_apply(const char *line, size_t n, t_record *r,
			t_stage *stage)
{
	t_record_entry	*e;
	t_rest			rest;

	e = &r->entry[r->count > 0 ? r->count - 1 : 0];
	if (keyword(line, n, "dir", &rest))
		return (dir_parse(rest.s, rest.n, r, *stage));
	if (keyword(line, n, "file", &rest))
		return (file_parse(rest.s, rest.n, r, stage));
	if (keyword(line, n, "existed", &rest) && *stage == STAGE_FILE)
	{
		*stage = STAGE_EXISTED;
		return (flag_parse(rest.s, rest.n, &e->existed));
	}
	if (keyword(line, n, "orig", &rest) && *stage == STAGE_EXISTED)
	{
		*stage = STAGE_ORIG;
		return (flag_parse(rest.s, rest.n, &e->has_orig));
	}
	if (keyword(line, n, "wrote", &rest) && *stage == STAGE_ORIG)
	{
		if (rest.s == NULL || rest.n == 0 || rest.n >= sizeof(e->wrote))
			return (ERR_BAD_INPUT);
		memcpy(e->wrote, rest.s, rest.n);
		*stage = STAGE_WROTE;
		return (ERR_OK);
	}
	if (keyword(line, n, "value", &rest) && *stage >= STAGE_ORIG)
	{
		*stage = STAGE_VALUE;
		return (value_parse(rest.s, rest.n, e));
	}
	return (ERR_BAD_INPUT);
}

t_err	record_manifest_parse(const char *buf, size_t len, t_record *out)
{
	t_stage		stage;
	size_t		pos;
	size_t		n;
	const char	*nl;
	t_err		err;

	/* 1. a NUL makes the file not text */
	if (len > 0 && memchr(buf, '\0', len) != NULL)
		return (ERR_BAD_INPUT);
	/* 2. each line, the last one with or without its '\n' */
	stage = STAGE_NONE;
	for (pos = 0; pos < len; pos += n + 1)
	{
		nl = memchr(buf + pos, '\n', len - pos);
		n = len - pos;
		if (nl != NULL)
			n = (size_t)(nl - (buf + pos));
		err = line_apply(buf + pos, n, out, &stage);
		if (err != ERR_OK)
			return (err);
	}
	/* 3. the last entry must be whole */
	if (stage != STAGE_NONE && stage < STAGE_ORIG)
		return (ERR_BAD_INPUT);
	return (ERR_OK);
}
