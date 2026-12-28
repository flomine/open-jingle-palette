// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "app/DataFolder.h"
#include "app/Log.h"
#include "ui/MainWindow.h"
#include "ui/SelfTest.h"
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
    QApplication::setDesktopFileName(QStringLiteral("io.github.flomine.open-jingle-palette"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/resources/openjp.svg")));

    // "--self-test" or "--self-test=report.txt": see ui/SelfTest.h.
    const QStringList arguments = app.arguments();
    for (const QString &argument : arguments) {
        if (argument == QLatin1String("--self-test") || argument.startsWith(QLatin1String("--self-test=")))
            return ojp::runSelfTest(argument.section(QLatin1Char('='), 1));
    }

    // A data folder next to the program replaces the folders of the computer.
    ojp::DataFolder::use(ojp::DataFolder::find(ojp::DataFolder::programFolder(
        QApplication::applicationDirPath(), qEnvironmentVariable("APPIMAGE"), qEnvironmentVariable("APPDIR"))));
    ojp::Settings::fillDataFolder();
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

    ojp::log::setDetailed(settings.detailedLog());
    ojp::log::start(ojp::Settings::logFolder());
    ojp::log::info(QStringLiteral("Interface language: %1, colour scheme: %2")
                       .arg(language.isEmpty() ? QStringLiteral("system (%1)").arg(locale.name()) : language,
                            settings.colourScheme()));

    if (ojp::DataFolder::isUsed())
        ojp::log::info(QStringLiteral("Data folder: %1").arg(ojp::DataFolder::path()));

    ojp::MainWindow window(settings);
    window.show();
    window.askAboutFeatures();
    const int result = app.exec();
    ojp::log::stop();
    return result;
}
