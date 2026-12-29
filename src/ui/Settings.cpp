// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Settings.h"

#include "app/DataFolder.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

#include <algorithm>

namespace ojp {

namespace {
constexpr int kMaxStreamHistory = 20;
constexpr int kMaxRecentProjects = 10;

// Where the files of the program are written.
QString computerFolder() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); }
QString dataFolder() { return DataFolder::isUsed() ? DataFolder::path() : computerFolder(); }
QString dataFile(const QString &name) { return QDir(dataFolder()).filePath(name); }
QString iniFile() { return dataFile(QStringLiteral("openjp.ini")); }

// Audio and MIDI devices do not have the same names on every system, so a shared
// data folder remembers them for each one.
bool isDeviceKey(const QString &key)
{
    return key == QLatin1String("midi/port")
           || (key.startsWith(QLatin1String("audio/"))
               && (key.endsWith(QLatin1String("device"), Qt::CaseInsensitive) || key.endsWith(QLatin1String("/channel"))));
}

QString deviceKey(const QString &key)
{
    if (!DataFolder::isUsed())
        return key;
#if defined(Q_OS_WIN)
    return key + QLatin1String("-windows");
#elif defined(Q_OS_MACOS)
    return key + QLatin1String("-macos");
#else
    return key + QLatin1String("-linux");
#endif
}

// "audio/device" for the main output, "audio/output2/device", "audio/prelisten/device".
QString outputKey(int output, const char *name)
{
    if (output == Engine::kMainOutput)
        return QStringLiteral("audio/") + QLatin1String(name);
    if (output == Engine::kPreListen)
        return QStringLiteral("audio/prelisten/") + QLatin1String(name);
    return QStringLiteral("audio/output%1/%2").arg(output + 1).arg(QLatin1String(name));
}
} // namespace

Settings::Settings()
    : m_settings(DataFolder::isUsed() ? QSettings(iniFile(), QSettings::IniFormat) : QSettings())
{
}

void Settings::fillDataFolder()
{
    if (!DataFolder::isUsed() || QFile::exists(iniFile()))
        return;
    const QSettings computer;
    Settings shared;
    const QStringList keys = computer.allKeys();
    for (const QString &key : keys)
        shared.m_settings.setValue(isDeviceKey(key) ? deviceKey(key) : key, computer.value(key));
    // Files that are already next to the data folder are remembered relative to it.
    for (const QString &key : {QStringLiteral("project/last"), QStringLiteral("announce/signal"),
                               QStringLiteral("announce/jingle"), QStringLiteral("state/lastFolder")})
        shared.setPath(key, computer.value(key).toString());
    shared.setRecentProjects(computer.value("project/recent").toStringList());
    shared.m_settings.setValue("data/created", true); // the file exists even without any setting

    const QString source = QDir(computerFolder()).filePath(QStringLiteral("palettes.json"));
    Library library;
    if (!QFile::exists(libraryFile()) && library.load(source))
        DataFolder::stored(library).save(libraryFile());
}

QString Settings::path(const QString &key) const { return DataFolder::resolved(m_settings.value(key).toString()); }
void Settings::setPath(const QString &key, const QString &path) { m_settings.setValue(key, DataFolder::stored(path)); }

QString Settings::libraryFile() { return dataFile(QStringLiteral("palettes.json")); }
QString Settings::logFile() { return dataFile(QStringLiteral("openjp.log")); }
QString Settings::sessionFile() { return dataFile(QStringLiteral("session.lock")); }
QString Settings::backupFolder() { return dataFile(QStringLiteral("backups")); }

