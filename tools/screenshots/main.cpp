// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// Generates the screenshots of the user manual.
//
// Usage: openjp_screenshots <en|fr> <output folder>
//
// The program runs the real interface with a demonstration palette, without
// sound and without touching the user's settings, performs the actions shown
// in the manual and saves one PNG image per illustration. Run it with
// a virtual X display (see run.sh): popup menus need a screen larger than the window.

#include "model/Palette.h"
#include "ui/JingleButton.h"
#include "ui/MainWindow.h"
#include "ui/Settings.h"
#include "ui/Theme.h"
#include "ui/WaveformDialog.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QLibraryInfo>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QProcess>
#include <QSettings>
#include <QSlider>
#include <QStandardPaths>
#include <QTabBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QTranslator>

#include <cmath>
#include <cstdio>
#include <functional>

using namespace ojp;

namespace {

QString g_language;
QDir g_output;
QDir g_sounds; // where the demonstration sounds are written

// Picks the English, French, Spanish or Brazilian Portuguese text (English for the other languages).
QString t(const char *english, const char *french, const char *spanish, const char *portuguese)
{
    const char *text = g_language == QLatin1String("fr")      ? french
                       : g_language == QLatin1String("es")    ? spanish
                       : g_language == QLatin1String("pt_BR") ? portuguese
                                                              : english;
    return QString::fromUtf8(text);
}

// Writes a short 16-bit mono WAV file with a soft tone.
QString makeSound(const QString &name, double seconds, double frequency)
{
    const int rate = 22050;
    const auto frames = static_cast<quint32>(seconds * rate);
    QByteArray data;
    auto put32 = [&](quint32 v) {
        for (int i = 0; i < 4; ++i)
            data.append(static_cast<char>((v >> (8 * i)) & 0xff));
    };
    auto put16 = [&](quint16 v) {
        data.append(static_cast<char>(v & 0xff));
        data.append(static_cast<char>(v >> 8));
    };
    data.append("RIFF");
    put32(36 + frames * 2);
    data.append("WAVEfmt ");
    put32(16);
    put16(1);
    put16(1);
    put32(rate);
    put32(rate * 2);
    put16(2);
    put16(16);
    data.append("data");
    put32(frames * 2);
    for (quint32 i = 0; i < frames; ++i) {
        // A slow tremolo gives the peak meter something to show.
        double envelope = 0.35 + 0.25 * std::sin(2.0 * 3.14159265358979323846 * 1.3 * i / rate);
        { // an irregular shape, more like real sound
            const double x = double(i) / rate;
            envelope *= 0.55 + 0.45 * std::sin(0.23 * x + frequency) * std::sin(0.071 * x + 1.0);
            envelope *= 0.75 + 0.25 * std::sin(7.9 * x) * std::sin(2.3 * x);
            envelope = std::abs(envelope) + 0.03;
        }
        const auto s = static_cast<qint16>(envelope * 32767.0 * std::sin(2.0 * 3.14159265358979323846 * frequency * i / rate));
        put16(static_cast<quint16>(s));
    }
    const QString path = g_sounds.filePath(name + QStringLiteral(".wav"));
    QFile file(path);
    if (file.open(QIODevice::WriteOnly))
        file.write(data);
    return path;
}

Jingle jingle(const char *english, const char *french, const char *spanish, const char *portuguese, double seconds,
              double frequency)
{
    Jingle j;
    QString name = t(english, french, spanish, portuguese);
    name.replace(QLatin1Char(' '), QLatin1Char('_'));
    j.path = makeSound(name, seconds, frequency);
    return j;
}

// Fills the library used by the screenshots.
void writeDemoLibrary()
{
    Library library;
    Palette act1 = Palette::create(t("Act 1", "Acte 1", "Acto 1", "Ato 1"));
    auto &b = act1.jingles;
    b[0] = jingle("Doorbell", "Sonnette", "Timbre", "Campainha", 4, 660);
    b[0].color = QStringLiteral("#1565c0");
    b[1] = jingle("Thunder", "Orage", "Trueno", "Trovão", 9, 110);
    b[1].color = QStringLiteral("#6a1b9a");
    b[2] = jingle("Rain ambience", "Ambiance pluie", "Ambiente lluvia", "Chuva", 60, 220);
    b[2].loop = true;
    b[2].color = QStringLiteral("#00838f");
    b[3] = jingle("Phone ring", "Telephone", "Teléfono", "Telefone", 12, 880);
    b[3].label = t("Phone ring", "Téléphone", "Teléfono", "Telefone");
    b[3].outputs = 0b100; // the loudspeaker hidden in the phone
    b[4] = jingle("Door slam", "Porte qui claque", "Portazo", "Porta batendo", 3, 150);
    b[5] = jingle("Footsteps", "Pas dans le couloir", "Pasos en el pasillo", "Passos", 14, 300);
    b[6] = jingle("Applause", "Applaudissements", "Aplausos", "Aplausos", 21, 500);
    b[6].gainDb = -4.5;
    b[5].tracks = {{makeSound(t("Footsteps_2", "Pas_2", "Pasos_2", "Passos_2"), 11, 310), 0.0, QString(), QString()},
                   {makeSound(t("Footsteps_3", "Pas_3", "Pasos_3", "Passos_3"), 12, 290), 0.0, QString(), QString()}};
    b[5].listMode = Jingle::ListMode::Random;
    b[7] = jingle("Opening music", "Musique d'ouverture", "Música de apertura", "Abertura", 95, 440);
    b[7].color = QStringLiteral("#2e7d32");
    b[7].startSeconds = 2.5;
    b[7].endSeconds = 82.0;
    b[7].offsetSeconds = 1.5;
    b[7].effects.fadeIn = 4.0;
    b[7].effects.fadeOut = 6.0;
    b[8] = jingle("Clock chime", "Carillon", "Carillón", "Carrilhão", 8, 523);
    b[9] = jingle("Car passing", "Voiture qui passe", "Coche pasando", "Carro passando", 7, 180);
    b[10] = jingle("Birds", "Oiseaux", "Pájaros", "Pássaros", 45, 1200);
    b[10].loop = true;
    b[11] = jingle("Interval", "Entracte", "Intermedio", "Intervalo", 180, 392);
    b[11].color = QStringLiteral("#ef6c00");
    b[11].tracks = {{makeSound(t("Slow_waltz", "Valse_lente", "Vals_lento", "Valsa_lenta"), 150, 330), 0.0, QString(), QString()},
                    {makeSound(t("Cafe_tango", "Tango_du_cafe", "Tango_del_cafe", "Tango_do_cafe"), 160, 415), 0.0, QString(), QString()},
                    {makeSound(t("Night_train", "Train_de_nuit", "Tren_nocturno", "Trem_noturno"), 140, 294), 0.0, QString(), QString()}};
    b[11].crossfade = 4.0;
    b[12] = jingle("Final bow", "Salut final", "Saludo final", "Reverência", 64, 349);
    b[12].color = QStringLiteral("#c62828");
    b[13] = jingle("Crowd", "Foule", "Multitud", "Multidão", 30, 260);
    b[13].effects.reverbMix = 35.0;
    b[14] = jingle("Gunshot", "Coup de feu", "Disparo", "Tiro", 2, 90);
    b[14].mode = PlayMode::Touch;
    // The "file not found" button is for the manual; presentation pages do not show it.
    if (!qEnvironmentVariableIsSet("OJP_SCREENSHOT_CLEAN"))
        b[15].path = g_sounds.filePath(t("Lost_file.wav", "Fichier_perdu.wav", "Archivo_perdido.wav", "Arquivo_perdido.wav"));
    b[16] = jingle("Night ambience", "Ambiance nuit", "Ambiente nocturno", "Noite", 50, 160);
    b[16].noStop = true;
    library.palettes.append(act1);

    Palette act2 = Palette::create(t("Act 2", "Acte 2", "Acto 2", "Ato 2"));
    act2.jingles[0] = jingle("Storm", "Tempete", "Tormenta", "Tempestade", 20, 100);
    library.palettes.append(act2);
    library.palettes.append(Palette::create(t("Interval", "Entracte", "Intermedio", "Intervalo")));
    library.palettes.append(Palette::create(t("Morning show", "Matinale", "Matinal", "Matinal")));

    library.hot.jingles[0] = jingle("Station ID", "Indicatif", "Sintonía", "Vinheta", 6, 700);
    library.hot.jingles[0].label = t("Station ID", "Indicatif", "Sintonía", "Vinheta");
    library.hot.jingles[0].color = QStringLiteral("#c62828");
    library.hot.jingles[1] = jingle("Laughter", "Rires", "Risas", "Risadas", 6, 620);
    library.hot.jingles[2] = jingle("Blackout", "Noir", "Apagón", "Blecaute", 4, 80);

    // A few cues for the manual.
    const QString id = library.palettes[0].id;
    auto step = [&](int slot, GroupAction action = GroupAction::Play, double delay = 0.0, double fade = 0.0) {
        CueStep s;
        s.uid = library.ensureUid(id, slot);
        s.action = action;
        s.delay = delay;
        s.fade = fade;
        return s;
    };
    auto cue = [&](const QString &number, const QString &title, const QString &script, const QString &note,
                   const QVector<CueStep> &steps) {
        Cue c;
        c.number = number;
        c.title = title;
        c.script = script;
        c.note = note;
        c.steps = steps;
        return c;
    };
    Cue q1 = cue(QStringLiteral("Q1"), t("Opening music", "Musique d'ouverture", "Música de apertura", "Abertura"), QStringLiteral("p. 1"), QString(),
                 {step(7)});
    Cue q2 = cue(QStringLiteral("Q2"), t("Rain starts", "La pluie commence", "Empieza la lluvia", "Começa a chuva"), QStringLiteral("p. 6"),
                 t("Thunder after 3 s", "Orage après 3 s", "Trueno a los 3 s", "Trovão após 3 s"), {step(2), step(1, GroupAction::Play, 3.0)});
    Cue q3 = cue(QStringLiteral("Q3"), t("The postman enters", "Le facteur entre", "Entra el cartero", "O carteiro entra"), t("page 14, line 3", "page 14, ligne 3", "página 14, línea 3", "página 14, linha 3"),
                 t("Wait for the knock", "Attendre qu'on frappe", "Esperar a que llamen", "Esperar a batida"), {step(0)});
    Cue q4 = cue(QStringLiteral("Q4"), t("Phone rings", "Le téléphone sonne", "Suena el teléfono", "O telefone toca"), QStringLiteral("p. 15"), QString(), {step(3)});
    q4.follow = CueFollow::AfterEnd;
    q4.followDelay = 2.0;
    Cue q5 = cue(QStringLiteral("Q5"), t("Interval", "Entracte", "Intermedio", "Intervalo"), QString(), t("Rain fades out", "La pluie s'éteint", "La lluvia se apaga", "A chuva se apaga"),
                 {step(2, GroupAction::FadeOut, 0.0, 3.0), step(11)});
    q3.line = t("“Who can that be at this hour?”", "« Qui cela peut-il être à cette heure ? »", "«¿Quién será a estas horas?»", "«Quem será a esta hora?»");
    library.cues = {q1, q2, q3, q4, q5};
    library.ensureCueIds();
    // The opening music has a repeated part and a marker, for the picture of the waveform.
    Jingle &music = library.palettes[0].jingles[7];
    music.loopFrom = 24.0;
    music.loopTo = 42.0;
    music.markers = {{58.0, t("Curtain", "Rideau", "Telón", "Cortina"), library.cues[1].id}};
    library.save(Settings::libraryFile());
}

// --- Image helpers -------------------------------------------------------------

QRect rectIn(QWidget *widget, QWidget *window, int margin = 0)
{
    const QPoint topLeft = widget->mapTo(window, QPoint(0, 0));
    return QRect(topLeft, widget->size()).adjusted(-margin, -margin, margin, margin).intersected(window->rect());
}

QPoint centerIn(QWidget *widget, QWidget *window)
{
    return rectIn(widget, window).center();
}

// Draws numbered markers, the ones referred to as (1), (2)... in the manual.
void annotate(QImage &image, const QList<QPair<QPoint, int>> &marks)
{
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    QFont font = painter.font();
    font.setBold(true);
    font.setPixelSize(17);
    painter.setFont(font);
    for (const auto &[point, number] : marks) {
        const QRectF circle(point.x() - 15, point.y() - 15, 30, 30);
        painter.setPen(QPen(QColor(0x1b, 0x1e, 0x23), 3));
        painter.setBrush(QColor(0xff, 0xc4, 0x00));
        painter.drawEllipse(circle);
        painter.setPen(QColor(0x1b, 0x1e, 0x23));
        painter.drawText(circle, Qt::AlignCenter, QString::number(number));
    }
}

void save(const QImage &image, const QString &name)
{
    const QString path = g_output.filePath(name + QStringLiteral(".png"));
    if (!image.save(path))
        std::fprintf(stderr, "cannot write %s\n", qPrintable(path));
    else
        std::printf("%s\n", qPrintable(path));
}

QImage grabWindow(QWidget *window)
{
    return window->grab().toImage();
}

// Draws a popup menu (a separate window) onto an image of the main window.
QImage withPopup(QWidget *window, QWidget *popup)
{
    QImage image = grabWindow(window);
    QPainter painter(&image);
    const QPoint offset = popup->mapToGlobal(QPoint(0, 0)) - window->mapToGlobal(QPoint(0, 0));
    painter.drawPixmap(offset, popup->grab());
    return image;
}

void wait(int ms)
{
    QTest::qWait(ms);
}

// Runs `action`, which opens a modal dialog, and calls `withDialog` once it is shown.
void whileModal(const std::function<void()> &action, const std::function<void(QWidget *)> &withDialog)
{
    QTimer::singleShot(900, [withDialog] {
        QWidget *dialog = QApplication::activeModalWidget();
        if (!dialog) {
            std::fprintf(stderr, "no dialog to capture\n");
            return;
        }
        withDialog(dialog);
        if (auto *d = qobject_cast<QDialog *>(dialog))
            d->reject();
        else
            dialog->close();
    });
    action();
}

QMenu *activeMenu()
{
    return qobject_cast<QMenu *>(QApplication::activePopupWidget());
}

QAction *findAction(QMenu *menu, const QString &text)
{
    for (QAction *action : menu->actions()) {
        if (action->text() == text)
            return action;
    }
    return nullptr;
}

QString tr(const char *context, const char *text)
{
    return QCoreApplication::translate(context, text);
}

// The demonstration video: frames of the window, with a pointer drawn on them, sent to ffmpeg.
class Film {
public:
    static constexpr int kFps = 25;

