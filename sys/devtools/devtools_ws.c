/* sys/devtools/devtools_ws.c: one WebSocket request and its reply, just
** enough of RFC 6455 for DevTools. sys/devtools/CONTRACT.md B3 */
#define _GNU_SOURCE
#include "devtools_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include <unistd.h>

#define WS_KEY_BYTES 16
#define WS_MASK_BYTES 4
#define WS_HEAD_MAX 14
#define WS_FIN 0x80
#define WS_OP_TEXT 0x01
#define WS_MASKED 0x80

/* 16 bytes as 24 base64 characters and a NUL */
static void	base64_key(const uint8_t *in, char *out)
{
	static const char	DIGITS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
		"abcdefghijklmnopqrstuvwxyz0123456789+/";
	size_t				i;
	size_t				o;
	uint32_t			v;

	o = 0;
	for (i = 0; i < WS_KEY_BYTES; i += 3)
	{
		v = (uint32_t)in[i] << 16;
		if (i + 1 < WS_KEY_BYTES)
			v |= (uint32_t)in[i + 1] << 8;
		if (i + 2 < WS_KEY_BYTES)
			v |= in[i + 2];
		out[o++] = DIGITS[(v >> 18) & 63];
		out[o++] = DIGITS[(v >> 12) & 63];
		out[o++] = (i + 1 < WS_KEY_BYTES) ? DIGITS[(v >> 6) & 63] : '=';
		out[o++] = (i + 2 < WS_KEY_BYTES) ? DIGITS[v & 63] : '=';
	}
	out[o] = '\0';
}

/* reads one header block, a byte at a time so nothing after it is taken;
** false when it is over cap bytes or the peer stops */
static bool	read_head(int fd, char *buf, size_t cap, int64_t deadline_ms)
{
	size_t	len;

	len = 0;
	while (len + 1 < cap)
	{
		if (!devtools_net_read(fd, buf + len, 1, deadline_ms))
			return (false);
		len++;
		buf[len] = '\0';
		if (len >= 4 && memcmp(buf + len - 4, "\r\n\r\n", 4) == 0)
			return (true);
	}
	return (false);
}

/* the upgrade: sends the request, and true when the answer is 101 */
static bool	handshake(int fd, const t_page *page, const char *key,
			int64_t deadline_ms)
{
	char	req[DEVTOOLS_PATH_CAP + 256];
	char	head[DEVTOOLS_HEAD_CAP];
	char	*eol;
	char	*at;
	int		n;

	n = snprintf(req, sizeof(req),
			"GET %s HTTP/1.1\r\nHost: 127.0.0.1:%u\r\n"
			"Upgrade: websocket\r\nConnection: Upgrade\r\n"
			"Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n",
			page->path, (unsigned)page->port, key);
	if (n < 0 || (size_t)n >= sizeof(req)
		|| !devtools_net_send(fd, req, (size_t)n, deadline_ms)
		|| !read_head(fd, head, sizeof(head), deadline_ms))
		return (false);
	eol = strstr(head, "\r\n");
	at = strstr(head, " 101 ");
	return (at != NULL && at < eol);
}

/* the request as one masked text frame (the header, the mask, the masked
** bytes) into out, which holds WS_HEAD_MAX + request->len; its length */
static size_t	frame_build(const t_text *request, const uint8_t *mask,
			uint8_t *out)
{
	size_t	n;
	size_t	at;
	size_t	i;

	n = request->len;
	out[0] = WS_FIN | WS_OP_TEXT;
	at = 2;
	if (n < 126)
		out[1] = (uint8_t)(WS_MASKED | n);
	else if (n < 65536)
	{
		out[1] = WS_MASKED | 126;
		out[2] = (uint8_t)(n >> 8);
		out[3] = (uint8_t)n;
		at = 4;
	}
	else
	{
		out[1] = WS_MASKED | 127;
		for (i = 0; i < 8; i++)
			out[2 + i] = (uint8_t)((uint64_t)n >> (56 - 8 * i));
		at = 10;
	}
	memcpy(out + at, mask, WS_MASK_BYTES);
	at += WS_MASK_BYTES;
	for (i = 0; i < n; i++)
		out[at + i] = (uint8_t)request->data[i] ^ mask[i % WS_MASK_BYTES];
	return (at + n);
}

