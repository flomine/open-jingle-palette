// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// The audio output against real sound cards, as far as a sound server can play
// them: several cards, a card with eight channels, several outputs, a card that is
// unplugged.
// Skipped unless run through tools/testing/with-virtual-cards.sh.

#include "TestUtils.h"
#include "app/Player.h"
#include "audio/Engine.h"
#include "model/Palette.h"

#include <QElapsedTimer>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>

using namespace ojp;

namespace {

QString pactl(const QStringList &arguments)
{
    QProcess process;
    process.start(QStringLiteral("pactl"), arguments);
    process.waitForFinished(5000);
    return QString::fromUtf8(process.readAllStandardOutput()).trimmed();
}

// The loudest sample that reaches a card, listened to for a moment: on all its channels,
// or on the stereo pair that starts at `firstChannel` of a card of eight channels.
float peakOn(const QString &card, int firstChannel = -1, int milliseconds = 600)
{
    const int channels = firstChannel < 0 ? 2 : 8;
    QProcess record;
    QStringList layout{QStringLiteral("--channels=%1").arg(channels)};
    if (channels == 8) // in the order of the card: the recorder has another one by default
        layout << QStringLiteral("--channel-map=front-left,front-right,rear-left,rear-right,"
                                 "front-center,lfe,side-left,side-right");
    record.start(QStringLiteral("parec"), QStringList{QStringLiteral("--device=") + card + QStringLiteral(".monitor"),
                                           QStringLiteral("--format=float32le"), QStringLiteral("--rate=48000"),
                                           QStringLiteral("--latency-msec=50")}
                                              + layout);
    if (!record.waitForStarted(2000))
        return -1.0f;
    // Count from the first samples received: the recorder takes a while to start.
    QByteArray data;
    QElapsedTimer timer;
    timer.start();
    qint64 first = -1;
    while (timer.elapsed() < 5000 && (first < 0 || timer.elapsed() - first < milliseconds)) {
        record.waitForReadyRead(50);
        data += record.readAllStandardOutput();
        if (first < 0 && !data.isEmpty())
            first = timer.elapsed();
    }
    record.kill();
    record.waitForFinished(2000);
    const auto *samples = reinterpret_cast<const float *>(data.constData());
    float peak = 0.0f;
    for (qsizetype i = 0; i < data.size() / qsizetype(sizeof(float)); ++i) {
        const int channel = int(i % channels);
        if (firstChannel < 0 || channel == firstChannel || channel == firstChannel + 1)
            peak = std::max(peak, std::abs(samples[i]));
    }
    qInfo("%s: %lld bytes, peak %.3f", qPrintable(card), static_cast<long long>(data.size()), double(peak));
    return peak;
}

bool hasCard(const char *name)
{
    const auto devices = Engine::playbackDevices();
    return std::find(devices.begin(), devices.end(), name) != devices.end();
}

// Takes a card away, as when it is unplugged.
bool unplug(const QString &card)
{
    const QStringList modules = pactl({QStringLiteral("list"), QStringLiteral("short"), QStringLiteral("modules")})
                                    .split(QLatin1Char('\n'));
    for (const QString &line : modules) {
        if (line.contains(QStringLiteral("sink_name=") + card + QLatin1Char(' '))) {
            pactl({QStringLiteral("unload-module"), line.section(QLatin1Char('\t'), 0, 0)});
            return true;
        }
    }
    return false;
}

bool plug(const QString &card)
{
    return !pactl({QStringLiteral("load-module"), QStringLiteral("module-null-sink"),
                   QStringLiteral("sink_name=") + card, QStringLiteral("norewinds=1"),
                   QStringLiteral("sink_properties=device.description=") + card})
                .isEmpty();
}

} // namespace

class TestDevices : public QObject {
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    Palette m_palette;

    void playForever(Player &player)
    {
        player.setPalette(m_palette);
        QTRY_VERIFY(player.slotInfo(0).state == Player::SlotState::Ready);
        player.press(0);
        QTRY_VERIFY(player.slotInfo(0).state == Player::SlotState::Playing);
    }

private slots:
    void initTestCase()
    {
        if (qEnvironmentVariable("OJP_VIRTUAL_CARDS") != QLatin1String("1"))
            QSKIP("Run through tools/testing/with-virtual-cards.sh");
        // Never go on to play on the cards of the computer.
        QVERIFY2(hasCard("ojp_hall") && hasCard("ojp_headphones") && hasCard("ojp_surround"),
                 "the virtual cards are not listed");
        const QString tone = m_dir.filePath(QStringLiteral("tone.wav"));
        QVERIFY(test::writeSineWav(tone, 3.0));
        m_palette = Palette::create(QStringLiteral("Cards"));
        m_palette.jingles[0].path = tone;
        m_palette.jingles[0].loop = true;
    }

    void soundGoesToTheChosenCardOnly()
    {
        Player player;
        QString message;
        QVERIFY2(player.startAudio(QStringLiteral("ojp_headphones"), &message), qPrintable(message));
        QVERIFY(!player.isSilentOutput());
        QCOMPARE(player.deviceName(), QStringLiteral("ojp_headphones"));
        playForever(player);
        QVERIFY(peakOn(QStringLiteral("ojp_headphones")) > 0.2f);
        QVERIFY(peakOn(QStringLiteral("ojp_hall")) < 0.001f);
    }

    void aCardWithEightChannelsPlays()
    {
        Player player;
        QVERIFY(player.startAudio(QStringLiteral("ojp_surround")));
        playForever(player);
        QVERIFY(peakOn(QStringLiteral("ojp_surround")) > 0.2f);
    }