    Film(QWidget *window, const QString &file)
        : m_window(window)
        , m_pointer(window->width() / 2, window->height() / 2)
    {
        // Every frame must have the size announced to ffmpeg, even if a longer label asks for more.
        window->setFixedSize(window->size());
        m_ffmpeg.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        m_ffmpeg.start(QStringLiteral("ffmpeg"),
                       {"-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "bgra", "-s",
                        QStringLiteral("%1x%2").arg(window->width()).arg(window->height()), "-r",
                        QString::number(kFps), "-i", "-", "-c:v", "libx264", "-preset", "slow", "-crf", "27",
                        "-pix_fmt", "yuv420p", "-movflags", "+faststart", file});
        m_clock.start();
    }

    // Records while the program runs on.
    void roll(double seconds)
    {
        const qint64 end = m_frames + qRound(seconds * kFps);
        while (m_frames < end) {
            wait(5);
            // A frame that took too long to draw is shown twice, so that time stays right.
            const qint64 due = std::min<qint64>(m_clock.elapsed() * kFps / 1000, end);
            if (due <= m_frames)
                continue;
            const QImage image = frame();
            for (; m_frames < due; ++m_frames)
                m_ffmpeg.write(reinterpret_cast<const char *>(image.constBits()), image.sizeInBytes());
            drain();
        }
    }

