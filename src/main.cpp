// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "ui/MainWindow.h"
#include "ui/Settings.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("OpenJinglePalette"));
    QApplication::setApplicationName(QStringLiteral("OpenJinglePalette"));
    QApplication::setApplicationDisplayName(QStringLiteral("Open Jingle Palette"));
    QApplication::setApplicationVersion(QStringLiteral(OJP_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("io.github.flomine.OpenJinglePalette"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/resources/openjp.svg")));

    ojp::Settings settings;

    // Interface language: user choice, or the system language.
    const QString language = settings.language();
    const QLocale locale = language.isEmpty() ? QLocale::system() : QLocale(language);
    QLocale::setDefault(locale);
    QTranslator qtTranslator;
    if (qtTranslator.load(locale, QStringLiteral("qtbase"), QStringLiteral("_"),
                          QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        QApplication::installTranslator(&qtTranslator);
    QTranslator appTranslator;
    if (appTranslator.load(locale, QStringLiteral("openjp"), QStringLiteral("_"), QStringLiteral(":/i18n")))
        QApplication::installTranslator(&appTranslator);

    ojp::theme::apply(app, ojp::theme::schemeFromName(settings.colourScheme()));

    ojp::MainWindow window(settings);
    window.show();
    return app.exec();
}