    void theAuxiliaryOutputHasItsOwnLevel()
    {
        Player player;
        QVERIFY(player.startAudio(QStringLiteral("ojp_hall")));
        QVERIFY(player.startAux(QStringLiteral("ojp_headphones")));
        player.setMasterVolume(0); // the copy is taken before the master volume
        playForever(player);
        QVERIFY(peakOn(QStringLiteral("ojp_headphones")) > 0.2f);
        QVERIFY(peakOn(QStringLiteral("ojp_hall")) < 0.001f);
    }

    void aButtonGoesToTheOutputItIsSentTo()
    {
        Player player;
        QVERIFY(player.startAudio(QStringLiteral("ojp_hall")));
        OutputSetups outputs;
        outputs[1].device = QStringLiteral("ojp_headphones");
        player.setOutputs(outputs);
        QTRY_VERIFY(player.isOutputReady(1));
        Palette palette = m_palette;
        palette.jingles[0].outputs = 1u << 1;
        player.setPalette(palette);
        QTRY_VERIFY(player.slotInfo(0).state == Player::SlotState::Ready);
        player.press(0);
        QVERIFY(peakOn(QStringLiteral("ojp_headphones")) > 0.2f);
        QVERIFY(peakOn(QStringLiteral("ojp_hall")) < 0.001f);
    }

    void twoOutputsShareACardWithEightChannels()
    {
        Player player;
        QVERIFY(player.startAudio(QStringLiteral("ojp_surround")));
        OutputSetups outputs;
        outputs[1].device = QStringLiteral("ojp_surround");
        outputs[1].firstChannel = 2;
        player.setOutputs(outputs);
        QTRY_VERIFY(player.isOutputReady(1));
        Palette palette = m_palette;
        palette.jingles[0].outputs = 1u << 1;
        player.setPalette(palette);
        QTRY_VERIFY(player.slotInfo(0).state == Player::SlotState::Ready);
        player.press(0);
        QVERIFY(peakOn(QStringLiteral("ojp_surround"), 2) > 0.2f);
        QVERIFY(peakOn(QStringLiteral("ojp_surround"), 0) < 0.001f);
    }

    void preListeningStaysInTheHeadphones()
    {
        Player player;
        QVERIFY(player.startAudio(QStringLiteral("ojp_hall")));
        OutputSetups outputs;
        outputs[Engine::kPreListen].device = QStringLiteral("ojp_headphones");
        player.setOutputs(outputs);
        QTRY_VERIFY(player.isOutputReady(Engine::kPreListen));
        player.setPalette(m_palette);
        QTRY_VERIFY(player.slotInfo(0).state == Player::SlotState::Ready);
        player.togglePreListen(0);
        QVERIFY(peakOn(QStringLiteral("ojp_headphones")) > 0.2f);
        QVERIFY(peakOn(QStringLiteral("ojp_hall")) < 0.001f);
    }

    void anUnpluggedSecondCardIsReplacedByTheMainOne()
    {
        Player player;
        QVERIFY(player.startAudio(QStringLiteral("ojp_hall")));
        OutputSetups outputs;
        outputs[1].device = QStringLiteral("ojp_headphones");
        player.setOutputs(outputs);
        QTRY_VERIFY(player.isOutputReady(1));
        Palette palette = m_palette;
        palette.jingles[0].outputs = 1u << 1;
        player.setPalette(palette);
        QTRY_VERIFY(player.slotInfo(0).state == Player::SlotState::Ready);
        player.press(0);
        QVERIFY(peakOn(QStringLiteral("ojp_headphones")) > 0.2f);

        QVERIFY(unplug(QStringLiteral("ojp_headphones")));
        QTRY_VERIFY_WITH_TIMEOUT(!player.isOutputReady(1), 10000);
        QVERIFY(peakOn(QStringLiteral("ojp_hall")) > 0.2f);

        QVERIFY(plug(QStringLiteral("ojp_headphones")));
        QTRY_VERIFY_WITH_TIMEOUT(player.isOutputReady(1), 10000);
        QVERIFY(peakOn(QStringLiteral("ojp_headphones")) > 0.2f);
        QVERIFY(peakOn(QStringLiteral("ojp_hall")) < 0.001f);
    }

    void anUnknownCardDoesNotSilenceTheShow()
    {
        Player player;
        QString message;
        QVERIFY(!player.startAudio(QStringLiteral("a card left at home"), &message));
        QVERIFY(!player.isSilentOutput());
        QVERIFY(!message.isEmpty()); // and it is said
    }

    void anUnpluggedCardComesBack()
    {
        Player player;
        QVERIFY(player.startAudio(QStringLiteral("ojp_hall")));
        playForever(player);
        QVERIFY(peakOn(QStringLiteral("ojp_hall")) > 0.2f);

        QVERIFY(unplug(QStringLiteral("ojp_hall")));
        // Noticed, and the show goes on through another card.
        QTRY_VERIFY_WITH_TIMEOUT(player.deviceName() != QLatin1String("ojp_hall"), 8000);
        QVERIFY(!player.isSilentOutput());

        QVERIFY(plug(QStringLiteral("ojp_hall")));
        QTRY_VERIFY_WITH_TIMEOUT(player.deviceName() == QLatin1String("ojp_hall") && !player.audioDeviceLost(), 10000);
        QVERIFY(peakOn(QStringLiteral("ojp_hall")) > 0.2f);
    }
};

QTEST_GUILESS_MAIN(TestDevices)
#include "tst_devices.moc"
