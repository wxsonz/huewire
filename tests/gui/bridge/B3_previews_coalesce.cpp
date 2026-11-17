/* B3: 50 previews queued fast run fewer than 50 times and the last one
** always runs; the GUI thread is never blocked over 16 ms by a call.
** gui/bridge/CONTRACT.md */
#include "bridge_test.h"

#define THEMES 50

/* how many times the record says tmux was told to reload */
static int	reloads(const QString &root)
{
	return (bt_read(root + "/record").count("tmux source-file"));
}

int	main(int argc, char **argv)
{
	QCoreApplication	app(argc, argv);
	QTemporaryDir		tmp;
	QString				root = tmp.path() + "/root";
	QString				share = tmp.path() + "/share";
	QString				conf = root + "/config/tmux/huewire.conf";
	QByteArray			got;
	qint64				worst_ns = 0;
	int					runs;

	for (int i = 0; i < THEMES; i++)
		bt_theme(share, QString("theme-%1").arg(i, 2, 10, QChar('0')),
			QString("#%1%2%3").arg(i * 5, 2, 16, QChar('0'))
				.arg(0x20, 2, 16).arg(0x30, 2, 16),
			"#e0e0e0", "#4080c0");
	bt_env(root, share);
	bt_config(root, "\"tmux\"", "");
	/* 1. fifty previews, each call timed; the destructor then waits for
	** the worker, so every call that was going to run has run */
	{
		Session	s;

		BT_CHECK(s.open() == ERR_OK && s.count() == THEMES, "open");
		for (int i = 0; i < THEMES; i++)
		{
			QElapsedTimer	t;

			t.start();
			s.preview(i, false);
			worst_ns = qMax(worst_ns, t.nsecsElapsed());
		}
	}
	runs = reloads(root);
	fprintf(stderr, "B3: %d runs of %d previews, worst call %lld us\n", runs,
		THEMES, (long long)worst_ns / 1000);
	BT_CHECK(runs >= 1 && runs < THEMES, "fewer than 50 runs, at least one");
	BT_CHECK(worst_ns < 16 * 1000 * 1000, "no call blocks over 16 ms");
	/* 2. the last preview ran: tmux's file is what a direct preview of the
	** last theme writes */
	got = bt_read(conf);
	BT_CHECK(!got.isEmpty(), "tmux's file is written");
	QFile::remove(conf);
	{
		t_session	ds;
		BtLog		log;

		BT_CHECK(session_open(&ds, &log.log) == ERR_OK, "session_open");
		BT_CHECK(session_preview(&ds, THEMES - 1, TIER_LIVE, &log.log)
			== ERR_OK, "direct preview of the last");
		session_close(&ds);
	}
	BT_CHECK(bt_read(conf) == got, "the last preview is the one that ran");
	return (bt_done());
}
