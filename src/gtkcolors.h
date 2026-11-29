// SPDX-License-Identifier: LGPL-2.1-or-later

#ifndef GTKCOLORS_H
#define GTKCOLORS_H

#include <QtCore/QFileSystemWatcher>
#include <QtCore/QHash>
#include <QtCore/QTimer>
#include <QtGui/QColor>

class GtkColors : public QObject
{
    Q_OBJECT

public:
    struct HeaderColors
    {
        QColor background;
        QColor backdrop;
        QColor foreground;
        QColor border;
        QColor windowBackground;
    };

    static GtkColors *instance();
    HeaderColors headerColors(bool dark) const;
    bool prefersDark() const { return m_prefersDark; }

Q_SIGNALS:
    void changed();

private:
    explicit GtkColors(QObject *parent);
    void reload();

    QFileSystemWatcher m_watcher;
    QTimer m_reloadTimer;
    QHash<QString, QString> m_lightColors;
    QHash<QString, QString> m_darkColors;
    bool m_prefersDark = false;
};

#endif // GTKCOLORS_H
