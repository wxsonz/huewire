/* core/panelsvg/panelsvg.c: removes the shadow-* elements of a panel SVG
** and packs it again, byte for byte as gcs. core/panelsvg/CONTRACT.md */
#include <stdio.h>
#include <string.h>
#include <zlib.h>
#include "panelsvg.h"
#include "../text/text.h"

#define DEPTH_MAX 256
#define URI_CAP 128
#define SCOPE_CAP 512
#define NONE UINT32_MAX
#define URI_XML 1
#define URI_SVG 8
#define XML_CH(c) ((c) == 9 || (c) == 10 || (c) == 13 \
	|| ((c) >= 0x20 && (c) <= 0xd7ff) || ((c) >= 0xe000 && (c) <= 0xfffd) \
	|| ((c) >= 0x10000 && (c) <= 0x10ffff))
#define SPAN_EQ(s, a, b) ((a).len == (b).len \
	&& !memcmp((s)->xml + (a).off, (s)->xml + (b).off, (a).len))
#define SPAN_IS(s, a, l) ((a).len == sizeof(l) - 1 \
	&& !memcmp((s)->xml + (a).off, (l), sizeof(l) - 1))

typedef struct s_span
{
	uint32_t	off;
	uint32_t	len;
}	t_span;

typedef struct s_attr
{
	t_span		prefix;
	t_span		local;
	t_span		val;
	uint16_t	uri;
}	t_attr;

typedef struct s_elem
{
	t_span		local;
	t_span		text;
	t_span		tail;
	uint32_t	first_child;
	uint32_t	last_child;
	uint32_t	next_sib;
	uint32_t	attr_first;
	uint16_t	attr_count;
	uint16_t	uri;
	bool		is_shadow;
}	t_elem;

typedef struct s_uri
{
	const char	*str;
	const char	*pfx;
	char		ns[16];
	uint32_t	slen;
	uint32_t	plen;
	bool		in_map;
	bool		seen;
}	t_uri;

typedef struct s_svg
{
	char		*xml;
	uint32_t	len;
	uint32_t	pos;
	size_t		bot;
	size_t		top;
	t_elem		*elems;
	uint32_t	nelems;
	t_attr		*attrs_top;
	uint32_t	nattrs;
	uint32_t	depth;
	uint32_t	st_elem[DEPTH_MAX];
	t_span		st_qname[DEPTH_MAX];
	uint32_t	st_scope[DEPTH_MAX];
	uint32_t	nscope;
	t_span		sc_pfx[SCOPE_CAP];
	uint16_t	sc_uri[SCOPE_CAP];
	uint16_t	nuris;
	t_uri		uris[URI_CAP];
	uint16_t	nout_ns;
	uint16_t	out_ns[URI_CAP];
	t_text		ser;
}	t_svg;

static const char *const	INIT_NS[18] = {
	"", "", "http://www.w3.org/XML/1998/namespace", "xml",
	"http://www.w3.org/1999/xhtml", "html",
	"http://www.w3.org/1999/02/22-rdf-syntax-ns#", "rdf",
	"http://schemas.xmlsoap.org/wsdl/", "wsdl",
	"http://www.w3.org/2001/XMLSchema", "xs",
	"http://www.w3.org/2001/XMLSchema-instance", "xsi",
	"http://purl.org/dc/elements/1.1/", "dc",
	"http://www.w3.org/2000/svg", ""
};