    // Moves the pointer to a control, or to a point of it, and presses it.
    void press(QWidget *target) { press(target, target->rect().center()); }

    void press(QWidget *target, const QPoint &at)
    {
        moveTo(target, at);
        flash();
        QTest::mouseClick(target, Qt::LeftButton, Qt::NoModifier, at);
    }

    void moveTo(QWidget *target, const QPoint &at)
    {
        const QPoint from = m_pointer;
        const QPoint to = inWindow(target, at);
        constexpr int kSteps = 10;
        for (int i = 1; i <= kSteps; ++i) {
            const double x = double(i) / kSteps;
            m_pointer = from + (to - from) * (x * x * (3.0 - 2.0 * x));
            roll(1.0 / kFps);
        }
    }

    // Drags along a widget that follows the mouse itself, like the waveform.
    void dragAcross(QWidget *widget, const QPoint &from, const QPoint &to)
    {
        auto send = [widget](QEvent::Type type, const QPoint &at, Qt::MouseButton button, Qt::MouseButtons down) {
            QMouseEvent event(type, at, widget->mapToGlobal(at), button, down, Qt::NoModifier);
            QApplication::sendEvent(widget, &event);
        };
        moveTo(widget, from);
        m_pressed = true;
        send(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
        constexpr int kSteps = 30;
        for (int i = 1; i <= kSteps; ++i) {
            const QPoint at = from + (to - from) * (double(i) / kSteps);
            send(QEvent::MouseMove, at, Qt::NoButton, Qt::LeftButton);
            m_pointer = inWindow(widget, at);
            roll(1.0 / kFps);
        }
        send(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
        m_pressed = false;
    }

    // Shows that the pointer presses.
    void flash()
    {
        m_pressed = true;
        roll(0.16);
        m_pressed = false;
    }

    // Takes the handle of a slider and drags it to a value.
    void drag(QSlider *slider, int value)
    {
        const int from = slider->value();
        moveTo(slider, handle(slider));
        m_pressed = true;
        constexpr int kSteps = 20;
        for (int i = 1; i <= kSteps; ++i) {
            slider->setValue(from + (value - from) * i / kSteps);
            m_pointer = inWindow(slider, handle(slider));
            roll(1.0 / kFps);
        }
        m_pressed = false;
    }

    void finish()
    {
        drain();
        m_ffmpeg.closeWriteChannel();
        m_ffmpeg.waitForFinished(120000);
    }

private:
    QPoint inWindow(const QWidget *widget, const QPoint &at) const
    {
        return widget->mapToGlobal(at) - m_window->mapToGlobal(QPoint(0, 0));
    }

    static QPoint handle(const QSlider *slider)
    {
        const double x = double(slider->value() - slider->minimum()) / (slider->maximum() - slider->minimum());
        constexpr int kMargin = 8;
        if (slider->orientation() == Qt::Horizontal)
            return {kMargin + qRound(x * (slider->width() - 2 * kMargin)), slider->height() / 2};
        return {slider->width() / 2, slider->height() - kMargin - qRound(x * (slider->height() - 2 * kMargin))};
    }

    // Waits for ffmpeg to take everything: the frames would pile up in memory otherwise.
    void drain()
    {
        while (m_ffmpeg.bytesToWrite() > 0 && m_ffmpeg.waitForBytesWritten(5000)) {
        }
    }

    QImage frame()
    {
        QImage image = grabWindow(m_window).convertToFormat(QImage::Format_ARGB32);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        // Dialogs and menus are windows of their own: they are drawn over the main one.
        if (QWidget *dialog = QApplication::activeModalWidget()) {
            const QRect area(inWindow(dialog, {}), dialog->size());
            const QRect title = area.adjusted(0, -30, 0, 0);
            painter.fillRect(title.adjusted(-6, -6, 6, 12), QColor(0, 0, 0, 90));
            painter.fillRect(title, QColor(58, 63, 74));
            painter.setPen(Qt::white);
            painter.drawText(title.adjusted(0, 0, 0, -dialog->height()), Qt::AlignCenter, dialog->windowTitle());
            painter.drawPixmap(area.topLeft(), dialog->grab());
        }
        if (QWidget *popup = QApplication::activePopupWidget())
            painter.drawPixmap(inWindow(popup, {}), popup->grab());
        if (m_pressed) {
            painter.setPen(QPen(QColor(255, 196, 0), 3));
            painter.setBrush(QColor(255, 196, 0, 70));
            painter.drawEllipse(m_pointer, 24, 24);
        }
        const QPolygon arrow({{0, 0}, {0, 24}, {6, 18}, {10, 28}, {15, 26}, {11, 17}, {19, 17}});
        painter.setPen(QPen(Qt::black, 1.5));
        painter.setBrush(Qt::white);
        painter.drawPolygon(arrow.translated(m_pointer));
        return image;
    }

    QWidget *m_window;
    QProcess m_ffmpeg;
    QElapsedTimer m_clock;
    QPoint m_pointer;
    qint64 m_frames = 0;
    bool m_pressed = false;
};

// Right click on a button, a choice in its menu, then `inDialog` works in the window that opens.
void filmFromMenu(Film &film, QWidget *window, JingleButton *button, int slot, const char *entry,
                  const std::function<void(QWidget *)> &inDialog)
{
    const auto openDialog = [&film, window, inDialog] {
        QWidget *dialog = QApplication::activeModalWidget();
        if (!dialog) {
            std::fprintf(stderr, "no dialog to film\n");
            return;
        }
        dialog->move(window->mapToGlobal(QPoint((window->width() - dialog->width()) / 2,
                                                (window->height() - dialog->height()) / 2 + 15)));
        film.roll(0.6);
        inDialog(dialog);
        if (auto *buttons = dialog->findChild<QDialogButtonBox *>())
            film.press(buttons->button(QDialogButtonBox::Ok));
    };

    const auto inMenu = [&film, entry, openDialog] {
        QMenu *menu = activeMenu();
        QAction *action = menu ? findAction(menu, tr("ojp::MainWindow", entry)) : nullptr;
        if (!action) {
            std::fprintf(stderr, "menu entry not found\n");
            if (menu)
                menu->close();
            return;
        }
        film.roll(0.8);
        film.moveTo(menu, menu->actionGeometry(action).center());
        menu->setActiveAction(action);
        film.roll(0.6);
        film.flash();
        menu->hide();
        QTimer::singleShot(300, openDialog);
        action->trigger();
    };

    film.moveTo(button, button->rect().center());
    film.flash();
    QTimer::singleShot(300, inMenu);
    emit button->contextMenuRequested(slot, button->mapToGlobal(button->rect().center()));
}

void pressPlay(Film &film, QWidget *dialog, const char *context)
{
    for (auto *b : dialog->findChildren<QPushButton *>()) {
        if (b->text() == tr(context, "Play / Stop"))
            film.press(b);
    }
}

// A few effects set while the sound plays.
void filmEffects(Film &film, QWidget *dialog)
{
    pressPlay(film, dialog, "ojp::EffectsDialog");
    film.roll(0.8);

    // A ready-made setting...
    auto *presets = dialog->findChild<QComboBox *>();
    const int cathedral = presets->findText(tr("ojp::EffectsDialog", "Cathedral"));
    film.moveTo(presets, presets->rect().center());
    film.flash();
    presets->showPopup();
    film.roll(0.6);
    const QModelIndex item = presets->model()->index(cathedral, 0);
    film.moveTo(presets->view()->viewport(), presets->view()->visualRect(item).center());
    presets->view()->setCurrentIndex(item);
    film.roll(0.4);
    film.flash();
    presets->hidePopup();
    emit presets->activated(cathedral);

    // ...then adjusted: the reverb, and the equalizer.
    auto *pages = dialog->findChild<QTabWidget *>();
    auto *tabBar = pages->findChild<QTabBar *>();
    film.press(tabBar, tabBar->tabRect(1).center());
    film.roll(0.6);
    for (auto *slider : pages->currentWidget()->findChildren<QSlider *>()) {
        film.drag(slider, 85);
        break;
    }
    film.roll(0.6);
    film.press(tabBar, tabBar->tabRect(0).center());
    film.roll(0.4);
    int band = 0;
    for (auto *slider : pages->currentWidget()->findChildren<QSlider *>()) {
        if (slider->orientation() != Qt::Vertical)
            continue;
        if (band == 0 || band == 1)
            film.drag(slider, band == 0 ? 16 : 10);
        ++band;
    }
    film.roll(0.8);
}

// The part of the sound to play, chosen on its waveform.
void filmWaveform(Film &film, QWidget *dialog)
{
    auto *view = dialog->findChild<WaveformView *>();
    film.roll(0.6);
    auto at = [view](double seconds) { return QPoint(qRound(view->xAt(seconds)), view->height() * 2 / 5); };
    using Handle = WaveformView::Handle;
    film.dragAcross(view, at(view->handleTime(Handle::Start)), at(view->duration() * 0.22));
    film.roll(0.4);
    film.dragAcross(view, at(view->handleTime(Handle::End)), at(view->duration() * 0.74));
    film.roll(0.6);
    pressPlay(film, dialog, "ojp::WaveformDialog");
    film.roll(2.0);
    pressPlay(film, dialog, "ojp::WaveformDialog");
}

} // namespace

int main(int argc, char *argv[])
{
    // The manual has English, French, Spanish and Brazilian Portuguese pictures; the other languages are for checking
    // that the translated texts fit (the demo sounds keep their English names).
    const QStringList languages{QStringLiteral("en"), QStringLiteral("fr"), QStringLiteral("it"),
                                QStringLiteral("es"), QStringLiteral("de"), QStringLiteral("el"),
                                QStringLiteral("hu"), QStringLiteral("pt_BR")};
    if (argc != 3 || !languages.contains(QString::fromLatin1(argv[1]))) {
        std::fprintf(stderr, "usage: openjp_screenshots <en|fr|it|es|de|el|hu|pt_BR> <output folder>\n");
        return 2;
    }
    g_language = QString::fromLatin1(argv[1]);

    // Never touch the real settings and palettes.
    QTemporaryDir home;
    qputenv("XDG_CONFIG_HOME", home.filePath(QStringLiteral("config")).toUtf8());
    qputenv("XDG_DATA_HOME", home.filePath(QStringLiteral("data")).toUtf8());
    qputenv("OJP_NULL_AUDIO", "1");

    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("OpenJinglePalette"));
    QApplication::setApplicationName(QStringLiteral("OpenJinglePalette"));
    QApplication::setApplicationDisplayName(QStringLiteral("Open Jingle Palette"));
    g_output = QDir(QString::fromLocal8Bit(argv[2]));
    g_output.mkpath(QStringLiteral("."));
    // A readable folder name, since paths appear in some menus.
    g_sounds = QDir(QDir::temp().filePath(t("Show sounds", "Sons du spectacle", "Sonidos del espectáculo", "Sons do espetáculo")));
    g_sounds.removeRecursively();
    g_sounds.mkpath(QStringLiteral("."));

