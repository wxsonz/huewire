/* gui/bridge/theme_model.h: every theme of a t_browse as a list QML
** shows. gui/bridge/CONTRACT.md */
#ifndef THEME_MODEL_H
# define THEME_MODEL_H

# include <QAbstractListModel>

# include <vector>

extern "C" {
# include "../../sys/browse/browse.h"
}

class ThemeModel : public QAbstractListModel
{
	Q_OBJECT

public:
	enum Role
	{
		NameRole = Qt::UserRole + 1,
		BackgroundRole,
		ForegroundRole,
		AnsiRole,
		DarkRole,
		GroupRole,
		MarkRole
	};

	explicit ThemeModel(const t_browse *browse, QObject *parent = nullptr);
	int rowCount(const QModelIndex &parent = QModelIndex()) const override;
	QVariant data(const QModelIndex &index, int role) const override;
	QHash<int, QByteArray> roleNames() const override;
	void markChanged(int row);

private:
	const t_browse		*m_browse;
	std::vector<bool>	m_fav_group;
};

#endif