static bool	send_request(int fd, const t_text *request, const uint8_t *mask,
			int64_t deadline_ms)
{
	uint8_t	*frame;
	size_t	len;
	bool	sent;

	frame = malloc(WS_HEAD_MAX + request->len);
	if (frame == NULL)
		return (false);
	len = frame_build(request, mask, frame);
	sent = devtools_net_send(fd, (const char *)frame, len, deadline_ms);
	free(frame);
	return (sent);
}

/* one frame's header: its opcode and payload length. false for a frame
** B3 ends the page on: a fragment, a masked one, a close, one too big. */
static bool	frame_head(int fd, int64_t deadline_ms, int *opcode, size_t *len)
{
	uint8_t		h[8];
	uint64_t	n;
	size_t		size;
	size_t		i;

	if (!devtools_net_read(fd, (char *)h, 2, deadline_ms))
		return (false);
	*opcode = h[0] & 0x0f;
	n = h[1] & 0x7f;
	if (!(h[0] & WS_FIN) || (h[1] & WS_MASKED) || *opcode == 0
		|| *opcode == 8)
		return (false);
	if (n == 126 || n == 127)
	{
		size = 2;
		if (n == 127)
			size = 8;
		if (!devtools_net_read(fd, (char *)h, size, deadline_ms))
			return (false);
		n = 0;
		for (i = 0; i < size; i++)
			n = (n << 8) | h[i];
	}
	if (n > DEVTOOLS_FRAME_CAP)
		return (false);
	*len = (size_t)n;
	return (true);
}

/* reads frames into buf (DEVTOOLS_FRAME_CAP bytes) until the text frame
** whose id is 1: false when the page ends first. Other opcodes and other
** ids (events) are skipped. */
static bool	read_reply(int fd, char *buf, int64_t deadline_ms, bool *ok)
{
	int		opcode;
	size_t	len;
	bool	ours;

	while (1)
	{
		if (!frame_head(fd, deadline_ms, &opcode, &len)
			|| !devtools_net_read(fd, buf, len, deadline_ms))
			return (false);
		if (opcode != WS_OP_TEXT)
			continue ;
		if (!devtools_json_reply(buf, len, &ours, ok))
			return (false);
		if (ours)
			return (true);
	}
}

/* the exchange on a connected socket */
static t_page_result	exchange(int fd, const t_page *page,
			const t_text *request, int64_t deadline_ms)
{
	uint8_t	rnd[WS_KEY_BYTES + WS_MASK_BYTES];
	char	key[32];
	char	*buf;
	bool	done;
	bool	ok;

	/* 1. the random key and mask */
	if (getrandom(rnd, sizeof(rnd), 0) != (ssize_t)sizeof(rnd))
		return (PAGE_FAILED);
	base64_key(rnd, key);
	/* 2. upgrade, send the request, read until its reply */
	buf = malloc(DEVTOOLS_FRAME_CAP);
	if (buf == NULL)
		return (PAGE_FAILED);
	ok = false;
	done = handshake(fd, page, key, deadline_ms)
		&& send_request(fd, request, rnd + WS_KEY_BYTES, deadline_ms)
		&& read_reply(fd, buf, deadline_ms, &ok);
	free(buf);
	if (!done)
		return (PAGE_FAILED);
	if (ok)
		return (PAGE_OK);
	return (PAGE_NOT_OK);
}

t_page_result	devtools_ws_call(const t_page *page, const t_text *request,
					int64_t deadline_ms)
{
	int				fd;
	t_page_result	result;

	fd = devtools_net_open(page->port, deadline_ms);
	if (fd < 0)
		return (PAGE_FAILED);
	result = exchange(fd, page, request, deadline_ms);
	close(fd);
	return (result);
}
