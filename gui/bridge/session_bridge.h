/* gui/bridge/session_bridge.h: sys/session for QML; every call runs off
** the GUI thread (APP-5). gui/bridge/CONTRACT.md */
#ifndef SESSION_BRIDGE_H
# define SESSION_BRIDGE_H

# include <QObject>
# include <QString>

extern "C" {
# include "../../sys/session/session.h"
}

class Session : public QObject
{
	Q_OBJECT
	Q_PROPERTY(int startIndex READ startIndex CONSTANT)
	Q_PROPERTY(int count READ count CONSTANT)
	Q_PROPERTY(QString status READ status NOTIFY statusChanged)

public:
	explicit Session(QObject *parent = nullptr);
	~Session() override;
	t_err open();
	const t_browse *browse() const;
	int startIndex() const;
	int count() const;
	QString status() const;
	Q_INVOKABLE void preview(int index, bool settled);
	Q_INVOKABLE void commit(int index);
	Q_INVOKABLE void cancel();
	Q_INVOKABLE void mark(int index, const QString &op);

signals:
	void statusChanged();
	void finished(bool ok);
	void marked(int index);

private:
	struct Worker;
	t_session	m_session;
	QString		m_status;
	Worker		*m_worker;
};

#endif
