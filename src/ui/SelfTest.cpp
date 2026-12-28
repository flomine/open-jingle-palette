// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "SelfTest.h"

#include "MainWindow.h"
#include "Settings.h"
#include "app/DataFolder.h"
#include "app/Log.h"
#include "audio/Decoder.h"

#include <QApplication>
#include <QFile>
#include <QIcon>
#include <QTemporaryDir>
#include <QTimer>
#include <QTranslator>

#include <cstdio>
#include <vector>

extern "C" {
#include <libavcodec/avcodec.h>
}

namespace ojp {

namespace {

class Report {
public:
    void check(bool ok, const QString &what)
    {
        m_text += (ok ? QStringLiteral("ok    ") : QStringLiteral("FAIL  ")) + what + QLatin1Char('\n');
        m_failed += ok ? 0 : 1;
    }

    int finish(const QString &file)
    {
        m_text += QStringLiteral("%1 failure(s)\n").arg(m_failed);
        std::fputs(m_text.toUtf8().constData(), stdout);
        std::fflush(stdout);
        if (!file.isEmpty()) {
            QFile out(file);
            if (!out.open(QIODevice::WriteOnly) || out.write(m_text.toUtf8()) < 0)
                return 2;
        }
        return m_failed == 0 ? 0 : 1;
    }

private:
    QString m_text;
    int m_failed = 0;
};

} // namespace

int runSelfTest(const QString &reportFile)
{
    qputenv("OJP_NULL_AUDIO", "1");
    Report report;
    QTemporaryDir folder;
    report.check(folder.isValid(), QStringLiteral("temporary folder"));
    if (!folder.isValid())
        return report.finish(reportFile);
    DataFolder::use(folder.path());
    log::start(Settings::logFolder());

    // The codecs behind the file formats that the program announces.
    const std::pair<AVCodecID, const char *> codecs[] = {
        {AV_CODEC_ID_MP3, "MP3"},       {AV_CODEC_ID_MP2, "MP2"},   {AV_CODEC_ID_VORBIS, "Vorbis"},
        {AV_CODEC_ID_OPUS, "Opus"},     {AV_CODEC_ID_FLAC, "FLAC"}, {AV_CODEC_ID_AAC, "AAC"},
        {AV_CODEC_ID_PCM_S16LE, "WAV"}, {AV_CODEC_ID_WMAV2, "WMA"}};
    for (const auto &[id, name] : codecs)
        report.check(avcodec_find_decoder(id) != nullptr, QStringLiteral("decoder %1").arg(QLatin1String(name)));

    const QString signal = Settings::builtinTimeSignal();
    Decoder decoder;
    std::vector<float> samples(1024 * Decoder::kChannels);
    report.check(decoder.open(signal.toStdString(), 48000) && decoder.read(samples.data(), 1024) > 0,
                 QStringLiteral("decoding the built-in time signal"));

    for (const char *language : {"fr", "it", "es", "de", "el", "hu", "pt_BR"}) {
        QTranslator translator;
        report.check(translator.load(QStringLiteral(":/i18n/openjp_%1.qm").arg(QLatin1String(language)))
                         && !translator.isEmpty(),
                     QStringLiteral("translation %1").arg(QLatin1String(language)));
    }

    report.check(!QIcon(QStringLiteral(":/resources/openjp.svg")).pixmap(64, 64).isNull(),
                 QStringLiteral("SVG icons"));

    {
        Settings settings;
        MainWindow window(settings);
        window.show();
        bool shown = false;
        // Looked at from inside the event loop: quitting closes the windows.
        QTimer::singleShot(500, &window, [&window, &shown] {
            shown = window.isVisible();
            QCoreApplication::quit();
        });
        QApplication::exec();
        report.check(shown, QStringLiteral("main window"));
        window.close();
    }
    log::stop();
    DataFolder::use(QString());
    return report.finish(reportFile);
}

} // namespace ojp
