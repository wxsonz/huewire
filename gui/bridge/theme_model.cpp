/* gui/bridge/theme_model.cpp: a t_browse as a list model. Stubs until
** task 034 builds them (APP-10). gui/bridge/CONTRACT.md */
#include "theme_model.h"

ThemeModel::ThemeModel(const t_browse *browse, QObject *parent)
	: QAbstractListModel(parent), m_browse(browse)
{
}

int	ThemeModel::rowCount(const QModelIndex &parent) const
{
	(void)parent;
	return (0);
}

QVariant	ThemeModel::data(const QModelIndex &index, int role) const
{
	(void)index;
	(void)role;
	return (QVariant());
}

QHash<int, QByteArray>	ThemeModel::roleNames() const
{
	return (QHash<int, QByteArray>());
}
