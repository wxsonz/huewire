/* gui/bridge/session_bridge.cpp: sys/session for QML. One worker thread
** runs every call; results come back to the GUI thread by queued calls.
** gui/bridge/CONTRACT.md */
#include "session_bridge.h"

#include <QMetaObject>
#include <QMutex>
#include <QMutexLocker>
#include <QThread>
#include <QWaitCondition>

#include <algorithm>
#include <cstring>
#include <deque>

extern "C" {
# include "../../core/text/text.h"
}

#define LOG_OUT_CAP 16384
#define LOG_ERR_CAP 4096

/* the first line of an err buffer: what `status` shows */
static QString	first_line(const char *err)
{
	return (QString::fromUtf8(err).section('\n', 0, 0));
}

/* the mark op name QML passes, or false on an unknown string */
static bool	parse_mark_op(const QString &op, t_mark_op *out)
{
	if (op == "fav")
		*out = MARK_OP_FAV;
	else if (op == "unfav")
		*out = MARK_OP_UNFAV;
	else if (op == "hide")
		*out = MARK_OP_HIDE;
	else if (op == "unhide")
		*out = MARK_OP_UNHIDE;
	else
		return (false);
	return (true);
}

/* one call waiting for the worker */
struct Job
{
	enum Kind { Preview, Commit, Cancel, Mark };

	Kind		kind;
	int			index;
	bool		settled;
	t_mark_op	op;
};

struct Session::Worker : public QThread
{
	explicit Worker(Session *owner) : m_owner(owner), m_stop(false) {}

	/* queue a call: waiting previews go, a newer call never waits behind
	** an older preview */
	void	push(const Job &job)
	{
		QMutexLocker	lock(&m_mutex);

		m_queue.erase(std::remove_if(m_queue.begin(), m_queue.end(),
			[](const Job &j) { return (j.kind == Job::Preview); }),
			m_queue.end());
		m_queue.push_back(job);
		m_wake.wakeOne();
	}

	/* run what is queued, then end */
	void	finish()
	{
		{
			QMutexLocker	lock(&m_mutex);

			m_stop = true;
			m_wake.wakeOne();
		}
		wait();
	}

	void	run() override
	{
		Job	job;

		for (;;)
		{
			/* 1. the oldest call, or the end */
			{
				QMutexLocker	lock(&m_mutex);

				while (m_queue.empty() && !m_stop)
					m_wake.wait(&m_mutex);
				if (m_queue.empty())
					return ;
				job = m_queue.front();
				m_queue.pop_front();
			}
			/* 2. the call, with no lock held */
			call(job);
		}
	}

	/* one sys/session call; its result goes to the GUI thread */
	void	call(const Job &job)
	{
		char		out[LOG_OUT_CAP];
		char		err[LOG_ERR_CAP];
		t_apply_log	log;
		t_err		e;
		QString		line;
		bool		ends;
		bool		marked;
		int			idx;

		/* 1. the call, into buffers of its own */
		out[0] = '\0';
		err[0] = '\0';
		log.out = text_init(out, sizeof(out));
		log.err = text_init(err, sizeof(err));
		log.reload_failed = false;
		if (job.kind == Job::Preview)
			e = session_preview(&m_owner->m_session, uint32_t(job.index),
				job.settled ? TIER_SETTLED : TIER_LIVE, &log);
		else if (job.kind == Job::Commit)
			e = session_commit(&m_owner->m_session, uint32_t(job.index),
				&log);
		else if (job.kind == Job::Cancel)
			e = session_cancel(&m_owner->m_session, &log);
		else
			e = session_mark(&m_owner->m_session, uint32_t(job.index),
				job.op);
		/* 2. status, marked and finished, on the GUI thread */
		line = first_line(err);
		if (job.kind == Job::Mark && e != ERR_OK)
		{
			if (e == ERR_NO_SPACE)
				line = QStringLiteral("huewire: marks: full");
			else if (e == ERR_BAD_INPUT && (job.index < 0 || uint32_t(
					job.index) >= m_owner->m_session.browse.count))
				line = QStringLiteral(
					"huewire: session: theme index out of range");
			else
				line = QStringLiteral(
					"huewire: marks: refused, unreadable or unwritable");
		}
		ends = (job.kind == Job::Commit || job.kind == Job::Cancel);
		marked = (job.kind == Job::Mark && e == ERR_OK);
		idx = job.index;
		QMetaObject::invokeMethod(m_owner,
			[o = m_owner, line, ends, marked, idx, e]()
			{
				if (o->m_status != line)
				{
					o->m_status = line;
					emit o->statusChanged();
				}
				if (marked)
					emit o->marked(idx);
				if (ends)
					emit o->finished(e == ERR_OK);
			}, Qt::QueuedConnection);
	}

	Session				*m_owner;
	QMutex				m_mutex;
	QWaitCondition		m_wake;
	std::deque<Job>		m_queue;
	bool				m_stop;
};

Session::Session(QObject *parent)
	: QObject(parent), m_worker(new Worker(this))
{
	std::memset(&m_session, 0, sizeof(m_session));
	m_worker->start();
}

Session::~Session()
{
	m_worker->finish();
	delete m_worker;
	session_close(&m_session);
}

t_err	Session::open()
{
	char		out[LOG_OUT_CAP];
	char		err[LOG_ERR_CAP];
	t_apply_log	log;
	t_err		e;

	/* 1. open; the error line, or the count, is the status */
	out[0] = '\0';
	err[0] = '\0';
	log.out = text_init(out, sizeof(out));
	log.err = text_init(err, sizeof(err));
	log.reload_failed = false;
	e = session_open(&m_session, &log);
	if (e == ERR_OK)
		m_status = QString::number(m_session.browse.count) + " themes";
	else
		m_status = first_line(err);
	emit statusChanged();
	return (e);
}

const t_browse	*Session::browse() const
{
	return (&m_session.browse);
}

int	Session::startIndex() const
{
	return (int(m_session.start_index));
}

int	Session::count() const
{
	return (int(m_session.browse.count));
}

QString	Session::status() const
{
	return (m_status);
}

void	Session::preview(int index, bool settled)
{
	m_worker->push({Job::Preview, index, settled, MARK_OP_FAV});
}

void	Session::commit(int index)
{
	m_worker->push({Job::Commit, index, false, MARK_OP_FAV});
}

void	Session::cancel()
{
	m_worker->push({Job::Cancel, 0, false, MARK_OP_FAV});
}

/* B5: a mark on row index, on the worker */
void	Session::mark(int index, const QString &op)
{
	t_mark_op	parsed;

	if (!parse_mark_op(op, &parsed))
	{
		if (m_status != "huewire: unknown mark op")
		{
			m_status = QStringLiteral("huewire: unknown mark op");
			emit statusChanged();
		}
		return ;
	}
	m_worker->push({Job::Mark, index, false, parsed});
}
