// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Settings.h"

#include <QCryptographicHash>

#include <QDir>
#include <QFile>
#include <QStandardPaths>

namespace ojp {

namespace {
constexpr int kMaxStreamHistory = 20;
constexpr int kMaxRecentProjects = 10;
}

Settings::Settings() = default;

QString Settings::libraryFile()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dir).filePath(QStringLiteral("palettes.json"));
}

QString Settings::logFile()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath(QStringLiteral("openjp.log"));
}

QString Settings::sessionFile()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath(QStringLiteral("session.lock"));
}

QString Settings::backupFolder()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dir).filePath(QStringLiteral("backups"));
}

QString Settings::builtinTimeSignal()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    const QString target = QDir(dir).filePath(QStringLiteral("time_signal.wav"));
    QFile resource(QStringLiteral(":/resources/time_signal.wav"));
    if (QFile::exists(target) && QFile(target).size() == resource.size())
        return target;
    QFile::remove(target);
    if (resource.copy(target))
        QFile::setPermissions(target, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
    return target;
}

QString Settings::outputDevice() const { return m_settings.value("audio/device").toString(); }
void Settings::setOutputDevice(const QString &name) { m_settings.setValue("audio/device", name); }
QString Settings::auxDevice() const { return m_settings.value("audio/auxDevice").toString(); }
void Settings::setAuxDevice(const QString &name) { m_settings.setValue("audio/auxDevice", name); }
double Settings::auxLevel() const { return m_settings.value("audio/auxLevel", 0.0).toDouble(); }
void Settings::setAuxLevel(double db) { m_settings.setValue("audio/auxLevel", db); }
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

QString Settings::midiPort() const { return m_settings.value("midi/port").toString(); }
void Settings::setMidiPort(const QString &port) { m_settings.setValue("midi/port", port); }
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
QString Settings::logFolder()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath(QStringLiteral("logs"));
}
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
QString Settings::announceSignal() const { return m_settings.value("announce/signal").toString(); }
QString Settings::announceJingle() const { return m_settings.value("announce/jingle").toString(); }
double Settings::announceJingleGain() const { return m_settings.value("announce/jingleGain", 0.0).toDouble(); }
bool Settings::announceEveryHour() const { return m_settings.value("announce/everyHour", false).toBool(); }
bool Settings::announceFadeStream() const { return m_settings.value("announce/fadeStream", false).toBool(); }

void Settings::setAnnounce(int minute, int second, int delay, const QString &signal, const QString &jingle,
                           double jingleGainDb, bool everyHour, bool fadeStream)
{
    m_settings.setValue("announce/minute", minute);
    m_settings.setValue("announce/second", second);
    m_settings.setValue("announce/delay", delay);
    m_settings.setValue("announce/signal", signal);
    m_settings.setValue("announce/jingle", jingle);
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

QString Settings::lastProject() const { return m_settings.value("project/last").toString(); }
void Settings::setLastProject(const QString &file) { m_settings.setValue("project/last", file); }
QStringList Settings::recentProjects() const { return m_settings.value("project/recent").toStringList(); }

void Settings::addRecentProject(const QString &file)
{
    QStringList recent = recentProjects();
    recent.removeAll(file);
    recent.prepend(file);
    while (recent.size() > kMaxRecentProjects)
        recent.removeLast();
    m_settings.setValue("project/recent", recent);
}

void Settings::removeRecentProject(const QString &file)
{
    QStringList recent = recentProjects();
    recent.removeAll(file);
    m_settings.setValue("project/recent", recent);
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
QString Settings::lastFolder() const { return m_settings.value("state/lastFolder").toString(); }
void Settings::setLastFolder(const QString &folder) { m_settings.setValue("state/lastFolder", folder); }

} // namespace ojp