QString Settings::builtinTimeSignal()
{
    QDir().mkpath(dataFolder());
    const QString target = dataFile(QStringLiteral("time_signal.wav"));
    QFile resource(QStringLiteral(":/resources/time_signal.wav"));
    if (QFile::exists(target) && QFile(target).size() == resource.size())
        return target;
    QFile::remove(target);
    if (resource.copy(target))
        QFile::setPermissions(target, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
    return target;
}

QString Settings::outputDevice() const { return m_settings.value(deviceKey("audio/device")).toString(); }
void Settings::setOutputDevice(const QString &name) { m_settings.setValue(deviceKey("audio/device"), name); }
QString Settings::auxDevice() const { return m_settings.value(deviceKey("audio/auxDevice")).toString(); }
void Settings::setAuxDevice(const QString &name) { m_settings.setValue(deviceKey("audio/auxDevice"), name); }
double Settings::auxLevel() const { return m_settings.value("audio/auxLevel", 0.0).toDouble(); }
void Settings::setAuxLevel(double db) { m_settings.setValue("audio/auxLevel", db); }
OutputSetups Settings::outputs() const
{
    OutputSetups outputs;
    for (int i = 0; i < Engine::kBuses; ++i) {
        OutputSetup &setup = outputs[static_cast<size_t>(i)];
        setup.name = m_settings.value(outputKey(i, "name")).toString();
        setup.device = m_settings.value(deviceKey(outputKey(i, "device"))).toString();
        setup.firstChannel = std::max(0, m_settings.value(deviceKey(outputKey(i, "channel")), 0).toInt());
        setup.fallback = m_settings.value(outputKey(i, "fallback"), true).toBool();
        setup.ceilingDb = std::clamp(m_settings.value(outputKey(i, "ceiling"), -0.1).toDouble(), -24.0, 0.0);
        setup.delayMs = std::clamp(m_settings.value(deviceKey(outputKey(i, "delay")), 0).toInt(), 0, Engine::kMaxDelayMs);
        setup.volume = i == Engine::kMainOutput ? masterVolume() : m_settings.value(outputKey(i, "volume"), 100).toInt();
    }
    return outputs;
}

void Settings::setOutputs(const OutputSetups &outputs)
{
    for (int i = 0; i < Engine::kBuses; ++i) {
        const OutputSetup &setup = outputs[static_cast<size_t>(i)];
        m_settings.setValue(outputKey(i, "name"), setup.name);
        m_settings.setValue(deviceKey(outputKey(i, "device")), setup.device);
        m_settings.setValue(deviceKey(outputKey(i, "channel")), setup.firstChannel);
        m_settings.setValue(outputKey(i, "fallback"), setup.fallback);
        m_settings.setValue(outputKey(i, "ceiling"), setup.ceilingDb);
        m_settings.setValue(deviceKey(outputKey(i, "delay")), setup.delayMs);
        setOutputVolume(i, setup.volume);
    }
}

void Settings::setOutputVolume(int output, int percent)
{
    if (output == Engine::kMainOutput)
        setMasterVolume(percent);
    else
        m_settings.setValue(outputKey(output, "volume"), percent);
}

QString Settings::backupDevice() const { return m_settings.value(deviceKey("audio/backupDevice")).toString(); }
void Settings::setBackupDevice(const QString &name) { m_settings.setValue(deviceKey("audio/backupDevice"), name); }
int Settings::masterVolume() const { return m_settings.value("audio/masterVolume", 100).toInt(); }
void Settings::setMasterVolume(int percent) { m_settings.setValue("audio/masterVolume", percent); }
double Settings::normalizeTarget() const { return m_settings.value("audio/normalizeTarget", -23.0).toDouble(); }
void Settings::setNormalizeTarget(double lufs) { m_settings.setValue("audio/normalizeTarget", lufs); }
int Settings::fadeMilliseconds() const { return m_settings.value("audio/fadeMs", 1500).toInt(); }
void Settings::setFadeMilliseconds(int ms) { m_settings.setValue("audio/fadeMs", ms); }

int Settings::remainingWarning() const { return m_settings.value("display/remainingWarning", 3).toInt(); }
void Settings::setRemainingWarning(int seconds) { m_settings.setValue("display/remainingWarning", seconds); }
QColor Settings::warningColor() const
{
    return QColor(m_settings.value("display/warningColor", QStringLiteral("#e53935")).toString());
}
void Settings::setWarningColor(const QColor &color) { m_settings.setValue("display/warningColor", color.name()); }
QString Settings::timeFormat() const
{
    return m_settings.value("display/timeFormat", QStringLiteral("HH:mm:ss")).toString();
}
void Settings::setTimeFormat(const QString &format) { m_settings.setValue("display/timeFormat", format); }
QString Settings::dateFormat() const
{
    return m_settings.value("display/dateFormat", QStringLiteral("dddd d MMMM yyyy")).toString();
}
void Settings::setDateFormat(const QString &format) { m_settings.setValue("display/dateFormat", format); }
bool Settings::featureEnabled(const QString &id) const
{
    return m_settings.value(QStringLiteral("features/") + id, true).toBool();
}
void Settings::setFeatureEnabled(const QString &id, bool on) { m_settings.setValue(QStringLiteral("features/") + id, on); }
bool Settings::featuresAsked() const { return m_settings.value("features/asked", false).toBool(); }
void Settings::setFeaturesAsked(bool asked) { m_settings.setValue("features/asked", asked); }
bool Settings::showSpectrum() const { return m_settings.value("display/spectrum", true).toBool(); }
void Settings::setShowSpectrum(bool on) { m_settings.setValue("display/spectrum", on); }
bool Settings::alwaysOnTop() const { return m_settings.value("window/alwaysOnTop", false).toBool(); }
void Settings::setAlwaysOnTop(bool on) { m_settings.setValue("window/alwaysOnTop", on); }
JingleButton::Appearance Settings::buttonAppearance() const
{
    JingleButton::Appearance a;
    a.fontFamily = m_settings.value("buttons/font").toString();
    a.bold = m_settings.value("buttons/bold", true).toBool();
    a.maxPointSize = m_settings.value("buttons/maxSize", 20.0).toDouble();
    a.showNumbers = m_settings.value("buttons/showNumbers", true).toBool();
    a.showLengths = m_settings.value("buttons/showLengths", true).toBool();
    a.volumeInPercent = m_settings.value("buttons/volumeInPercent", false).toBool();
    a.volumeSlider = m_settings.value("buttons/volumeSlider", true).toBool();
    a.iconBadges = m_settings.value("buttons/iconBadges", false).toBool();
    a.raised = m_settings.value("buttons/raised", true).toBool();
    return a;
}

void Settings::setButtonAppearance(const JingleButton::Appearance &a)
{
    m_settings.setValue("buttons/font", a.fontFamily);
    m_settings.setValue("buttons/bold", a.bold);
    m_settings.setValue("buttons/maxSize", a.maxPointSize);
    m_settings.setValue("buttons/showNumbers", a.showNumbers);
    m_settings.setValue("buttons/showLengths", a.showLengths);
    m_settings.setValue("buttons/volumeInPercent", a.volumeInPercent);
    m_settings.setValue("buttons/volumeSlider", a.volumeSlider);
    m_settings.setValue("buttons/iconBadges", a.iconBadges);
    m_settings.setValue("buttons/raised", a.raised);
}

int Settings::hotRows() const { return m_settings.value("buttons/hotRows", 1).toInt(); }
void Settings::setHotRows(int rows) { m_settings.setValue("buttons/hotRows", rows); }

QString Settings::midiPort() const { return m_settings.value(deviceKey("midi/port")).toString(); }
void Settings::setMidiPort(const QString &port) { m_settings.setValue(deviceKey("midi/port"), port); }
QString Settings::midiBindings() const { return m_settings.value("midi/bindings").toString(); }
void Settings::setMidiBindings(const QString &json) { m_settings.setValue("midi/bindings", json); }
bool Settings::midiProgramChange() const { return m_settings.value("midi/programChange", false).toBool(); }
void Settings::setMidiProgramChange(bool on) { m_settings.setValue("midi/programChange", on); }

bool Settings::checkUpdatesAtStartup() const { return m_settings.value("updates/checkAtStartup", false).toBool(); }
void Settings::setCheckUpdatesAtStartup(bool on) { m_settings.setValue("updates/checkAtStartup", on); }

QString Settings::language() const { return m_settings.value("ui/language").toString(); }
void Settings::setLanguage(const QString &code) { m_settings.setValue("ui/language", code); }
bool Settings::detailedLog() const { return m_settings.value("log/detailed", false).toBool(); }
void Settings::setDetailedLog(bool on) { m_settings.setValue("log/detailed", on); }
QString Settings::logFolder() { return dataFile(QStringLiteral("logs")); }
bool Settings::sidePanelLeft() const { return m_settings.value("ui/sidePanelLeft", false).toBool(); }
void Settings::setSidePanelLeft(bool left) { m_settings.setValue("ui/sidePanelLeft", left); }
QString Settings::colourScheme() const { return m_settings.value("ui/scheme", QStringLiteral("dark")).toString(); }
void Settings::setColourScheme(const QString &name) { m_settings.setValue("ui/scheme", name); }

QString Settings::currentPalette() const { return m_settings.value("state/palette").toString(); }
void Settings::setCurrentPalette(const QString &id) { m_settings.setValue("state/palette", id); }
bool Settings::autoMix() const { return m_settings.value("state/autoMix", false).toBool(); }
void Settings::setAutoMix(bool on) { m_settings.setValue("state/autoMix", on); }
bool Settings::autoRepeat() const { return m_settings.value("state/autoRepeat", false).toBool(); }
void Settings::setAutoRepeat(bool on) { m_settings.setValue("state/autoRepeat", on); }
bool Settings::touchPlay() const { return m_settings.value("state/touchPlay", false).toBool(); }
void Settings::setTouchPlay(bool on) { m_settings.setValue("state/touchPlay", on); }

int Settings::announceMinute() const { return m_settings.value("announce/minute", 59).toInt(); }
int Settings::announceSecond() const { return m_settings.value("announce/second", 55).toInt(); }
int Settings::announceDelay() const { return m_settings.value("announce/delay", 6).toInt(); }
QString Settings::announceSignal() const { return path("announce/signal"); }
QString Settings::announceJingle() const { return path("announce/jingle"); }
double Settings::announceJingleGain() const { return m_settings.value("announce/jingleGain", 0.0).toDouble(); }
bool Settings::announceEveryHour() const { return m_settings.value("announce/everyHour", false).toBool(); }
bool Settings::announceFadeStream() const { return m_settings.value("announce/fadeStream", false).toBool(); }

void Settings::setAnnounce(int minute, int second, int delay, const QString &signal, const QString &jingle,
                           double jingleGainDb, bool everyHour, bool fadeStream)
{
    m_settings.setValue("announce/minute", minute);
    m_settings.setValue("announce/second", second);
    m_settings.setValue("announce/delay", delay);
    setPath("announce/signal", signal);
    setPath("announce/jingle", jingle);
    m_settings.setValue("announce/jingleGain", jingleGainDb);
    m_settings.setValue("announce/everyHour", everyHour);
    m_settings.setValue("announce/fadeStream", fadeStream);
}

QStringList Settings::streamHistory() const { return m_settings.value("stream/history").toStringList(); }

void Settings::addStreamUrl(const QString &url)
{
    QStringList history = streamHistory();
    history.removeAll(url);
    history.prepend(url);
    while (history.size() > kMaxStreamHistory)
        history.removeLast();
    m_settings.setValue("stream/history", history);
}

QString Settings::lastProject() const { return path("project/last"); }
void Settings::setLastProject(const QString &file) { setPath("project/last", file); }
QStringList Settings::recentProjects() const
{
    QStringList recent = m_settings.value("project/recent").toStringList();
    for (QString &file : recent)
        file = DataFolder::resolved(file);
    return recent;
}

void Settings::setRecentProjects(QStringList files)
{
    for (QString &file : files)
        file = DataFolder::stored(file);
    m_settings.setValue("project/recent", files);
}

void Settings::addRecentProject(const QString &file)
{
    QStringList recent = recentProjects();
    recent.removeAll(file);
    recent.prepend(file);
    while (recent.size() > kMaxRecentProjects)
        recent.removeLast();
    setRecentProjects(recent);
}

void Settings::removeRecentProject(const QString &file)
{
    QStringList recent = recentProjects();
    recent.removeAll(file);
    setRecentProjects(recent);
}

QByteArray Settings::windowGeometry() const { return m_settings.value("window/geometry").toByteArray(); }
void Settings::setWindowGeometry(const QByteArray &geometry) { m_settings.setValue("window/geometry", geometry); }
QString Settings::cueGoKey() const { return m_settings.value("cues/goKey", QStringLiteral("Space")).toString(); }
QString Settings::cueUndoKey() const { return m_settings.value("cues/undoKey", QStringLiteral("Backspace")).toString(); }
void Settings::setCueUndoKey(const QString &key) { m_settings.setValue("cues/undoKey", key); }
void Settings::setCueGoKey(const QString &key) { m_settings.setValue("cues/goKey", key); }
double Settings::fadeAllSeconds() const { return m_settings.value("cues/fadeAllSeconds", 3.0).toDouble(); }
void Settings::setFadeAllSeconds(double seconds) { m_settings.setValue("cues/fadeAllSeconds", seconds); }
bool Settings::showMode() const { return m_settings.value("show/mode", false).toBool(); }
void Settings::setShowMode(bool on) { m_settings.setValue("show/mode", on); }
QString Settings::showCodeHash() const { return m_settings.value("show/codeHash").toString(); }
void Settings::setShowCode(const QString &code)
{
    if (code.isEmpty())
        m_settings.remove("show/codeHash");
    else
        m_settings.setValue("show/codeHash", hashCode(code));
}
QString Settings::hashCode(const QString &code)
{
    return QString::fromLatin1(QCryptographicHash::hash(code.toUtf8(), QCryptographicHash::Sha256).toHex());
}
int Settings::cueCursor() const { return m_settings.value("cues/cursor", 0).toInt(); }
void Settings::setCueCursor(int index) { m_settings.setValue("cues/cursor", index); }
bool Settings::preload() const { return m_settings.value("audio/preload", true).toBool(); }
void Settings::setPreload(bool on) { m_settings.setValue("audio/preload", on); }
int Settings::preloadMegabytes() const { return m_settings.value("audio/preloadMb", 1024).toInt(); }
void Settings::setPreloadMegabytes(int mb) { m_settings.setValue("audio/preloadMb", mb); }
int Settings::sideTab() const { return m_settings.value("window/sideTab", 0).toInt(); }
void Settings::setSideTab(int index) { m_settings.setValue("window/sideTab", index); }
QString Settings::lastFolder() const { return path("state/lastFolder"); }
void Settings::setLastFolder(const QString &folder) { setPath("state/lastFolder", folder); }

} // namespace ojp