    const QLocale locale = g_language == QLatin1String("en") ? QLocale(QLocale::English, QLocale::UnitedKingdom)
                                                             : QLocale(g_language);
    QLocale::setDefault(locale);
    QTranslator qtTranslator;
    // The buttons of the dialogs ("Cancel") are translated by Qt. Without its French, Spanish or
    // Portuguese texts the pictures would mix languages: better none at all. The files of Qt 5
    // have the same texts, where those of Qt 6 are not installed.
    bool qtTexts = false;
    for (const QString &folder :
         {QLibraryInfo::path(QLibraryInfo::TranslationsPath), QStringLiteral("/usr/share/qt5/translations")}) {
        qtTexts = qtTranslator.load(locale, QStringLiteral("qtbase"), QStringLiteral("_"), folder);
        if (qtTexts)
            break;
    }
    if (qtTexts)
        QApplication::installTranslator(&qtTranslator);
    else if (g_language != QLatin1String("en")) {
        std::fprintf(stderr, "no Qt translation for %s: install qt6-translations-l10n\n", argv[1]);
        return 1;
    }
    QTranslator appTranslator;
    if (g_language != QLatin1String("en")
        && appTranslator.load(QStringLiteral(":/i18n/openjp_%1.qm").arg(g_language)))
        QApplication::installTranslator(&appTranslator);
    // OJP_SCREENSHOT_SCHEME=light renders the light colour scheme.
    const QString scheme = qEnvironmentVariable("OJP_SCREENSHOT_SCHEME");
    theme::apply(app, theme::schemeFromName(scheme));

