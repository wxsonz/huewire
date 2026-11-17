/* sys/record/record_internal.h: the manifest's text, shared by record.c and
** record_manifest.c only. sys/record/CONTRACT.md */
#ifndef RECORD_INTERNAL_H
# define RECORD_INTERNAL_H

# include "record.h"

/* the most bytes a manifest can have: 8 dirs and 8 entries of a path, three
** flag lines, a digest and 4 values, with room to spare */
# define RECORD_MANIFEST_MAX 105000

t_err	record_manifest_format(const t_record *r, t_text *out);
t_err	record_manifest_parse(const char *buf, size_t len, t_record *out);

#endif
