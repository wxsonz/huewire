/* gui/bridge/session_bridge.cpp: sys/session for QML. Stubs until task
** 034 builds them (APP-10). gui/bridge/CONTRACT.md */
#include "session_bridge.h"

#include <cstring>

struct Session::Worker
{
};

Session::Session(QObject *parent)
	: QObject(parent), m_worker(nullptr)
{
	std::memset(&m_session, 0, sizeof(m_session));
}

Session::~Session()
{
	session_close(&m_session);
}

t_err	Session::open()
{
	return (ERR_NOT_BUILT);
}

const t_browse	*Session::browse() const
{
	return (&m_session.browse);
}

int	Session::startIndex() const
{
	return (0);
}

int	Session::count() const
{
	return (0);
}

QString	Session::status() const
{
	return (m_status);
}

void	Session::preview(int index, bool settled)
{
	(void)index;
	(void)settled;
}

void	Session::commit(int index)
{
	(void)index;
}

void	Session::cancel()
{
}