    Settings settings;
    settings.setColourScheme(scheme);
    settings.setLanguage(g_language);
    settings.setHotRows(1);
    settings.setSideTab(0);
    // OJP_SCREENSHOT_ICONS=1 shows the indicators of the buttons as icons.
    if (qEnvironmentVariableIsSet("OJP_SCREENSHOT_ICONS")) {
        JingleButton::Appearance appearance = settings.buttonAppearance();
        appearance.iconBadges = true;
        settings.setButtonAppearance(appearance);
    }
    settings.setRemainingWarning(3);
    writeDemoLibrary();
    OutputSetups outputs = settings.outputs();
    outputs[1].name = t("Backstage", "Coulisses", "Bastidores", "Bastidores");
    outputs[1].device = QStringLiteral("USB Audio 4 ch");
    outputs[1].volume = 80;
    outputs[2].name = t("Stage phone", "Téléphone sur scène", "Teléfono en escena", "Telefone no palco");
    outputs[2].device = QStringLiteral("USB Audio 4 ch");
    outputs[2].firstChannel = 2;
    outputs[Engine::kPreListen].name = t("Headphones", "Casque", "Auriculares", "Fones");
    outputs[Engine::kPreListen].device = QStringLiteral("Headset");
    settings.setOutputs(outputs);