static bool	is_name_ch(char c, bool first)
{
	unsigned char	u;

	u = (unsigned char)c;
	if ((u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z')
		|| u == '_' || u == ':' || u >= 0x80)
		return (true);
	return (!first && ((u >= '0' && u <= '9') || u == '-' || u == '.'));
}

static bool	skip_ws(t_svg *s)
{
	uint32_t	p;

	p = s->pos;
	while (s->pos < s->len && strchr(" \t\r\n", s->xml[s->pos]) != NULL)
		s->pos++;
	return (s->pos > p);
}

/* ---- UTF-8, character references and comments/PIs ---- */

static t_err	read_ref(t_svg *s, uint32_t *w)
{
	static const char	*const ENT[5] = {"lt", "gt", "amp", "apos", "quot"};
	static const char	CH[5] = {'<', '>', '&', '\'', '"'};
	const char			*r;
	uint32_t			n;
	uint32_t			i;
	uint32_t			v;

	r = s->xml + ++s->pos;
	for (n = 0; s->pos + n < s->len && r[n] != ';' && n < 16; n++)
		;
	if (!n || s->pos + n >= s->len || r[n] != ';')
		return (ERR_BAD_INPUT);
	s->pos += n + 1;
	for (v = 0, i = 0; r[0] != '#' && i < 5; i++)
		if (n == strlen(ENT[i]) && !memcmp(r, ENT[i], n))
			v = (uint8_t)CH[i];
	if (r[0] == '#')
	{
		i = (r[1] == 'x') ? 2u : 1u;
		if (i >= n)
			return (ERR_BAD_INPUT);
		for (v = 0; i < n; i++)
		{
			uint32_t	d;

			d = (r[i] >= '0' && r[i] <= '9') ? (uint32_t)(r[i] - '0') : 99u;
			if (d == 99u && r[1] == 'x' && (unsigned)((r[i] | 32) - 'a') < 6u)
				d = (uint32_t)((r[i] | 32) - 'a' + 10);
			if (d > 15 || (v = v * (r[1] == 'x' ? 16u : 10u) + d) > 0x10ffff)
				return (ERR_BAD_INPUT);
		}
	}
	if (!XML_CH(v))
		return (ERR_BAD_INPUT);
	n = 1u + (v >= 0x80) + (v >= 0x800) + (v >= 0x10000);
	for (i = n; i > 1; i--, v >>= 6)
		s->xml[*w + i - 1] = (char)(0x80 | (v & 0x3f));
	s->xml[*w] = (char)(v | ((n > 1) ? ((0xf0u << (4 - n)) & 0xffu) : 0u));
	return (*w += n, ERR_OK);
}

/* 1 when <!--...--> or <?...?> was skipped, 0 when not at one, -1 on error */
static int	skip_comment_pi(t_svg *s, bool at_start)
{
	uint32_t	rem;
	uint32_t	t0;
	bool		is_xml;

	rem = s->len - s->pos;
	if (rem >= 4 && !memcmp(s->xml + s->pos, "<!--", 4))
	{
		for (s->pos += 4; s->pos + 2 <= s->len; s->pos++)
			if (!memcmp(s->xml + s->pos, "--", 2))
				return (s->pos + 2 < s->len && s->xml[s->pos + 2] == '>'
					? (s->pos += 3, 1) : -1);
		return (-1);
	}
	if (rem < 2 || memcmp(s->xml + s->pos, "<?", 2) != 0)
		return (0);
	s->pos += 2;
	for (t0 = s->pos; s->pos < s->len && is_name_ch(s->xml[s->pos], false)
		&& s->xml[s->pos] != ':'; s->pos++)
		;
	if (s->pos == t0 || !is_name_ch(s->xml[t0], true))
		return (-1);
	is_xml = (s->pos - t0 == 3 && (s->xml[t0] | 32) == 'x'
			&& (s->xml[t0 + 1] | 32) == 'm' && (s->xml[t0 + 2] | 32) == 'l');
	if (is_xml && (!at_start || memcmp(s->xml + t0, "xml", 3) != 0))
		return (-1);
	if (!skip_ws(s) && (is_xml || s->pos + 1 >= s->len
			|| memcmp(s->xml + s->pos, "?>", 2) != 0))
		return (-1);
	for (; s->pos + 1 < s->len; s->pos++)
		if (!memcmp(s->xml + s->pos, "?>", 2))
			return (s->pos += 2, 1);
	return (-1);
}

/* ---- namespaces, elements, attributes and content ---- */

static t_err	add_xmlns(t_svg *s, t_span pfx, t_span val, uint32_t base)
{
	uint32_t	i;
	uint16_t	u;
	const char	*p;

	u = URI_SVG;
	p = (base == NONE) ? "" : s->xml + pfx.off;
	if (base != NONE)
	{
		for (i = base; i < s->nscope; i++)
			if (SPAN_EQ(s, s->sc_pfx[i], pfx))
				return (ERR_BAD_INPUT);
		if (SPAN_IS(s, val, "http://www.w3.org/2000/xmlns/"))
			return (ERR_BAD_INPUT);
		for (u = 0; u < s->nuris && (s->uris[u].slen != val.len
				|| memcmp(s->uris[u].str, s->xml + val.off, val.len)); u++)
			;
		if (u == s->nuris && s->nuris < URI_CAP)
			s->uris[s->nuris++] = (t_uri){.str = s->xml + val.off,
				.slen = val.len};
		if (u >= s->nuris || (pfx.len == 0 && u == URI_XML)
			|| (pfx.len > 0 && (val.len == 0 || SPAN_IS(s, pfx, "xmlns")
					|| SPAN_IS(s, pfx, "xml") != (u == URI_XML)))
			|| s->nscope >= SCOPE_CAP)
			return (ERR_BAD_INPUT);
		s->sc_pfx[s->nscope] = pfx;
		s->sc_uri[s->nscope++] = u;
	}
	for (i = 2; pfx.len >= 3 && p[0] == 'n' && p[1] == 's'
		&& i < pfx.len && p[i] >= '0' && p[i] <= '9'; i++)
		;
	if (pfx.len >= 3 && p[0] == 'n' && p[1] == 's' && i == pfx.len)
		return (ERR_BAD_INPUT);
	for (i = 0; i < s->nuris; i++)
		if (s->uris[i].in_map && (i == u || (s->uris[i].plen == pfx.len
					&& !memcmp(s->uris[i].pfx, p, pfx.len))))
			s->uris[i].in_map = false;
	return (s->uris[u].in_map = true, s->uris[u].pfx = p,
		s->uris[u].plen = pfx.len, ERR_OK);
}

static t_err	read_qname(t_svg *s, t_span *pfx, t_span *loc)
{
	uint32_t	a;
	uint32_t	c;

	a = s->pos;
	c = NONE;
	while (s->pos < s->len && is_name_ch(s->xml[s->pos], s->pos == a))
	{
		if (s->xml[s->pos] == ':' && (c != NONE || s->pos == a))
			return (ERR_BAD_INPUT);
		if (s->xml[s->pos] == ':')
			c = s->pos;
		s->pos++;
	}
	if (s->pos == a || (c != NONE && (c + 1 >= s->pos
				|| !is_name_ch(s->xml[c + 1], true))))
		return (ERR_BAD_INPUT);
	*pfx = (c == NONE) ? (t_span){0, 0} : (t_span){a, c - a};
	*loc = (c == NONE) ? (t_span){a, s->pos - a}
		: (t_span){c + 1, s->pos - c - 1};
	return (ERR_OK);
}

static t_err	read_start_tag(t_svg *s)
{
	t_span		tpfx;
	t_span		tloc;
	uint32_t	idx;
	uint32_t	save;
	bool		closed;
	t_elem		*el;
	uint16_t	i;
	uint32_t	k;

	if (s->depth >= DEPTH_MAX
		|| (s->pos++, read_qname(s, &tpfx, &tloc) != ERR_OK))
		return (ERR_BAD_INPUT);
	if (s->top - s->bot < sizeof(t_elem))
		return (ERR_NO_SPACE);
	idx = s->nelems++;
	s->bot += sizeof(t_elem);
	el = &s->elems[idx];
	*el = (t_elem){tloc, {0, 0}, {0, 0}, NONE, NONE, NONE, s->nattrs, 0, 0, 0};
	save = s->nscope;
	while (1)
	{
		bool		ws;
		t_span		ap;
		t_span		al;
		t_span		av;
		char		q;
		uint32_t	w;
		t_err		e;

		ws = skip_ws(s);
		if (s->pos < s->len && (s->xml[s->pos] == '>'
				|| (s->pos + 1 < s->len && !memcmp(s->xml + s->pos, "/>", 2))))
		{
			closed = (s->xml[s->pos] == '/');
			s->pos += closed ? 2u : 1u;
			break ;
		}
		if (!ws || read_qname(s, &ap, &al) != ERR_OK || (skip_ws(s),
				s->pos >= s->len) || s->xml[s->pos++] != '=' || (skip_ws(s),
				s->pos >= s->len)
			|| (s->xml[s->pos] != '"' && s->xml[s->pos] != '\''))
			return (ERR_BAD_INPUT);
		q = s->xml[s->pos++];
		for (av.off = s->pos, w = s->pos;
			s->pos < s->len && s->xml[s->pos] != q;)
		{
			char	c;

			c = s->xml[s->pos];
			if (c == '<' || (c == '&' && read_ref(s, &w) != ERR_OK))
				return (ERR_BAD_INPUT);
			if (c == '\r' || c == '\n' || c == '\t')
			{
				s->pos += (c == '\r' && s->pos + 1 < s->len
						&& s->xml[s->pos + 1] == '\n') ? 2u : 1u;
				s->xml[w++] = ' ';
			}
			else if (c != '&')
				s->xml[w++] = s->xml[s->pos++];
		}
		if (s->pos >= s->len)
			return (ERR_BAD_INPUT);
		s->pos++;
		av.len = w - av.off;
		if (ap.len == 0 && SPAN_IS(s, al, "xmlns"))
			e = add_xmlns(s, (t_span){0, 0}, av, save);
		else if (SPAN_IS(s, ap, "xmlns"))
			e = add_xmlns(s, al, av, save);
		else if (s->top - s->bot < sizeof(t_attr))
			return (ERR_NO_SPACE);
		else
		{
			s->top -= sizeof(t_attr);
			*(s->attrs_top - ++s->nattrs) = (t_attr){ap, al, av, 0};
			el->attr_count++;
			e = ERR_OK;
		}
		if (e != ERR_OK)
			return (e);
	}
	for (i = 0; i <= el->attr_count; i++)
	{
		t_attr		*a;
		t_span		pfx;
		uint16_t	*u;

		a = (i == 0) ? NULL : (s->attrs_top - (el->attr_first + i));
		pfx = (i == 0) ? tpfx : a->prefix;
		u = (i == 0) ? &el->uri : &a->uri;
		*u = SPAN_IS(s, pfx, "xml") ? URI_XML : 0;
		for (k = s->nscope; *u == 0 && !(pfx.len == 0 && i > 0)
			&& !SPAN_IS(s, pfx, "xmlns") && k > 0; k--)
			if (SPAN_EQ(s, s->sc_pfx[k - 1], pfx))
				*u = s->sc_uri[k - 1];
		if ((pfx.len > 0 && *u == 0) || SPAN_IS(s, pfx, "xmlns"))
			return (ERR_BAD_INPUT);
		if (i > 0 && !a->uri && SPAN_IS(s, a->local, "id"))
			el->is_shadow = (a->val.len >= 7
					&& !memcmp(s->xml + a->val.off, "shadow-", 7));
		for (k = 1; k < i; k++)
			if ((s->attrs_top - (el->attr_first + k))->uri == a->uri
				&& SPAN_EQ(s, (s->attrs_top - (el->attr_first + k))->local,
					a->local))
				return (ERR_BAD_INPUT);
	}
	if (s->depth > 0)
	{
		t_elem	*p;

		p = &s->elems[s->st_elem[s->depth - 1]];
		*(p->first_child == NONE ? &p->first_child
				: &s->elems[p->last_child].next_sib) = idx;
		p->last_child = idx;
	}
	if (closed)
		s->nscope = save;
	else
	{
		s->st_elem[s->depth] = idx;
		s->st_qname[s->depth] = tpfx.len
			? (t_span){tpfx.off, tloc.off + tloc.len - tpfx.off} : tloc;
		s->st_scope[s->depth++] = save;
	}
	return (ERR_OK);
}

static t_err	read_content(t_svg *s)
{
	uint32_t	start;
	uint32_t	w;
	bool		cd;
	t_elem		*cur;

	cd = false;
	for (start = s->pos, w = s->pos; s->pos < s->len;)
	{
		uint32_t	rem;
		int			r;

		rem = s->len - s->pos;
		if (!cd && s->xml[s->pos] == '<')
		{
			if ((r = skip_comment_pi(s, false)) != 0)
			{
				if (r < 0)
					return (ERR_BAD_INPUT);
				continue ;
			}
			if (rem >= 9 && !memcmp(s->xml + s->pos, "<![CDATA[", 9))
			{
				s->pos += 9;
				cd = true;
				continue ;
			}
			cur = &s->elems[s->st_elem[s->depth - 1]];
			*(cur->last_child == NONE ? &cur->text
					: &s->elems[cur->last_child].tail)
				= (t_span){start, w - start};
			return (rem >= 2 && s->xml[s->pos + 1] == '!'
				? ERR_BAD_INPUT : ERR_OK);
		}
		if (rem >= 3 && !memcmp(s->xml + s->pos, "]]>", 3))
		{
			if (!cd)
				return (ERR_BAD_INPUT);
			s->pos += 3;
			cd = false;
		}
		else if (!cd && s->xml[s->pos] == '&')
		{
			if (read_ref(s, &w) != ERR_OK)
				return (ERR_BAD_INPUT);
		}
		else if (s->xml[s->pos] == '\r')
		{
			s->pos += (rem > 1 && s->xml[s->pos + 1] == '\n') ? 2u : 1u;
			s->xml[w++] = '\n';
		}
		else
			s->xml[w++] = s->xml[s->pos++];
	}
	return (ERR_BAD_INPUT);
}

static t_err	parse_xml(t_svg *s)
{
	const uint8_t	*u;
	uint32_t		bom;
	uint32_t		i;
	int				r;
	t_err			e;

	u = (const uint8_t *)s->xml;
	s->pos = (s->len >= 3 && !memcmp(u, "\xef\xbb\xbf", 3)) ? 3u : 0u;
	for (i = s->pos; i < s->len;)
	{
		uint32_t	cp;
		uint32_t	n;
		uint32_t	k;

		n = (u[i] < 0x80) + 2u * (u[i] >= 0xc2 && u[i] <= 0xdf)
			+ 3u * (u[i] >= 0xe0 && u[i] <= 0xef)
			+ 4u * (u[i] >= 0xf0 && u[i] <= 0xf4);
		if (!n || i + n > s->len
			|| (n > 1 && ((u[i] == 0xe0 && u[i + 1] < 0xa0)
					|| (u[i] == 0xed && u[i + 1] > 0x9f)
					|| (u[i] == 0xf0 && u[i + 1] < 0x90)
					|| (u[i] == 0xf4 && u[i + 1] > 0x8f))))
			return (ERR_BAD_INPUT);
		cp = (n == 1) ? u[i] : (uint32_t)(u[i] & (0xffu >> (n + 1)));
		for (k = 1; k < n; k++, cp = (cp << 6) | (u[i + k - 1] & 0x3f))
			if ((u[i + k] & 0xc0) != 0x80)
				return (ERR_BAD_INPUT);
		if (!XML_CH(cp))
			return (ERR_BAD_INPUT);
		i += n;
	}
	bom = s->pos;
	s->nuris = 9;
	for (i = 0; i < 9; i++)
		s->uris[i] = (t_uri){.str = INIT_NS[2 * i],
			.slen = (uint32_t)strlen(INIT_NS[2 * i]),
			.in_map = (i >= 1 && i <= 7), .pfx = INIT_NS[2 * i + 1],
			.plen = (uint32_t)strlen(INIT_NS[2 * i + 1])};
	r = 0;
	while (skip_ws(s) || (r = skip_comment_pi(s, s->pos == bom)) > 0)
		;
	if (r < 0 || s->pos + 1 >= s->len || s->xml[s->pos] != '<'
		|| s->xml[s->pos + 1] == '!' || s->xml[s->pos + 1] == '/')
		return (ERR_BAD_INPUT);
	e = read_start_tag(s);
	while (e == ERR_OK && s->depth > 0)
	{
		t_span	p;
		t_span	l;
		t_span	q;

		e = read_content(s);
		if (e != ERR_OK)
			return (e);
		if (s->pos + 1 < s->len && s->xml[s->pos + 1] == '/')
		{
			s->pos += 2;
			if (read_qname(s, &p, &l) != ERR_OK)
				return (ERR_BAD_INPUT);
			q = p.len ? (t_span){p.off, l.off + l.len - p.off} : l;
			skip_ws(s);
			s->depth--;
			if (s->pos >= s->len || s->xml[s->pos++] != '>'
				|| !SPAN_EQ(s, s->st_qname[s->depth], q))
				return (ERR_BAD_INPUT);
			s->nscope = s->st_scope[s->depth];
		}
		else
			e = read_start_tag(s);
	}
	if (e != ERR_OK)
		return (e);
	r = 0;
	while (skip_ws(s) || (r = skip_comment_pi(s, false)) > 0)
		;
	return ((r < 0 || s->pos != s->len)
		? ERR_BAD_INPUT : add_xmlns(s, (t_span){0, 0}, (t_span){0, 0}, NONE));
}

/* ---- shadow-* removal and ET serialisation ---- */

static void	strip_and_collect(t_svg *s, uint32_t idx)
{
	t_elem		*el;
	uint32_t	prev;
	uint32_t	cur;
	uint16_t	i;
	uint16_t	j;

	el = &s->elems[idx];
	for (i = 0; i <= el->attr_count; i++)
	{
		uint16_t	uid;
		t_uri		*u;

		uid = (i == 0) ? el->uri : (s->attrs_top - (el->attr_first + i))->uri;
		u = &s->uris[uid];
		if (uid == 0 || u->seen)
			continue ;
		u->seen = true;
		if (!u->in_map)
			u->plen = (uint32_t)snprintf((char *)(u->pfx = u->ns),
					sizeof(u->ns), "ns%u", (unsigned int)s->nout_ns);
		if (u->plen == 3 && !memcmp(u->pfx, "xml", 3))
			continue ;
		for (j = s->nout_ns++; j > 0; j--)
		{
			t_uri	*a;
			int		r;

			a = &s->uris[s->out_ns[j - 1]];
			r = memcmp(a->pfx, u->pfx, a->plen < u->plen ? a->plen : u->plen);
			if (r < 0 || (r == 0 && a->plen <= u->plen))
				break ;
			s->out_ns[j] = s->out_ns[j - 1];
		}
		s->out_ns[j] = uid;
	}
	if (!(el->uri != 0 && SPAN_IS(s, el->local, "defs")))
	{
		for (prev = NONE, cur = el->first_child; cur != NONE;)
		{
			uint32_t	next;

			next = s->elems[cur].next_sib;
			if (s->elems[cur].is_shadow)
				*(prev == NONE ? &el->first_child
						: &s->elems[prev].next_sib) = next;
			else
				prev = cur;
			cur = next;
		}
	}
	for (cur = el->first_child; cur != NONE; cur = s->elems[cur].next_sib)
		strip_and_collect(s, cur);
}

static void	put_qname(t_svg *s, const char *pre, uint16_t u, t_span loc)
{
	text_putf(&s->ser, "%s%.*s%s%.*s", pre, u ? (int)s->uris[u].plen : 0,
		u ? s->uris[u].pfx : "", (u && s->uris[u].plen) ? ":" : "",
		(int)loc.len, s->xml + loc.off);
}

static void	put_esc(t_text *t, const char *p, uint32_t n, bool attr)
{
	static const char	*const REP[7] = {
		"&amp;", "&lt;", "&gt;", "&quot;", "&#13;", "&#10;", "&#09;"
	};
	const char			*hit;
	uint32_t			i;
	uint32_t			s;

	if (attr)
		text_putn(t, "=\"", 2);
	for (s = 0, i = 0; i < n; i++)
	{
		hit = (p[i] != '\0') ? strchr("&<>\"\r\n\t", p[i]) : NULL;
		if (!hit || (!attr && hit - "&<>\"\r\n\t" >= 3))
			continue ;
		text_putn(t, p + s, i - s);
		text_put(t, REP[hit - "&<>\"\r\n\t"]);
		s = i + 1;
	}
	text_putn(t, p + s, n - s);
	if (attr)
		text_putn(t, "\"", 1);
}

static void	ser_elem(t_svg *s, uint32_t idx)
{
	t_elem		*el;
	t_uri		*u;
	t_attr		*a;
	uint16_t	i;
	uint32_t	c;

	el = &s->elems[idx];
	put_qname(s, "<", el->uri, el->local);
	for (i = 0; idx == 0 && i < s->nout_ns; i++)
	{
		u = &s->uris[s->out_ns[i]];
		text_putf(&s->ser, " xmlns%s%.*s", u->plen ? ":" : "",
			(int)u->plen, u->pfx);
		put_esc(&s->ser, u->str, u->slen, true);
	}
	for (i = 0; i < el->attr_count; i++)
	{
		a = s->attrs_top - (el->attr_first + i + 1);
		put_qname(s, " ", a->uri, a->local);
		put_esc(&s->ser, s->xml + a->val.off, a->val.len, true);
	}
	if (el->text.len == 0 && el->first_child == NONE)
		text_put(&s->ser, " />");
	else
	{
		text_putn(&s->ser, ">", 1);
		put_esc(&s->ser, s->xml + el->text.off, el->text.len, false);
		for (c = el->first_child; c != NONE; c = s->elems[c].next_sib)
			ser_elem(s, c);
		put_qname(s, "</", el->uri, el->local);
		text_putn(&s->ser, ">", 1);
	}
	put_esc(&s->ser, s->xml + el->tail.off, el->tail.len, false);
}

/* ---- zlib gunzip and gzip ---- */

static voidpf	z_alloc(voidpf opaque, uInt items, uInt size)
{
	t_svg	*s;
	size_t	n;

	s = opaque;
	n = ((size_t)items * (size_t)size + 7u) & ~(size_t)7u;
	return ((size && items > SIZE_MAX / size) || n > s->top - s->bot
		? Z_NULL : (s->xml + (s->top -= n)));
}

static void	z_free(voidpf opaque, voidpf address)
{
	(void)opaque;
	(void)address;
}

t_err	panelsvg_strip(const char *svgz, size_t len, t_text *work,
			t_text *out)
{
	static const uint8_t	HDR[10] = {31, 139, 8, 0, 0, 0, 0, 0, 2, 255};
	uintptr_t				b;
	uintptr_t				e;
	t_svg					*s;
	z_stream				zs;
	size_t					cap;
	uint32_t				trl[2];
	int						ret;
	t_err					err;

	/* 1. reset work, place t_svg at its start, and gunzip after it */
	if (work == NULL || work->data == NULL)
		return (ERR_NO_SPACE);
	work->len = 0;
	work->full = false;
	if (work->cap > 0)
		work->data[0] = '\0';
	if (svgz == NULL || len < 18 || len > PANELSVG_IN_MAX
		|| (unsigned char)svgz[0] != 0x1f || (unsigned char)svgz[1] != 0x8b)
		return (ERR_BAD_INPUT);
	b = ((uintptr_t)work->data + 7u) & ~(uintptr_t)7u;
	e = ((uintptr_t)(work->data + work->cap)) & ~(uintptr_t)7u;
	cap = (sizeof(t_svg) + 7u) & ~(size_t)7u;
	if (e <= b || e - b <= cap)
		return (ERR_NO_SPACE);
	s = (t_svg *)b;
	*s = (t_svg){.xml = (char *)(b + cap), .top = (size_t)(e - b) - cap};
	zs = (z_stream){.zalloc = z_alloc, .zfree = z_free, .opaque = s};
	ret = inflateInit2(&zs, 15 + 16);
	if (ret != Z_OK)
		return (ret == Z_MEM_ERROR ? ERR_NO_SPACE : ERR_BAD_INPUT);
	if (s->top <= 32768u)
		return (inflateEnd(&zs), ERR_NO_SPACE);
	cap = (s->top - 32768u > PANELSVG_XML_MAX + 1u)
		? (PANELSVG_XML_MAX + 1u) : (s->top - 32768u);
	s->bot = cap;
	zs.next_in = (Bytef *)(uintptr_t)svgz;
	zs.avail_in = (uInt)len;
	zs.next_out = (Bytef *)s->xml;
	zs.avail_out = (uInt)cap;
	ret = inflate(&zs, Z_FINISH);
	inflateEnd(&zs);
	if (zs.total_out > PANELSVG_XML_MAX)
		return (ERR_BAD_INPUT);
	if (ret == Z_MEM_ERROR || (ret != Z_STREAM_END && zs.avail_out == 0
			&& cap <= PANELSVG_XML_MAX))
		return (ERR_NO_SPACE);
	if (ret != Z_STREAM_END || zs.avail_in != 0)
		return (ERR_BAD_INPUT);
	/* 2. parse, strip shadow-* outside defs, and serialise as ET */
	s->len = (uint32_t)zs.total_out;
	s->bot = ((size_t)s->len + 7u) & ~(size_t)7u;
	if (s->bot > s->top)
		return (ERR_NO_SPACE);
	s->elems = (t_elem *)(s->xml + s->bot);
	s->attrs_top = (t_attr *)(s->xml + s->top);
	err = parse_xml(s);
	if (err != ERR_OK)
		return (err);
	strip_and_collect(s, 0);
	if (s->top <= s->bot)
		return (ERR_NO_SPACE);
	s->ser = text_init(s->xml + s->bot, s->top - s->bot);
	text_put(&s->ser, "<?xml version='1.0' encoding='utf-8'?>\n");
	ser_elem(s, 0);
	if (s->ser.full || out == NULL || out->data == NULL || out->full
		|| out->cap - 1 - out->len < 20)
		return (ERR_NO_SPACE);
	/* 3. pack the serialised XML with gzip (level 9, mtime 0, OS 255) */
	memmove(s->xml, s->ser.data, s->ser.len);
	s->bot = (s->ser.len + 7u) & ~(size_t)7u;
	zs = (z_stream){.zalloc = z_alloc, .zfree = z_free, .opaque = s};
	if (deflateInit2(&zs, 9, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY) != Z_OK)
		return (ERR_NO_SPACE);
	cap = out->len;
	memcpy(out->data + cap, HDR, 10);
	zs.next_in = (Bytef *)s->xml;
	zs.avail_in = (uInt)s->ser.len;
	zs.next_out = (Bytef *)(out->data + cap + 10);
	zs.avail_out = (uInt)(out->cap - 1 - cap - 18);
	ret = deflate(&zs, Z_FINISH);
	deflateEnd(&zs);
	if (ret != Z_STREAM_END)
		return (out->data[cap] = '\0', ERR_NO_SPACE);
	trl[0] = (uint32_t)crc32(crc32(0L, Z_NULL, 0),
			(const Bytef *)s->xml, (uInt)s->ser.len);
	trl[1] = (uint32_t)s->ser.len;
	for (b = 0; b < 8; b++)
		out->data[cap + 10 + zs.total_out + b]
			= (char)((trl[b >> 2] >> ((b & 3) * 8)) & 0xffu);
	out->len = cap + 18 + zs.total_out;
	out->data[out->len] = '\0';
	return (ERR_OK);
}
