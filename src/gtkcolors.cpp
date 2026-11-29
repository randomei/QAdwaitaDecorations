// SPDX-License-Identifier: LGPL-2.1-or-later

#include "gtkcolors.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QPointer>
#include <QtCore/QRegularExpression>
#include <QtCore/QSet>
#include <QtCore/QSettings>
#include <QtCore/QStandardPaths>
#include <QtCore/QUrl>
#include <QtCore/QtMath>

#include <utility>

namespace {

using Declarations = QHash<QString, QString>;

enum Scheme { Light = 1, Dark = 2, Both = Light | Dark };

struct Stylesheet
{
    Declarations light;
    Declarations dark;
    QSet<QString> paths;
    QSet<QString> imports;

    void define(int schemes, const QString &name, const QString &value)
    {
        if (schemes & Light)
            light.insert(name, value);
        if (schemes & Dark)
            dark.insert(name, value);
    }

    void readFile(const QString &path, int schemes);
    void readRules(const QString &css, const QDir &directory, int schemes, int depth = 0);
};

void Stylesheet::readFile(const QString &path, int schemes)
{
    const QFileInfo info(path);
    paths.insert(path);
    const QString canonical = info.canonicalFilePath();
    if (canonical.isEmpty() || !info.isFile() || imports.contains(canonical)
        || imports.size() >= 32)
        return;

    paths.insert(canonical);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;

    // Preserve quoted strings while removing CSS comments.
    static const QRegularExpression comments(QStringLiteral(
            R"css(("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')(*SKIP)(*F)|/\*[\s\S]*?(?:\*/|$))css"));
    QString css = QString::fromUtf8(file.readAll());
    css.replace(comments, QStringLiteral(" "));
    imports.insert(canonical);
    readRules(css, info.absoluteDir(), schemes);
    imports.remove(canonical);
}

void Stylesheet::readRules(const QString &css, const QDir &directory, int schemes, int depth)
{
    if (depth >= 16)
        return;

    static const QRegularExpression tokens(
            QStringLiteral(R"css("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[{}();])css"));
    static const QRegularExpression importRule(
            QStringLiteral(
                    R"css(^@import\s+(?:"([^"]+)"|'([^']+)'|url\(\s*(?:"([^"]+)"|'([^']+)'|([^"'\s)]+))\s*\))$)css"),
            QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression namedColor(
            QStringLiteral(R"css(^@define-color\s+([\w-]+)\s+([\s\S]+)$)css"));
    static const QRegularExpression declaration(
            QStringLiteral(R"css((?:^|;)\s*(--[\w-]+)\s*:\s*([^;]+))css"));
    static const QRegularExpression colorScheme(
            QStringLiteral(R"css(^@media\s*\(\s*prefers-color-scheme\s*:\s*(dark|light)\s*\)$)css"),
            QRegularExpression::CaseInsensitiveOption);

    int start = 0;
    int parentheses = 0;
    auto matches = tokens.globalMatch(css);
    while (matches.hasNext()) {
        const auto token = matches.next();
        const QChar character = css.at(token.capturedStart());
        if (character == QLatin1Char('('))
            ++parentheses;
        else if (character == QLatin1Char(')') && parentheses > 0)
            --parentheses;
        if (parentheses > 0)
            continue;

        const QString prefix = css.mid(start, token.capturedStart() - start).trimmed();
        if (character == QLatin1Char(';')) {
            start = token.capturedEnd();
            const auto import = importRule.match(prefix);
            if (import.hasMatch()) {
                const QString target = import.captured(import.lastCapturedIndex());
                const QUrl url(target);
                if (url.isLocalFile())
                    readFile(QDir::cleanPath(url.toLocalFile()), schemes);
                else if (url.scheme().isEmpty() && url.host().isEmpty())
                    readFile(QDir::cleanPath(directory.absoluteFilePath(target)), schemes);
            }
            const auto color = namedColor.match(prefix);
            if (color.hasMatch())
                define(schemes, QLatin1Char('@') + color.captured(1), color.captured(2).trimmed());
        } else if (character == QLatin1Char('{')) {
            int blocks = 1;
            int arguments = 0;
            QRegularExpressionMatch end;
            while (matches.hasNext() && blocks > 0) {
                end = matches.next();
                const QChar delimiter = css.at(end.capturedStart());
                if (delimiter == QLatin1Char('('))
                    ++arguments;
                else if (delimiter == QLatin1Char(')') && arguments > 0)
                    --arguments;
                if (arguments > 0)
                    continue;
                if (delimiter == QLatin1Char('{'))
                    ++blocks;
                else if (delimiter == QLatin1Char('}'))
                    --blocks;
            }
            if (blocks != 0)
                return;

            start = end.capturedEnd();
            const QString body =
                    css.mid(token.capturedEnd(), end.capturedStart() - token.capturedEnd());
            const auto media = colorScheme.match(prefix);
            if (media.hasMatch()) {
                const int scheme =
                        media.captured(1).compare(QLatin1String("dark"), Qt::CaseInsensitive) == 0
                        ? Dark
                        : Light;
                if (schemes & scheme)
                    readRules(body, directory, scheme, depth + 1);
            } else if (prefix == QLatin1String(":root")) {
                auto definitions = declaration.globalMatch(body);
                while (definitions.hasNext()) {
                    const auto value = definitions.next();
                    define(schemes, value.captured(1), value.captured(2).trimmed());
                }
            }
        }
    }
}

QColor parseColor(const QString &value, const Declarations &colors, const Declarations &defaults,
                  int depth);

QColor resolveColor(const QString &name, const Declarations &colors, const Declarations &defaults,
                    int depth = 0)
{
    if (depth >= 32)
        return { };

    return parseColor(colors.value(name, defaults.value(name)), colors, defaults, depth + 1);
}

QColor parseColor(const QString &value, const Declarations &colors, const Declarations &defaults,
                  int depth)
{
    if (depth >= 32)
        return { };

    static const QRegularExpression variable(
            QStringLiteral(R"css(^var\(\s*(--[\w-]+)\s*(?:,\s*([\s\S]+))?\)$)css"));
    const auto reference = variable.match(value);
    if (reference.hasMatch()) {
        const QColor resolved = resolveColor(reference.captured(1), colors, defaults, depth);
        return resolved.isValid()
                ? resolved
                : parseColor(reference.captured(2).trimmed(), colors, defaults, depth + 1);
    }
    if (value.startsWith(QLatin1Char('@')))
        return resolveColor(value, colors, defaults, depth);

    if (value.startsWith(QLatin1Char('#'))) {
        QString hex = value.mid(1);
        if (hex.size() == 3 || hex.size() == 4) {
            QString expanded;
            for (const QChar digit : hex) {
                expanded += digit;
                expanded += digit;
            }
            hex = expanded;
        }

        static const QRegularExpression digits(QStringLiteral("^[0-9a-fA-F]+$"));
        if ((hex.size() != 6 && hex.size() != 8) || !digits.match(hex).hasMatch())
            return { };
        if (hex.size() == 8) // CSS places alpha after RGB, while QColor expects it first.
            hex = hex.right(2) + hex.left(6);
        return QColor(QLatin1Char('#') + hex);
    }

    static const QRegularExpression rgb(QStringLiteral(R"css(^rgba?\(([^()]*)\)$)css"),
                                        QRegularExpression::CaseInsensitiveOption);
    const auto function = rgb.match(value);
    if (function.hasMatch()) {
        static const QRegularExpression separators(QStringLiteral("[\\s,/]+"));
        const QStringList components = function.captured(1).trimmed().split(separators);
        if (components.size() != 3 && components.size() != 4)
            return { };

        qreal channels[] = { 0, 0, 0, 1 };
        for (int i = 0; i < components.size(); ++i) {
            QString component = components.at(i);
            const bool percent = component.endsWith(QLatin1Char('%'));
            if (percent)
                component.chop(1);
            bool valid;
            const qreal number = component.toDouble(&valid);
            if (!valid || !qIsFinite(number))
                return { };
            channels[i] = qBound(qreal(0), number / (percent ? 100 : i == 3 ? 1 : 255), qreal(1));
        }
        return QColor::fromRgbF(channels[0], channels[1], channels[2], channels[3]);
    }

    return QColor(value);
}

void watchPath(const QString &path, QSet<QString> &watched)
{
    const QFileInfo info(path);
    if (info.isFile())
        watched.insert(info.canonicalFilePath());

    // Watch the parent as well as the file so atomic saves can replace the watched inode.
    QString directory = info.absolutePath();
    while (!QFileInfo(directory).isDir())
        directory = QFileInfo(directory).absolutePath();
    watched.insert(QFileInfo(directory).canonicalFilePath());

    const QString parent = QFileInfo(directory).absolutePath();
    if (parent != directory) {
        const QString canonicalParent = QFileInfo(parent).canonicalFilePath();
        if (!canonicalParent.isEmpty())
            watched.insert(canonicalParent);
    }
}

} // namespace

GtkColors *GtkColors::instance()
{
    static QPointer<GtkColors> colors;
    if (!colors)
        colors = new GtkColors(QCoreApplication::instance());
    return colors;
}

GtkColors::GtkColors(QObject *parent) : QObject(parent)
{
    m_reloadTimer.setSingleShot(true);
    m_reloadTimer.setInterval(100);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_reloadTimer.start(); });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this,
            [this] { m_reloadTimer.start(); });
    connect(&m_reloadTimer, &QTimer::timeout, this, &GtkColors::reload);
    reload();
}

void GtkColors::reload()
{
    const QDir config(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation));
    const QString settingsPath = config.filePath(QStringLiteral("gtk-4.0/settings.ini"));
    Stylesheet style;
    style.readFile(config.filePath(QStringLiteral("gtk-4.0/gtk.css")), Both);
    style.paths.insert(settingsPath);
    const QString canonicalSettings = QFileInfo(settingsPath).canonicalFilePath();
    if (!canonicalSettings.isEmpty())
        style.paths.insert(canonicalSettings);

    QSet<QString> watched;
    for (const auto &path : style.paths)
        watchPath(path, watched);

    const QStringList files = m_watcher.files();
    const QStringList directories = m_watcher.directories();
    const QStringList paths = files + directories;
    const QSet<QString> current(paths.cbegin(), paths.cend());
    if (current != watched) {
        const auto obsolete = (current - watched).values();
        const auto added = (watched - current).values();
        if (!obsolete.isEmpty())
            m_watcher.removePaths(obsolete);
        if (!added.isEmpty())
            m_watcher.addPaths(added);
    }

    QSettings settings(settingsPath, QSettings::IniFormat);
    settings.sync();
    const bool prefersDark =
            settings.value(QStringLiteral("Settings/gtk-application-prefer-dark-theme")).toBool();
    if (style.light == m_lightColors && style.dark == m_darkColors && prefersDark == m_prefersDark)
        return;

    m_lightColors = std::move(style.light);
    m_darkColors = std::move(style.dark);
    m_prefersDark = prefersDark;
    Q_EMIT changed();
}

GtkColors::HeaderColors GtkColors::headerColors(bool dark) const
{
    const Declarations &colors = dark ? m_darkColors : m_lightColors;
    const Declarations defaults = {
        { QStringLiteral("--window-bg-color"), QStringLiteral("@window_bg_color") },
        { QStringLiteral("--headerbar-bg-color"), QStringLiteral("@headerbar_bg_color") },
        { QStringLiteral("--headerbar-backdrop-color"),
          QStringLiteral("@headerbar_backdrop_color") },
        { QStringLiteral("--headerbar-fg-color"), QStringLiteral("@headerbar_fg_color") },
        { QStringLiteral("--headerbar-border-color"), QStringLiteral("@headerbar_border_color") },
        { QStringLiteral("@window_bg_color"),
          dark ? QStringLiteral("#222226") : QStringLiteral("#fafafb") },
        { QStringLiteral("@headerbar_bg_color"),
          dark ? QStringLiteral("#2e2e32") : QStringLiteral("#ffffff") },
        { QStringLiteral("@headerbar_backdrop_color"), QStringLiteral("var(--window-bg-color)") },
        { QStringLiteral("@headerbar_fg_color"),
          dark ? QStringLiteral("#ffffff") : QStringLiteral("rgb(0 0 6 / 80%)") },
    };
    const auto colorWithDefault = [&](const QString &name) {
        const QColor resolved = resolveColor(name, colors, defaults);
        return resolved.isValid() ? resolved : resolveColor(name, { }, defaults);
    };

    const QColor window = colorWithDefault(QStringLiteral("--window-bg-color"));
    QColor backdrop = resolveColor(QStringLiteral("--headerbar-backdrop-color"), colors, defaults);
    if (!backdrop.isValid())
        backdrop = window;

    const QString foregroundName = QStringLiteral("--headerbar-fg-color");
    QColor border = resolveColor(QStringLiteral("--headerbar-border-color"), colors, defaults);
    if (!border.isValid()
        && (colors.contains(foregroundName)
            || colors.contains(QStringLiteral("@headerbar_fg_color")))) {
        border = resolveColor(foregroundName, colors, defaults);
    }

    return { colorWithDefault(QStringLiteral("--headerbar-bg-color")), backdrop,
             colorWithDefault(foregroundName), border, window };
}