    MainWindow window(settings);
    window.resize(1280, 760);
    window.show();
    wait(1500); // let the sounds load

    auto buttons = window.findChildren<JingleButton *>();
    auto button = [&](int slot) -> JingleButton * {
        for (JingleButton *b : buttons) {
            if (b->slot() == slot)
                return b;
        }
        return nullptr;
    };
    auto click = [&](int slot) { QTest::mouseClick(button(slot), Qt::LeftButton); };
    auto *tabs = window.findChild<QTabWidget *>(QStringLiteral("sidePanel"));
    auto *display = window.findChild<QWidget *>(QStringLiteral("display"));
    auto *meter = window.findChild<QWidget *>(QStringLiteral("meter"));
    auto *hot = window.findChild<QWidget *>(QStringLiteral("hotPanel"));
    auto *bar = window.findChild<QWidget *>(QStringLiteral("controlBar"));
    auto pushButton = [&](const char *name) { return window.findChild<QPushButton *>(QString::fromLatin1(name)); };
    const QString ctx = QStringLiteral("ojp::MainWindow");

    // OJP_VIDEO=file.mp4 records the demonstration video instead of the pictures.
    if (const QString video = qEnvironmentVariable("OJP_VIDEO"); !video.isEmpty()) {
        window.resize(1440, 810); // 16:9, wide enough for the longer labels of show mode
        QTest::qWait(200);
        Film film(&window, video);
        film.roll(0.6);
        film.press(button(Player::kFirstHotSlot)); // station ID
        film.roll(1.2);
        film.press(button(0)); // doorbell
        film.roll(0.8);
        film.press(button(2)); // rain, looping
        film.roll(1.8);
        // Thunder in a cathedral, then the part of the opening music to play.
        filmFromMenu(film, &window, button(1), 1, "Volume and effects…",
                     [&film](QWidget *dialog) { filmEffects(film, dialog); });
        film.roll(1.0);
        film.press(pushButton("stopall"));
        film.roll(0.8);
        filmFromMenu(film, &window, button(7), 7, "Waveform…",
                     [&film](QWidget *dialog) { filmWaveform(film, dialog); });
        film.roll(1.8);
        film.press(button(7)); // opening music
        film.roll(2.0);
        film.press(pushButton("stopall"));
        film.roll(0.6);
        for (int i = 0; i < tabs->count(); ++i) {
            if (tabs->tabText(i) == t("Cues", "Conduite", "Cues", "Cues"))
                tabs->setCurrentIndex(i);
        }
        window.player().setCueCursor(0);
        film.roll(1.5);
        for (auto *b : window.findChildren<QPushButton *>()) {
            if (b->isVisible() && b->text() == QLatin1String("GO")) {
                film.press(b);
                film.roll(2.0);
                film.press(b);
                film.roll(2.0);
                break;
            }
        }
        film.press(pushButton("showmode"));
        film.roll(2.5);
        film.press(pushButton("stopall"));
        film.roll(1.5);
        film.finish();
        return 0;
    }

