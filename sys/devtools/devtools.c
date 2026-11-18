/* sys/devtools/devtools.c: one Runtime.evaluate per matching page over the
** DevTools protocol on 127.0.0.1, or the record of it.
** sys/devtools/CONTRACT.md */
#define _POSIX_C_SOURCE 200809L
#include "devtools_internal.h"
#include "../../core/text/text.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* B1: appends the line to the file in one write */
static t_err	record_line(const char *path, uint16_t port, const char *match,
			const char *expr)
{
	char	*line;
	int		len;
	int		fd;
	ssize_t	n;
	t_err	err;

	/* 1. the line, in memory the size of its parts */
	line = malloc(strlen(match) + strlen(expr) + 64);
	if (line == NULL)
		return (ERR_NO_SPACE);
	len = sprintf(line, "devtools 127.0.0.1:%u %s %s\n", (unsigned)port,
			match, expr);
	/* 2. one write at the end of the file */
	err = ERR_OK;
	fd = open(path, O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0644);
	if (fd < 0)
		err = ERR_IO;
	else
	{
		n = write(fd, line, (size_t)len);
		while (n < 0 && errno == EINTR)
			n = write(fd, line, (size_t)len);
		if (n != len || close(fd) != 0)
			err = ERR_IO;
	}
	free(line);
	return (err);
}

/* the JSON request of B3 into request (a buffer of DEVTOOLS_REQUEST_CAP) */
static t_err	request_build(const char *expr, char *buf, t_text *request)
{
	*request = text_init(buf, DEVTOOLS_REQUEST_CAP);
	text_put(request, "{\"id\":1,\"method\":\"Runtime.evaluate\","
		"\"params\":{\"expression\":");
	text_put_json(request, expr);
	text_put(request, "}}");
	if (request->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

/* B2, B4: the pages to talk to; none for any failure of the list */
static void	list_pages(const t_want *want, t_pagelist *list)
{
	char	req[128];
	t_text	buf;
	char	*mem;
	char	*body;
	int		fd;
	int64_t	deadline_ms;

	/* 1. GET the list, reading until the peer closes or Content-Length */
	list->count = 0;
	deadline_ms = devtools_now_ms() + DEVTOOLS_LIST_LIMIT_MS;
	mem = malloc(DEVTOOLS_HEAD_CAP + DEVTOOLS_BODY_CAP + 1);
	fd = devtools_net_open(want->port, deadline_ms);
	if (mem == NULL || fd < 0)
	{
		free(mem);
		if (fd >= 0)
			close(fd);
		return ;
	}
	buf = text_init(mem, DEVTOOLS_HEAD_CAP + DEVTOOLS_BODY_CAP + 1);
	snprintf(req, sizeof(req), "GET /json/list HTTP/1.1\r\n"
		"Host: 127.0.0.1:%u\r\nConnection: close\r\n\r\n",
		(unsigned)want->port);
	if (devtools_net_send(fd, req, strlen(req), deadline_ms)
		&& devtools_net_read_all(fd, &buf, deadline_ms))
	{
		/* 2. HTTP 200, a header that ends, and a body within its cap */
		body = strstr(mem, "\r\n\r\n");
		if (buf.len >= 13 && strncmp(mem, "HTTP/1.", 7) == 0
			&& strncmp(mem + 8, " 200", 4) == 0
			&& (mem[12] == ' ' || mem[12] == '\r') && body != NULL
			&& (size_t)(body + 4 - mem) <= DEVTOOLS_HEAD_CAP
			&& buf.len - (size_t)(body + 4 - mem) <= DEVTOOLS_BODY_CAP)
			devtools_json_pages(body + 4, buf.len - (size_t)(body + 4 - mem),
				want, list);
	}
	close(fd);
	free(mem);
}

t_err	devtools_evaluate(uint16_t port, const char *match, const char *expr,
			uint32_t *ok_pages)
{
	const char	*record;
	char		*buf;
	t_text		request;
	t_err		err;
	t_want		want;
	t_pagelist	list;
	uint32_t	i;

	/* 1. check the input at the edge */
	if (ok_pages == NULL)
		return (ERR_BAD_INPUT);
	*ok_pages = 0;
	if (match == NULL || expr == NULL)
		return (ERR_BAD_INPUT);
	/* 2. recording: write the line and connect to nothing (B1) */
	record = getenv("HUEWIRE_RECORD");
	if (record != NULL && record[0] != '\0')
	{
		if (strchr(match, '\n') != NULL || strchr(expr, '\n') != NULL)
			return (ERR_BAD_INPUT);
		return (record_line(record, port, match, expr));
	}
	/* 3. the request, then the pages, then one call to each (B2, B3) */
	buf = malloc(DEVTOOLS_REQUEST_CAP);
	if (buf == NULL)
		return (ERR_NO_SPACE);
	err = request_build(expr, buf, &request);
	if (err == ERR_OK)
	{
		want.port = port;
		want.match = match;
		list_pages(&want, &list);
		for (i = 0; i < list.count; i++)
			if (devtools_ws_call(&list.page[i], &request, devtools_now_ms()
					+ DEVTOOLS_PAGE_LIMIT_MS) == PAGE_OK)
				(*ok_pages)++;
	}
	free(buf);
	return (err);
}
