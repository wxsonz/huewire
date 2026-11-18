/* sys/devtools/devtools_internal.h: what this folder's files share: the
** limits (CONTRACT.md B2-B5), the page list, and the files' functions. */
#ifndef DEVTOOLS_INTERNAL_H
# define DEVTOOLS_INTERNAL_H

# include "devtools.h"
# include "json/json.h"

# define DEVTOOLS_LIST_LIMIT_MS 1000
# define DEVTOOLS_PAGE_LIMIT_MS 3000
# define DEVTOOLS_BODY_CAP 262144
# define DEVTOOLS_FRAME_CAP 1048576
/* the JSON request, not in the contract: a longer one is ERR_NO_SPACE */
# define DEVTOOLS_REQUEST_CAP 262144
# define DEVTOOLS_HEAD_CAP 8192

/* how a page's exchange ended: B3, B6 */
typedef enum e_page_result
{
	PAGE_FAILED,
	PAGE_NOT_OK,
	PAGE_OK,
	PAGE_RESULT_COUNT
}	t_page_result;

/* devtools_net.c: 127.0.0.1 sockets that give up at a deadline */
int64_t	devtools_now_ms(void);
int		devtools_net_open(uint16_t port, int64_t deadline_ms);
bool	devtools_net_send(int fd, const char *buf, size_t len,
			int64_t deadline_ms);
bool	devtools_net_read(int fd, char *buf, size_t len, int64_t deadline_ms);
/* reads into buf (up to cap - 1 bytes, then a NUL) until the peer
** closes, or until the body has the head's Content-Length bytes (then
** buf->len ends there); false when the deadline passes, on an error, when
** the Content-Length does not fit, or when more would come. buf->len is
** what was read. */
bool	devtools_net_read_all(int fd, t_text *buf, int64_t deadline_ms);

/* devtools_ws.c: one WebSocket request and its reply */
/* sends request (the JSON text) to the page; PAGE_OK when the reply's
** value is "ok" */
t_page_result	devtools_ws_call(const t_page *page, const t_text *request,
					int64_t deadline_ms);

#endif