    // --- Overview ----------------------------------------------------------------
    click(2);  // rain ambience (loop)
    click(7);  // opening music
    click(Player::kFirstHotSlot); // station ID
    wait(1800);
    {
        QImage image = grabWindow(&window);
        // OJP_SCREENSHOT_CLEAN=1 also keeps a copy without the numbered markers, for presentation pages.
        if (qEnvironmentVariableIsSet("OJP_SCREENSHOT_CLEAN"))
            save(image, QStringLiteral("overview-clean"));
        const QRect grid = rectIn(button(0), &window).united(rectIn(button(29), &window));
        annotate(image, {
                            {centerIn(display, &window) + QPoint(-200, 0), 1},
                            {centerIn(meter, &window) + QPoint(0, -30), 2},
                            {rectIn(hot, &window).topLeft() + QPoint(14, 14), 3},
                            {grid.topLeft() + QPoint(14, rectIn(button(0), &window).height() + 18), 4},
                            {rectIn(tabs, &window).topRight() + QPoint(-20, 16), 5},
                            {centerIn(pushButton("automix"), &window) + QPoint(0, -26), 6},
                            {centerIn(window.findChild<QWidget *>(QStringLiteral("volume")), &window)
                                 + QPoint(0, -22),
                             7},
                            {centerIn(pushButton("stopall"), &window) + QPoint(0, -26), 8},
                        });
        save(image, QStringLiteral("overview"));
    }

    // --- Buttons in their different states ------------------------------------------
    {
        QImage image = grabWindow(&window);
        const QRect area = rectIn(button(0), &window).united(rectIn(button(17), &window)).adjusted(-4, -4, 4, 4);
        save(image.copy(area), QStringLiteral("buttons"));
    }

    // --- Display and meter -----------------------------------------------------------
    {
        QImage image = grabWindow(&window);
        save(image.copy(rectIn(display, &window).united(rectIn(meter, &window)).adjusted(-4, -4, 4, 4)),
             QStringLiteral("display"));
    }
    pushButton("stopall")->click();
    wait(300);

    // --- Button menu -----------------------------------------------------------------
    {
        QTimer::singleShot(700, [&] {
            if (QMenu *menu = activeMenu()) {
                QImage image = withPopup(&window, menu);
                const QRect area = rectIn(button(0), &window)
                                       .united(QRect(menu->mapToGlobal(QPoint(0, 0)) - window.mapToGlobal(QPoint(0, 0)),
                                                     menu->size()))
                                       .adjusted(-8, -8, 8, 8)
                                       .intersected(window.rect());
                save(image.copy(area), QStringLiteral("button-menu"));
                menu->close();
            }
        });
        emit button(1)->contextMenuRequested(1, button(1)->mapToGlobal(button(1)->rect().center()));
        wait(300);
    }

    // --- Effects dialog --------------------------------------------------------------
    {
        QTimer::singleShot(700, [&] {
            QMenu *menu = activeMenu();
            QAction *effects = menu ? findAction(menu, tr("ojp::MainWindow", "Volume and effects…")) : nullptr;
            if (!effects) {
                std::fprintf(stderr, "effects action not found\n");
                if (menu)
                    menu->close();
                return;
            }
            QTimer::singleShot(900, [] {
                if (QWidget *dialog = QApplication::activeModalWidget()) {
                    save(dialog->grab().toImage(), QStringLiteral("effects"));
                    if (auto *d = qobject_cast<QDialog *>(dialog))
                        d->reject();
                }
            });
            effects->trigger();
            menu->close();
        });
        emit button(13)->contextMenuRequested(13, button(13)->mapToGlobal(button(13)->rect().center()));
        wait(2000);
    }

    // --- Waveform editor -------------------------------------------------------------
    {
        QTimer::singleShot(700, [&] {
            QMenu *menu = activeMenu();
            QAction *waveform = menu ? findAction(menu, tr("ojp::MainWindow", "Waveform…")) : nullptr;
            if (!waveform) {
                std::fprintf(stderr, "waveform action not found\n");
                if (menu)
                    menu->close();
                return;
            }
            // The sound is analysed in the background: give it time to be drawn.
            QTimer::singleShot(2500, [] {
                if (QWidget *dialog = QApplication::activeModalWidget()) {
                    save(dialog->grab().toImage(), QStringLiteral("waveform"));
                    if (auto *d = qobject_cast<QDialog *>(dialog))
                        d->reject();
                }
            });
            waveform->trigger();
            menu->close();
        });
        emit button(7)->contextMenuRequested(7, button(7)->mapToGlobal(button(7)->rect().center()));
        wait(4000);
    }

    // --- The sounds of a button ------------------------------------------------------------
    {
        QTimer::singleShot(700, [&] {
            QMenu *menu = activeMenu();
            QAction *sounds = menu ? findAction(menu, tr("ojp::MainWindow", "Several sounds…")) : nullptr;
            if (!sounds) {
                std::fprintf(stderr, "sound list action not found\n");
                if (menu)
                    menu->close();
                return;
            }
            QTimer::singleShot(500, [] {
                if (QWidget *dialog = QApplication::activeModalWidget()) {
                    save(dialog->grab().toImage(), QStringLiteral("sound-list"));
                    if (auto *d = qobject_cast<QDialog *>(dialog))
                        d->reject();
                }
            });
            sounds->trigger();
            menu->close();
        });
        emit button(11)->contextMenuRequested(11, button(11)->mapToGlobal(button(11)->rect().center()));
        wait(2000);
    }

    // --- Play mode submenu ------------------------------------------------------------
    {
        QTimer::singleShot(700, [&] {
            QMenu *menu = activeMenu();
            QAction *modes = menu ? findAction(menu, tr("ojp::MainWindow", "Play mode")) : nullptr;
            if (!modes || !modes->menu()) {
                if (menu)
                    menu->close();
                return;
            }
            QMenu *sub = modes->menu();
            const QRect actionRect = menu->actionGeometry(modes);
            sub->popup(menu->mapToGlobal(QPoint(menu->width() - 4, actionRect.top())));
            QTimer::singleShot(500, [&, menu, sub] {
                QImage image = withPopup(&window, menu);
                QPainter painter(&image);
                const QPoint offset = sub->mapToGlobal(QPoint(0, 0)) - window.mapToGlobal(QPoint(0, 0));
                painter.drawPixmap(offset, sub->grab());
                painter.end();
                const QRect menuRect(menu->mapToGlobal(QPoint(0, 0)) - window.mapToGlobal(QPoint(0, 0)), menu->size());
                const QRect subRect(offset, sub->size());
                save(image.copy(menuRect.united(subRect).adjusted(-8, -8, 8, 8).intersected(window.rect())),
                     QStringLiteral("play-mode-menu"));
                sub->close();
                menu->close();
            });
        });
        emit button(14)->contextMenuRequested(14, button(14)->mapToGlobal(button(14)->rect().center()));
        wait(2000);
    }

    // --- Row submenu ------------------------------------------------------------
    {
        QTimer::singleShot(700, [&] {
            QMenu *menu = activeMenu();
            QAction *rowMenu = menu ? findAction(menu, tr("ojp::MainWindow", "Row %1").arg(3 / 6 + 1)) : nullptr;
            if (!rowMenu || !rowMenu->menu()) {
                if (menu)
                    menu->close();
                return;
            }
            QMenu *sub = rowMenu->menu();
            const QRect actionRect = menu->actionGeometry(rowMenu);
            sub->popup(menu->mapToGlobal(QPoint(menu->width() - 4, actionRect.top())));
            QTimer::singleShot(500, [&, menu, sub] {
                QImage image = withPopup(&window, menu);
                QPainter painter(&image);
                const QPoint offset = sub->mapToGlobal(QPoint(0, 0)) - window.mapToGlobal(QPoint(0, 0));
                painter.drawPixmap(offset, sub->grab());
                painter.end();
                const QRect menuRect(menu->mapToGlobal(QPoint(0, 0)) - window.mapToGlobal(QPoint(0, 0)), menu->size());
                const QRect subRect(offset, sub->size());
                save(image.copy(menuRect.united(subRect).adjusted(-8, -8, 8, 8).intersected(window.rect())),
                     QStringLiteral("row-menu"));
                sub->close();
                menu->close();
            });
        });
        emit button(3)->contextMenuRequested(3, button(3)->mapToGlobal(button(3)->rect().center()));
        wait(2000);
    }

    // --- Assign mode -------------------------------------------------------------------
    pushButton("assign")->click();
    wait(400);
    {
        QImage image = grabWindow(&window);
        const QRect area = rectIn(button(12), &window)
                               .united(rectIn(button(29), &window))
                               .united(rectIn(pushButton("automix"), &window))
                               .united(rectIn(pushButton("assign"), &window));
        save(image.copy(area.adjusted(-4, -4, 4, 4)), QStringLiteral("assign-mode"));
    }
    pushButton("assign")->click();
    wait(200);

    // --- Side panel tabs ------------------------------------------------------------------
    tabs->setCurrentIndex(0);
    wait(200);
    save(grabWindow(&window).copy(rectIn(tabs, &window, 2)), QStringLiteral("tab-palettes"));

    tabs->setCurrentIndex(1);
    pushButton("announce")->click();
    wait(300);
    save(grabWindow(&window).copy(rectIn(tabs, &window, 2)), QStringLiteral("tab-time"));
    pushButton("announce")->click();

    tabs->setCurrentIndex(2);
    if (auto *combo = tabs->currentWidget()->findChild<QComboBox *>())
        combo->setCurrentText(QStringLiteral("http://radio.example.org:8000/live"));
    wait(200);
    save(grabWindow(&window).copy(rectIn(tabs, &window, 2)), QStringLiteral("tab-stream"));
    for (int i = 0; i < tabs->count(); ++i) {
        if (tabs->tabText(i) == t("Cues", "Conduite", "Cues", "Cues")) {
            tabs->setCurrentIndex(i);
            window.player().setCueCursor(2);
            wait(300);
            save(grabWindow(&window).copy(rectIn(tabs, &window, 2)), QStringLiteral("tab-cues"));
        }
    }
    tabs->setCurrentIndex(tabs->count() - 1); // outputs
    wait(300);
    save(grabWindow(&window).copy(rectIn(tabs, &window, 2)), QStringLiteral("tab-outputs"));
    tabs->setCurrentIndex(0);

    // --- Dialogs -----------------------------------------------------------------------
    whileModal([&] { pushButton("settings")->click(); },
               [](QWidget *dialog) {
                   save(dialog->grab().toImage(), QStringLiteral("settings"));
                   auto *pages = dialog->findChild<QTabWidget *>();
                   pages->setCurrentIndex(2);
                   wait(100);
                   save(dialog->grab().toImage(), QStringLiteral("settings-outputs"));
               });
    if (QPushButton *midi = pushButton("midi")) {
        whileModal([midi] { midi->click(); },
                   [](QWidget *dialog) { save(dialog->grab().toImage(), QStringLiteral("midi")); });
    }

    // --- The cue list over the whole screen ----------------------------------------------
    button(2)->pressed(2);
    for (QPushButton *b : window.findChildren<QPushButton *>()) {
        if (b->text() == tr("ojp::MainWindow", "Full screen"))
            b->click();
    }
    wait(800);
    save(grabWindow(&window), QStringLiteral("cue-screen"));

    Q_UNUSED(ctx);
    window.hide();
    g_sounds.removeRecursively();
    return 0;
}
