// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "TestUtils.h"
#include "app/Backups.h"
#include "app/DataFolder.h"
#include "app/EventLog.h"
#include "app/Log.h"
#include "app/Preloader.h"
#include "app/UpdateChecker.h"
#include "model/Collect.h"
#include "model/CueCsv.h"
#include "model/LegacyImport.h"
#include "model/History.h"
#include "model/MidiMap.h"
#include "model/Palette.h"
#include "model/Project.h"
#include "model/Relink.h"

#include <cmath>
#include <QDir>
#include <QJsonArray>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QJsonArray>
#include <QTest>

using namespace ojp;

// The first thing of `before` that `after` does not hold any more, or nothing.
// What `after` holds in addition is fine: newer versions add settings.
QString lost(const QJsonValue &before, const QJsonValue &after, const QString &where)
{
    if (before.isObject()) {
        const QJsonObject object = before.toObject();
        for (auto it = object.begin(); it != object.end(); ++it) {
            const QString problem = lost(it.value(), after.toObject().value(it.key()), where + QLatin1Char('.') + it.key());
            if (!problem.isEmpty())
                return problem;
        }
        return QString();
    }
    if (before.isArray()) {
        const QJsonArray array = before.toArray();
        if (after.toArray().size() < array.size())
            return where + QStringLiteral(" is shorter");
        for (int i = 0; i < array.size(); ++i) {
            const QString problem = lost(array[i], after.toArray()[i], where + QStringLiteral("[%1]").arg(i));
            if (!problem.isEmpty())
                return problem;
        }
        return QString();
    }
    return before == after ? QString() : where;
}

QJsonObject readJson(const QString &file)
{
    QFile in(file);
    return in.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(in.readAll()).object() : QJsonObject();
}

class TestModel : public QObject {
    Q_OBJECT
private slots:
    void filesOfPublishedVersionsLoseNothing_data()
    {
        QTest::addColumn<QString>("folder");
        const QDir data(QStringLiteral(OJP_TEST_DATA));
        const QStringList versions = data.entryList({QStringLiteral("v*")}, QDir::Dirs);
        for (const QString &version : versions)
            QTest::newRow(qPrintable(version)) << data.filePath(version);
    }

    void filesOfPublishedVersionsLoseNothing()
    {
        QFETCH(QString, folder);
        QString error;

        const QString palettes = folder + QStringLiteral("/palettes.json");
        const QJsonObject old = readJson(palettes);
        QVERIFY(!old.isEmpty());
        Library library;
        QVERIFY2(library.load(palettes, &error), qPrintable(error));
        QCOMPARE(lost(old, QJsonDocument::fromJson(library.toJson()).object(), QStringLiteral("palettes")), QString());

        const QString show = folder + QStringLiteral("/show.ojp");
        const QJsonObject oldShow = readJson(show);
        QVERIFY(!oldShow.isEmpty());
        Project project;
        QVERIFY2(project.load(show, &error), qPrintable(error));
        QCOMPARE(lost(oldShow, QJsonDocument::fromJson(project.toJson(show)).object(), QStringLiteral("show")), QString());
    }

    void dataFolderIsFoundNextToTheProgramOrAbove()
    {
        QTemporaryDir stick;
        const QDir root(stick.path());
        QVERIFY(root.mkpath(QStringLiteral("Windows/OpenJinglePalette")));
        const QString program = root.filePath(QStringLiteral("Windows/OpenJinglePalette"));
        QVERIFY(DataFolder::find(program).isEmpty());
        QVERIFY(root.mkpath(DataFolder::folderName()));
        QCOMPARE(DataFolder::find(program), root.filePath(DataFolder::folderName()));
        QCOMPARE(DataFolder::find(stick.path()), root.filePath(DataFolder::folderName()));
        QVERIFY(root.mkpath(QStringLiteral("a/b/c")));
        QVERIFY(DataFolder::find(root.filePath(QStringLiteral("a/b/c"))).isEmpty()); // too far below
    }

    void theFolderOfAnAppImageIsThatOfItsFile()
    {
        const QString mounted = QStringLiteral("/tmp/.mount_abc");
        const QString binaries = mounted + QStringLiteral("/usr/bin");
        const QString appImage = QStringLiteral("/media/stick/Linux/OpenJinglePalette.AppImage");
        // Windows adds its drive letter to such a path.
        QCOMPARE(DataFolder::programFolder(binaries, appImage, mounted), QFileInfo(appImage).absolutePath());
        // Variables inherited from another AppImage do not count.
        QCOMPARE(DataFolder::programFolder(QStringLiteral("/usr/bin"), appImage, mounted), QStringLiteral("/usr/bin"));
        QCOMPARE(DataFolder::programFolder(binaries, QString(), QString()), binaries);
    }

    void pathsOfTheStickAreStoredRelativeToIt()
    {
        QTemporaryDir stick;
        const QDir root(stick.path());
        const QString inside = root.filePath(QStringLiteral("Sounds/door.wav"));
        const QString outside = QDir::rootPath() + QStringLiteral("elsewhere/bell.wav");
        QCOMPARE(DataFolder::stored(inside), inside); // not in use: nothing changes

        DataFolder::use(root.filePath(DataFolder::folderName()));
        Library library;
        library.palettes.append(Palette::create(QStringLiteral("One")));
        library.palettes[0].jingles[0].path = inside;
        library.hot.jingles[0].path = outside;
        const Library stored = DataFolder::stored(library);
        QCOMPARE(stored.palettes[0].jingles[0].path, QStringLiteral("Sounds/door.wav"));
        QCOMPARE(stored.hot.jingles[0].path, outside);
        const Library back = DataFolder::resolved(stored);
        QCOMPARE(back.palettes[0].jingles[0].path, inside);
        QCOMPARE(back.hot.jingles[0].path, outside);
        DataFolder::use(QString());
    }

    void displayName()
    {
        Jingle j;
        j.path = QStringLiteral("/music/Station_ID_long.mp3");
        QCOMPARE(j.displayName(), QStringLiteral("Station ID long"));
        j.path = QStringLiteral("C:\\Jingles\\Morning_show.wav");
        QCOMPARE(j.displayName(), QStringLiteral("Morning show"));
        j.path = QStringLiteral("http://radio.example.org:8000/live.mp3");
        QCOMPARE(j.displayName(), QStringLiteral("live"));
    }

    void volumePercentConversion()
    {
        // 100 % is the original level; the percent scale is the linear amplitude.
        QCOMPARE(std::lround(gainFromDb(0.0) * 100.0), 100L);
        QCOMPARE(std::lround(gainFromDb(dbFromGain(0.5)) * 100.0), 50L);
        QCOMPARE(std::lround(gainFromDb(-6.0) * 100.0), 50L);
        QCOMPARE(std::lround(gainFromDb(12.0) * 100.0), 398L);
        QCOMPARE(std::lround(gainFromDb(-40.0) * 100.0), 1L);
    }

    void gridResize()
    {
        Palette p = Palette::create(QStringLiteral("Grid"));
        QCOMPARE(p.rows, 5);
        QCOMPARE(p.columns, 6);
        QCOMPARE(p.jingles.size(), 30);
        p.jingles[7].path = QStringLiteral("/row1-col1.wav"); // row 1, column 1
        p.jingles[29].path = QStringLiteral("/last.wav");     // row 4, column 5
        // Buttons keep their row and column when the grid changes.
        p.setGrid(6, 8);
        QCOMPARE(p.jingles.size(), 48);
        QCOMPARE(p.jingles[1 * 8 + 1].path, QStringLiteral("/row1-col1.wav"));
        QCOMPARE(p.jingles[4 * 8 + 5].path, QStringLiteral("/last.wav"));
        QVERIFY(p.jingles[7].isEmpty());
        // Shrinking drops what is outside.
        p.setGrid(2, 3);
        QCOMPARE(p.jingles.size(), 6);
        QCOMPARE(p.jingles[1 * 3 + 1].path, QStringLiteral("/row1-col1.wav"));
        // The size is limited.
        p.setGrid(50, 50);
        QCOMPARE(p.rows, Palette::kMaxRows);
        QCOMPARE(p.columns, Palette::kMaxColumns);
        p.setGrid(0, 0);
        QCOMPARE(p.rows, Palette::kMinRows);
        QCOMPARE(p.columns, Palette::kMinColumns);
    }

    void rowInsertAndRemove()
    {
        Palette p = Palette::create(QStringLiteral("Rows"));
        p.jingles[0].path = QStringLiteral("/first.wav");   // row 0
        p.jingles[19].path = QStringLiteral("/fourth.wav"); // row 3, column 1
        p.jingles[21].path = QStringLiteral("/fourth2.wav"); // row 3, column 3
        QCOMPARE(p.assignedInRow(3), (QVector<int>{19, 21}));
        QVERIFY(p.assignedInRow(1).isEmpty());
        QVERIFY(p.assignedInRow(9).isEmpty());

        // The following rows move down.
        QVERIFY(p.insertRow(1));
        QCOMPARE(p.rows, 6);
        QCOMPARE(p.jingles.size(), 36);
        QCOMPARE(p.jingles[0].path, QStringLiteral("/first.wav"));
        QVERIFY(p.assignedInRow(1).isEmpty());
        QCOMPARE(p.jingles[4 * 6 + 1].path, QStringLiteral("/fourth.wav"));

        // Insert at the bottom, then remove the empty row again.
        QVERIFY(p.insertRow(p.rows));
        QCOMPARE(p.rows, 7);
        QVERIFY(p.removeRow(1));
        QCOMPARE(p.rows, 6);
        QCOMPARE(p.jingles[3 * 6 + 1].path, QStringLiteral("/fourth.wav"));
        QCOMPARE(p.jingles[3 * 6 + 3].path, QStringLiteral("/fourth2.wav"));

        // Limits.
        while (p.rows < Palette::kMaxRows)
            QVERIFY(p.insertRow(0));
        QVERIFY(!p.insertRow(0));
        while (p.rows > Palette::kMinRows)
            QVERIFY(p.removeRow(p.rows - 1));
        QVERIFY(!p.removeRow(0));
        QCOMPARE(p.jingles.size(), p.columns);
    }

    void columnInsertAndRemove()
    {
        Palette p = Palette::create(QStringLiteral("Columns"));
        p.jingles[0].path = QStringLiteral("/a.wav");  // row 0, column 0
        p.jingles[8].path = QStringLiteral("/b.wav");  // row 1, column 2
        p.jingles[29].path = QStringLiteral("/c.wav"); // row 4, column 5
        QCOMPARE(p.assignedInColumn(2), (QVector<int>{8}));
        QVERIFY(p.assignedInColumn(1).isEmpty());
        QVERIFY(p.assignedInColumn(-1).isEmpty());

        // The following columns move to the right.
        QVERIFY(p.insertColumn(2));
        QCOMPARE(p.columns, 7);
        QCOMPARE(p.jingles.size(), 35);
        QCOMPARE(p.jingles[0].path, QStringLiteral("/a.wav"));
        QCOMPARE(p.jingles[1 * 7 + 3].path, QStringLiteral("/b.wav"));
        QCOMPARE(p.jingles[4 * 7 + 6].path, QStringLiteral("/c.wav"));
        QVERIFY(p.assignedInColumn(2).isEmpty());

        // Remove the empty column again, and a column at the end.
        QVERIFY(p.removeColumn(2));
        QCOMPARE(p.columns, 6);
        QCOMPARE(p.jingles[8].path, QStringLiteral("/b.wav"));
        QVERIFY(p.insertColumn(p.columns));
        QVERIFY(p.removeColumn(6));
        QCOMPARE(p.jingles[29].path, QStringLiteral("/c.wav"));

        // Limits.
        while (p.columns < Palette::kMaxColumns)
            QVERIFY(p.insertColumn(0));
        QVERIFY(!p.insertColumn(0));
        QCOMPARE(p.jingles.size(), p.rows * Palette::kMaxColumns);
        while (p.columns > Palette::kMinColumns)
            QVERIFY(p.removeColumn(0));
        QVERIFY(!p.removeColumn(0));
    }

    void freeLineBeforeDelete()
    {
        Palette p = Palette::create(QStringLiteral("Free"));
        p.jingles[18].path = QStringLiteral("/x.wav"); // row 3, column 0
        p.jingles[21].path = QStringLiteral("/y.wav"); // row 3, column 3
        p.jingles[24].path = QStringLiteral("/z.wav"); // row 4, column 0 (in the way)
        QVERIFY(p.freeRow(3));
        QVERIFY(p.assignedInRow(3).isEmpty());
        // The nearest free buttons after the row are used, in order.
        QCOMPARE(p.jingles[25].path, QStringLiteral("/x.wav"));
        QCOMPARE(p.jingles[26].path, QStringLiteral("/y.wav"));
        QCOMPARE(p.jingles[24].path, QStringLiteral("/z.wav"));
        QVERIFY(p.removeRow(3));
        QCOMPARE(p.rows, 4);
        QCOMPARE(p.jingles.size(), 24);

        // Columns, wrapping around at the end of the palette.
        Palette q = Palette::create(QStringLiteral("Free2"));
        q.jingles[5].path = QStringLiteral("/a.wav");  // row 0, column 5
        q.jingles[29].path = QStringLiteral("/b.wav"); // row 4, column 5
        QVERIFY(q.freeColumn(5));
        QVERIFY(q.assignedInColumn(5).isEmpty());
        QCOMPARE(q.jingles[0].path, QStringLiteral("/a.wav")); // wrapped around, order kept
        QCOMPARE(q.jingles[1].path, QStringLiteral("/b.wav"));

        // Not enough room: nothing changes.
        Palette full = Palette::create(QStringLiteral("Full"));
        full.setGrid(1, 3);
        for (Jingle &jingle : full.jingles)
            jingle.path = QStringLiteral("/f.wav");
        const Palette before = full;
        QVERIFY(!full.freeColumn(1));
        QCOMPARE(full.jingles, before.jingles);
        QVERIFY(!full.freeRow(5));
    }

    void filtersRoundTripAndStayInRange()
    {
        Jingle j = Jingle::fromPath(QStringLiteral("/a.wav"));
        j.effects.highPass = 300.0;
        j.effects.lowPass = 4000.0;
        QVERIFY(j.effects.hasFilters() && !j.effects.isNeutral());
        j.effects.distortion = 35.0;
        j.effects.crushBits = 8.0;
        j.effects.crushRate = 8000.0;
        j.effects.compThreshold = -18.0;
        j.effects.compRatio = 6.0;
        j.effects.compAttack = 5.0;
        j.effects.compRelease = 300.0;
        j.effects.compMakeup = 3.0;
        j.effects.limitCeiling = -3.0;
        j.effects.echoMix = 40.0;
        j.effects.echoTime = 500.0;
        j.effects.echoRepeats = 60.0;
        QCOMPARE(Jingle::fromJson(j.toJson()), j);
        const Jingle plain = Jingle::fromPath(QStringLiteral("/b.wav"));
        QVERIFY(!plain.toJson().contains(QStringLiteral("filters")) && !plain.toJson().contains(QStringLiteral("echo"))
                && !plain.toJson().contains(QStringLiteral("distortion")) && !plain.toJson().contains(QStringLiteral("crusher"))
                && !plain.toJson().contains(QStringLiteral("compressor")) && !plain.toJson().contains(QStringLiteral("limiter")));
        QJsonObject odd = plain.toJson();
        QJsonObject filters;
        filters.insert(QStringLiteral("highPass"), 50000.0);
        filters.insert(QStringLiteral("lowPass"), 3.0);
        odd.insert(QStringLiteral("filters"), filters);
        const Jingle clamped = Jingle::fromJson(odd);
        QCOMPARE(clamped.effects.highPass, Effects::kMaxHighPassHz);
        QCOMPARE(clamped.effects.lowPass, Effects::kMinLowPassHz);
        // The compressor and the limiter come back in range too.
        QJsonObject compressor;
        compressor.insert(QStringLiteral("threshold"), -500.0);
        compressor.insert(QStringLiteral("ratio"), 99.0);
        compressor.insert(QStringLiteral("attack"), 0.0);
        odd.insert(QStringLiteral("compressor"), compressor);
        odd.insert(QStringLiteral("limiter"), -90.0);
        const Jingle dynamic = Jingle::fromJson(odd);
        QCOMPARE(dynamic.effects.compThreshold, Effects::kMinThresholdDb);
        QCOMPARE(dynamic.effects.compRatio, Effects::kMaxRatio);
        QCOMPARE(dynamic.effects.compAttack, Effects::kMinAttackMs);
        QCOMPARE(dynamic.effects.limitCeiling, Effects::kMinCeilingDb);
    }

    void panFadesAndOffsetRoundTrip()
    {
        Jingle j = Jingle::fromPath(QStringLiteral("/a.wav"));
        j.offsetSeconds = 1.5;
        j.effects.pan = -40.0;
        j.effects.width = 0.0;
        j.effects.varyPitch = 1.5;
        j.effects.varyVolume = 3.0;
        j.effects.fadeIn = 0.5;
        j.effects.fadeOut = 2.0;
        j.effects.fadeCurve = FadeCurve::SCurve;
        QVERIFY(!j.effects.isNeutral());
        const Jingle back = Jingle::fromJson(j.toJson());
        QCOMPARE(back, j);
        QCOMPARE(back.offsetSeconds, 1.5);
        QCOMPARE(back.effects.pan, -40.0);
        QCOMPARE(back.effects.fadeOut, 2.0);
        QVERIFY(back.effects.fadeCurve == FadeCurve::SCurve);

        // Neutral values leave no trace in the file, and wrong values are brought back in range.
        const Jingle plain = Jingle::fromPath(QStringLiteral("/b.wav"));
        const QJsonObject object = plain.toJson();
        QVERIFY(!object.contains(QStringLiteral("pan")) && !object.contains(QStringLiteral("width")) && !object.contains(QStringLiteral("vary")) && !object.contains(QStringLiteral("fade"))
                && !object.contains(QStringLiteral("offset")));
        QJsonObject odd = object;
        odd.insert(QStringLiteral("pan"), 900.0);
        odd.insert(QStringLiteral("width"), 900.0);
        QJsonObject wild;
        wild.insert(QStringLiteral("pitch"), 50.0);
        wild.insert(QStringLiteral("volume"), -2.0);
        odd.insert(QStringLiteral("vary"), wild);
        odd.insert(QStringLiteral("offset"), -3.0);
        QJsonObject fade;
        fade.insert(QStringLiteral("in"), 99.0);
        fade.insert(QStringLiteral("curve"), 42);
        odd.insert(QStringLiteral("fade"), fade);
        const Jingle clamped = Jingle::fromJson(odd);
        QCOMPARE(clamped.effects.pan, 100.0);
        QCOMPARE(clamped.effects.width, Effects::kMaxWidth);
        QCOMPARE(clamped.effects.varyPitch, Effects::kMaxVaryPitch);
        QCOMPARE(clamped.effects.varyVolume, 0.0);
        QCOMPARE(clamped.offsetSeconds, 0.0);
        QCOMPARE(clamped.effects.fadeIn, Effects::kMaxFadeSeconds);
        QVERIFY(clamped.effects.fadeCurve == FadeCurve::SCurve);
    }

    void normalizationRoundTripAndGain()
    {
        Jingle j = Jingle::fromPath(QStringLiteral("/a.wav"));
        j.gainDb = -2.0;
        QCOMPARE(j.effectiveGainDb(-23.0), -2.0); // off: untouched
        j.normalize = true;
        QVERIFY(!j.hasLoudness());
        QCOMPARE(j.effectiveGainDb(-23.0), -2.0); // unknown loudness: untouched
        j.setLoudness(-17.0);
        QVERIFY(j.hasLoudness());
        QCOMPARE(j.effectiveGainDb(-23.0), -8.0); // 6 LU too loud, plus the manual -2
        QCOMPARE(j.effectiveGainDb(-14.0), 1.0);

        const Jingle back = Jingle::fromJson(j.toJson());
        QCOMPARE(back, j);
        QVERIFY(back.normalize && back.hasLoudness());
        QCOMPARE(back.loudness, -17.0);

        // The measure belongs to the file: another sound makes it unknown.
        Jingle other = j;
        other.path = QStringLiteral("/b.wav");
        QVERIFY(!other.hasLoudness());
        QCOMPARE(other.effectiveGainDb(-23.0), -2.0);
        QVERIFY(!other.toJson().contains(QStringLiteral("loudness")));

        // Pasting settings carries the switch but not the measure.
        Jingle target = Jingle::fromPath(QStringLiteral("/c.wav"));
        target.copySettingsFrom(j);
        QVERIFY(target.normalize && !target.hasLoudness());

        QVERIFY(!Jingle::fromPath(QStringLiteral("/d.wav")).toJson().contains(QStringLiteral("normalize")));
    }

    void groupsRoundTripAndAreCleanedUp()
    {
        Library library;
        library.palettes.append(Palette::create(QStringLiteral("A")));
        library.palettes.append(Palette::create(QStringLiteral("B")));
        const Group storm = library.addGroup(QStringLiteral("Storm"));
        QCOMPARE(library.addGroup(QStringLiteral("storm")).name, QStringLiteral("storm (2)"));
        library.palettes[0].jingles[0] = Jingle::fromPath(QStringLiteral("/thunder.wav"));
        library.palettes[0].jingles[0].groupId = storm.id;
        library.palettes[1].jingles[7] = Jingle::fromPath(QStringLiteral("/rain.wav"));
        library.palettes[1].jingles[7].groupId = storm.id;
        library.palettes[1].jingles[7].groupAction = GroupAction::FadeTo;
        library.palettes[1].jingles[7].groupDelay = 2.0;
        library.palettes[1].jingles[7].groupGainDb = -12.0;
        library.palettes[1].jingles[7].groupFade = 1.5;
        library.hot.jingles[3] = Jingle::fromPath(QStringLiteral("/door.wav"));
        library.hot.jingles[3].groupId = storm.id;
        // Ducking is kept with the button, and absent from buttons that do not duck.
        library.palettes[0].jingles[1] = Jingle::fromPath(QStringLiteral("/voice.wav"));
        library.palettes[0].jingles[1].duck = true;
        library.palettes[0].jingles[1].duckDb = -9.5;
        library.palettes[0].jingles[1].duckDown = 0.2;
        library.palettes[0].jingles[1].duckUp = 2.5;
        library.palettes[0].jingles[1].duckPaletteOnly = true;
        QVERIFY(!library.palettes[0].jingles[0].toJson().contains(QStringLiteral("duck")));
        QCOMPARE(library.memberCount(storm.id), 3);
        QVERIFY(library.palettes[0].jingles[0].startsGroup());
        QVERIFY(!library.palettes[1].jingles[7].startsGroup());

        Library back;
        QVERIFY(back.fromJson(library.toJson()));
        QCOMPARE(back.groups.size(), 2);
        QCOMPARE(back.palettes[1].jingles[7], library.palettes[1].jingles[7]);
        QVERIFY(back.palettes[1].jingles[7].groupAction == GroupAction::FadeTo);
        QCOMPARE(back.palettes[1].jingles[7].groupGainDb, -12.0);
        QCOMPARE(back.memberCount(storm.id), 3);
        QCOMPARE(back.palettes[0].jingles[1], library.palettes[0].jingles[1]);
        QVERIFY(back.palettes[0].jingles[1].duck);
        QCOMPARE(back.palettes[0].jingles[1].duckDb, -9.5);
        QCOMPARE(back.palettes[0].jingles[1].duckUp, 2.5);
        QVERIFY(back.palettes[0].jingles[1].duckPaletteOnly);
        QVERIFY(!back.palettes[0].jingles[0].duck);

        // Ducking can target a group; deleting the group clears it.
        library.palettes[0].jingles[1].duckPaletteOnly = false; // the dialog keeps one scope only
        library.palettes[0].jingles[1].duckGroupId = storm.id;
        Library grouped;
        QVERIFY(grouped.fromJson(library.toJson()));
        QCOMPARE(grouped.palettes[0].jingles[1].duckGroupId, storm.id);
        QCOMPARE(grouped.palettes[0].jingles[1], library.palettes[0].jingles[1]);
        grouped.removeGroup(storm.id);
        QVERIFY(grouped.palettes[0].jingles[1].duckGroupId.isEmpty());
        QVERIFY(grouped.palettes[0].jingles[1].duck);

        // A button of an unknown group leaves it when loaded.
        Library odd = library;
        odd.groups.clear();
        Library loaded;
        QVERIFY(loaded.fromJson(odd.toJson()));
        QVERIFY(loaded.palettes[0].jingles[0].groupId.isEmpty());

        // Deleting a group frees its members, who keep their sounds and settings.
        back.removeGroup(storm.id);
        QCOMPARE(back.groups.size(), 1);
        QCOMPARE(back.memberCount(storm.id), 0);
        QCOMPARE(back.palettes[1].jingles[7].path, QStringLiteral("/rain.wav"));
        QVERIFY(back.palettes[1].jingles[7].groupId.isEmpty());
        QCOMPARE(back.palettes[1].jingles[7].groupDelay, 0.0);

        // Nothing about groups is written for a plain button.
        QVERIFY(!Jingle::fromPath(QStringLiteral("/x.wav")).toJson().contains(QStringLiteral("group")));
    }

    void theRepeatedPartRoundTrips()
    {
        Library library;
        Palette palette = Palette::create(QStringLiteral("P"));
        Jingle &jingle = palette.jingles[0];
        jingle.path = QStringLiteral("/a.wav");
        jingle.loop = true;
        QVERIFY(!jingle.hasLoopPart());
        QVERIFY(jingle.isEndless());
        jingle.loopFrom = 2.5;
        jingle.loopTo = 7.25;
        jingle.loopCount = 3;
        QVERIFY(jingle.hasLoopPart());
        QVERIFY(!jingle.isEndless()); // the part takes the place of the loop, and it ends
        palette.jingles[1].path = QStringLiteral("/b.wav");
        palette.jingles[1].loopTo = 1.0;
        QVERIFY(palette.jingles[1].isEndless());
        library.palettes.append(palette);
        Library back;
        QVERIFY(back.fromJson(library.toJson()));
        QVERIFY(back.palettes[0].jingles[0] == jingle);
        QVERIFY(back.palettes[0].jingles[1] == palette.jingles[1]);
        // A part that ends before it begins is no part.
        QJsonObject object = jingle.toJson();
        object.insert(QStringLiteral("loopPart"), QJsonObject{{QStringLiteral("from"), 5.0}, {QStringLiteral("to"), 4.0}});
        QVERIFY(!Jingle::fromJson(object).hasLoopPart());
        QCOMPARE(groupActionFromName(groupActionName(GroupAction::Devamp)), GroupAction::Devamp);
    }

    void aListOfSoundsRoundTrips()
    {
        Jingle jingle = Jingle::fromPath(QStringLiteral("/a.wav"));
        jingle.startSeconds = 2.0;
        jingle.gainDb = -3.0;
        jingle.setLoudness(-20.0);
        QVERIFY(!jingle.hasList());
        QVERIFY(!jingle.toJson().contains(QStringLiteral("tracks")));
        jingle.tracks = {{QStringLiteral("/b.wav"), 0.0, QString(), QStringLiteral("12-ab")},
                         {QStringLiteral("/c.wav"), 0.0, QString(), QString()}};
        jingle.crossfade = 2.5;
        QVERIFY(jingle.isPlaylist());
        QCOMPARE(jingle.pathsWithoutLoudness(), (QStringList{QStringLiteral("/b.wav"), QStringLiteral("/c.wav")}));
        jingle.setLoudnessOf(QStringLiteral("/c.wav"), -10.0);
        QVERIFY(Jingle::fromJson(jingle.toJson()) == jingle);
        jingle.listMode = Jingle::ListMode::Random;
        const Jingle back = Jingle::fromJson(jingle.toJson());
        QVERIFY(back == jingle);
        QCOMPARE(back.tracks[0].fingerprint, QStringLiteral("12-ab"));
        QCOMPARE(back.paths(), (QStringList{QStringLiteral("/a.wav"), QStringLiteral("/b.wav"), QStringLiteral("/c.wav")}));
        // The volume is for all of them, the positions for the first.
        QCOMPARE(back.forTrack(0).startSeconds, 2.0);
        const Jingle third = back.forTrack(2);
        QCOMPARE(third.path, QStringLiteral("/c.wav"));
        QCOMPARE(third.startSeconds, 0.0);
        QCOMPARE(third.gainDb, -3.0);
        QCOMPARE(third.loudness, -10.0);
        QVERIFY(third.hasLoudness() && !third.hasList());
    }

    void markersKeepTheirCue()
    {
        Library library;
        Palette palette = Palette::create(QStringLiteral("P"));
        palette.jingles[0].path = QStringLiteral("/a.wav");
        library.palettes.append(palette);
        Cue cue;
        cue.number = QStringLiteral("Q1");
        library.cues = {cue, cue};
        library.ensureCueIds();
        const QString first = library.cues[0].id;
        const QString second = library.cues[1].id;
        QVERIFY(!first.isEmpty() && first != second);
        library.ensureCueIds();
        QCOMPARE(library.cues[0].id, first); // given once
        library.palettes[0].jingles[0].markers = {{4.0, QString(), second}, {1.5, QStringLiteral("drum"), first}};
        library.palettes[0].jingles[0].sortMarkers();
        Library back;
        QVERIFY(back.fromJson(library.toJson()));
        QVERIFY(back.palettes[0].jingles[0] == library.palettes[0].jingles[0]);
        QCOMPARE(back.palettes[0].jingles[0].markers[0].name, QStringLiteral("drum"));
        // The cue moves with its marker; without its cue the marker stays, as a landmark.
        back.cues.swapItemsAt(0, 1);
        QCOMPARE(back.indexOfCue(first), 1);
        back.cues.removeAt(1);
        back.pruneCues();
        QCOMPARE(back.palettes[0].jingles[0].markers.size(), 2);
        QVERIFY(back.palettes[0].jingles[0].markers[0].cueId.isEmpty());
        QCOMPARE(back.palettes[0].jingles[0].markers[1].cueId, second);
    }

    void outputsRoundTrip()
    {
        Library library;
        library.palettes.append(Palette::create(QStringLiteral("A")));
        library.palettes[0].jingles[0] = Jingle::fromPath(QStringLiteral("/a.wav"));
        library.palettes[0].jingles[0].outputs = 0b101; // outputs 1 and 3
        library.groups.append(Group{QStringLiteral("g"), QStringLiteral("Storm"), 0b10});
        Cue cue;
        cue.title = QStringLiteral("Phone");
        cue.outputs = 0b1000;
        library.cues = {cue};
        QCOMPARE(library.usedOutputs(), OutputMask(0b1111));

        const QJsonObject json = library.palettes[0].jingles[0].toJson();
        QCOMPARE(json.value(QStringLiteral("outputs")).toArray(), (QJsonArray{1, 3}));
        Library back;
        QVERIFY(back.fromJson(library.toJson()));
        QCOMPARE(back.palettes[0].jingles[0], library.palettes[0].jingles[0]);
        QCOMPARE(back.groups[0].outputs, OutputMask(0b10));
        QCOMPARE(back.cues[0], cue);
        // Nothing is written when nothing was chosen, and numbers out of range are ignored.
        QVERIFY(!Jingle::fromPath(QStringLiteral("/a.wav")).toJson().contains(QStringLiteral("outputs")));
        QJsonObject odd{{QStringLiteral("path"), QStringLiteral("/a.wav")}, {QStringLiteral("outputs"), QJsonArray{0, 2, 9, -1}}};
        QCOMPARE(Jingle::fromJson(odd).outputs, OutputMask(0b10));
    }

    void cuesRoundTripAndFollowTheirButtons()
    {
        Library library;
        library.palettes.append(Palette::create(QStringLiteral("A")));
        library.palettes[0].jingles[4] = Jingle::fromPath(QStringLiteral("/door.wav"));
        library.hot.jingles[2] = Jingle::fromPath(QStringLiteral("/music.wav"));
        const QString door = library.ensureUid(library.palettes[0].id, 4);
        const QString music = library.ensureUid(QStringLiteral("hot"), 2);
        QVERIFY(!door.isEmpty() && door != music);
        QCOMPARE(library.ensureUid(library.palettes[0].id, 4), door); // stable
        QVERIFY(library.ensureUid(library.palettes[0].id, 999).isEmpty());

        Cue cue;
        cue.number = QStringLiteral("Q12");
        cue.title = QStringLiteral("The postman enters");
        cue.note = QStringLiteral("Wait for the line");
        cue.script = QStringLiteral("p. 14");
        CueStep step;
        step.uid = door;
        step.delay = 1.5;
        CueStep fade;
        fade.uid = music;
        fade.action = GroupAction::FadeTo;
        fade.gainDb = -12.0;
        fade.fade = 2.0;
        cue.steps = {step, fade};
        cue.follow = CueFollow::AfterEnd;
        cue.followDelay = 0.5;
        library.cues = {cue};
        QCOMPARE(cue.label(), QStringLiteral("Q12 — The postman enters"));

        Library back;
        QVERIFY(back.fromJson(library.toJson()));
        QCOMPARE(back.cues.size(), 1);
        QCOMPARE(back.cues[0], cue);
        QCOMPARE(back.palettes[0].jingles[4].uid, door);

        // The button keeps its identity when it moves, so the cue still finds it.
        std::swap(back.palettes[0].jingles[4], back.palettes[0].jingles[9]);
        QCOMPARE(back.locate(door).slot, 9);
        QCOMPARE(back.locate(music).paletteId, QStringLiteral("hot"));
        QVERIFY(!back.locate(QStringLiteral("nope")).valid());

        // A copy is a new button; cues that point nowhere lose that step when loaded.
        Jingle copy = back.palettes[0].jingles[9];
        copy.forgetIdentity();
        QVERIFY(copy.uid.isEmpty());
        back.palettes[0].jingles[9] = Jingle();
        Library again;
        QVERIFY(again.fromJson(back.toJson()));
        QCOMPARE(again.cues[0].steps.size(), 1);
        QCOMPARE(again.cues[0].steps[0].uid, music);
    }

    void historyUndoesRedoesAndMergesBursts()
    {
        History history(3, 500);
        const QByteArray a("a"), b("b"), c("c"), d("d"), e("e");
        history.reset(a);
        QVERIFY(!history.canUndo() && !history.canRedo());
        QVERIFY(!history.record(a, 0)); // nothing changed

        QVERIFY(history.record(b, 1000));
        QVERIFY(history.record(c, 1100)); // a burst: replaces b
        QCOMPARE(history.size(), 2);
        QCOMPARE(history.undo(), a);
        QVERIFY(history.canRedo());
        QCOMPARE(history.redo(), c);

        // A change after an undo cancels the redo.
        QCOMPARE(history.undo(), a);
        QVERIFY(history.record(d, 5000));
        QVERIFY(!history.canRedo());
        QCOMPARE(history.undo(), a);
        QCOMPARE(history.redo(), d);

        // The history has a limit: the oldest states go.
        QVERIFY(history.record(b, 9000));
        QVERIFY(history.record(c, 12000));
        QVERIFY(history.record(e, 15000));
        QCOMPARE(history.size(), 4);
        QCOMPARE(history.undo(), c);
        QCOMPARE(history.undo(), b);
        QCOMPARE(history.undo(), d);
        QVERIFY(!history.canUndo());
        QVERIFY(history.undo().isEmpty());
    }

    void pasteSettingsOnly()
    {
        Jingle source = Jingle::fromPath(QStringLiteral("/source.wav"));
        source.gainDb = -4.5;
        source.effects.reverbMix = 25.0;
        source.effects.eq[2] = 3.0;
        source.color = QStringLiteral("#2e7d32");
        source.label = QStringLiteral("Source label");
        source.loop = true;
        Jingle target = Jingle::fromPath(QStringLiteral("/target.wav"));
        target.label = QStringLiteral("Mine");
        target.startSeconds = 2.0;
        target.copySettingsFrom(source);
        QCOMPARE(target.gainDb, -4.5);
        QCOMPARE(target.effects, source.effects);
        QCOMPARE(target.color, QStringLiteral("#2e7d32"));
        // The sound and the other settings stay.
        QCOMPARE(target.path, QStringLiteral("/target.wav"));
        QCOMPARE(target.label, QStringLiteral("Mine"));
        QCOMPARE(target.startSeconds, 2.0);
        QVERIFY(!target.loop);
    }

    void projectPaths()
    {
        const QString root = QDir::cleanPath(QStringLiteral("/shows/spring/Sounds"));
        QCOMPARE(Project::storedPath(QStringLiteral("/shows/spring/Sounds/a/b.wav"), root), QStringLiteral("a/b.wav"));
        // Outside the root, URLs and empty paths are left alone.
        QCOMPARE(Project::storedPath(QStringLiteral("/music/c.wav"), root), QStringLiteral("/music/c.wav"));
        QCOMPARE(Project::storedPath(QStringLiteral("/shows/spring/Other/d.wav"), root),
                 QStringLiteral("/shows/spring/Other/d.wav"));
        QCOMPARE(Project::storedPath(QStringLiteral("http://x.org/live"), root), QStringLiteral("http://x.org/live"));
        QCOMPARE(Project::storedPath(QString(), root), QString());
        // Without a root, everything stays absolute.
        QCOMPARE(Project::storedPath(QStringLiteral("/shows/spring/Sounds/a.wav"), QString()),
                 QStringLiteral("/shows/spring/Sounds/a.wav"));
        QCOMPARE(Project::resolvedPath(QStringLiteral("a/b.wav"), root), QStringLiteral("/shows/spring/Sounds/a/b.wav"));
        QCOMPARE(Project::resolvedPath(QStringLiteral("/music/c.wav"), root), QStringLiteral("/music/c.wav"));
        QCOMPARE(Project::resolvedPath(QStringLiteral("http://x.org/live"), root), QStringLiteral("http://x.org/live"));
    }

    void projectMovesWithItsFolder()
    {
        // Rooted at the drive root so the paths are absolute on Windows too.
        const QString root = QDir::rootPath();
        auto at = [&](const char *rest) { return root + QLatin1String(rest); };
        Project project;
        project.library.palettes.append(Palette::create(QStringLiteral("Act 1")));
        project.library.palettes[0].jingles[0].path = at("old/Show/Sounds/door.wav");
        project.library.palettes[0].jingles[1].path = at("elsewhere/other.wav");
        project.library.hot.jingles[0].path = at("old/Show/Sounds/id.wav");
        project.soundRoot = at("old/Show/Sounds");
        project.currentPalette = project.library.palettes[0].id;
        project.settings.insert(QStringLiteral("autoMix"), true);

        const QByteArray data = project.toJson(at("old/Show/spring.ojp"));
        QVERIFY(data.contains("\"soundRoot\": \"Sounds\""));
        QVERIFY(data.contains("\"path\": \"door.wav\""));
        QVERIFY(!data.contains("old/Show/Sounds"));

        // Opened from another place, the sounds follow the project folder.
        Project moved;
        QString error;
        QVERIFY2(moved.fromJson(data, at("usb/Show/spring.ojp"), &error), qPrintable(error));
        QCOMPARE(moved.soundRoot, at("usb/Show/Sounds"));
        QCOMPARE(moved.library.palettes[0].jingles[0].path, at("usb/Show/Sounds/door.wav"));
        QCOMPARE(moved.library.palettes[0].jingles[1].path, at("elsewhere/other.wav"));
        QCOMPARE(moved.library.hot.jingles[0].path, at("usb/Show/Sounds/id.wav"));
        QCOMPARE(moved.fileName, at("usb/Show/spring.ojp"));
        QCOMPARE(moved.currentPalette, project.currentPalette);
        QVERIFY(moved.settings.value(QStringLiteral("autoMix")).toBool());

        // A plain library file is not a project, and a newer project is refused.
        QVERIFY(!moved.fromJson(Library().toJson(), at("x/a.ojp")));
        QJsonObject newerRoot = QJsonDocument::fromJson(data).object();
        QJsonObject newerProject = newerRoot.value(QStringLiteral("project")).toObject();
        newerProject.insert(QStringLiteral("version"), 99);
        newerRoot.insert(QStringLiteral("project"), newerProject);
        QVERIFY(!moved.fromJson(QJsonDocument(newerRoot).toJson(), at("x/a.ojp"), &error));
        QVERIFY(error.contains(QLatin1String("newer")));
    }

    void projectSaveAndFingerprint()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto write = [&](const QString &name, const QByteArray &content) {
            QFile file(dir.filePath(name));
            const bool opened = file.open(QIODevice::WriteOnly);
            file.write(content);
            return opened ? file.fileName() : QString();
        };
        const QString a = write(QStringLiteral("a.wav"), QByteArray(200000, 'x'));
        const QString copy = write(QStringLiteral("copy.wav"), QByteArray(200000, 'x'));
        QByteArray changedEnd(200000, 'x');
        changedEnd[199999] = 'y';
        const QString b = write(QStringLiteral("b.wav"), changedEnd);
        QVERIFY(!Project::fingerprint(a).isEmpty());
        QCOMPARE(Project::fingerprint(a), Project::fingerprint(copy));
        QVERIFY(Project::fingerprint(a) != Project::fingerprint(b));
        QVERIFY(Project::fingerprint(a).startsWith(QStringLiteral("200000-")));
        QVERIFY(Project::fingerprint(dir.filePath(QStringLiteral("missing.wav"))).isEmpty());
        QVERIFY(Project::fingerprint(QStringLiteral("http://x.org/live")).isEmpty());

        // Saving computes the missing fingerprints and keeps the file name.
        Project project;
        project.library.palettes.append(Palette::create(QStringLiteral("P")));
        project.library.palettes[0].jingles[0].path = a;
        project.library.palettes[0].jingles[1].path = dir.filePath(QStringLiteral("missing.wav"));
        project.soundRoot = dir.path();
        const QString file = dir.filePath(QStringLiteral("show/test.ojp"));
        QString error;
        QVERIFY2(project.save(file, &error), qPrintable(error));
        QCOMPARE(project.fileName, file);
        QCOMPARE(project.library.palettes[0].jingles[0].fingerprint, Project::fingerprint(a));
        QVERIFY(project.library.palettes[0].jingles[1].fingerprint.isEmpty());

        Project reopened;
        QVERIFY2(reopened.load(file, &error), qPrintable(error));
        QCOMPARE(reopened.soundRoot, dir.path());
        QCOMPARE(reopened.library.palettes[0].jingles[0].path, a);
        QCOMPARE(reopened.library.palettes[0].jingles[0].fingerprint, Project::fingerprint(a));
        QVERIFY(!reopened.load(dir.filePath(QStringLiteral("none.ojp")), &error));
    }

    void relinkMissingSounds()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto write = [&](const QString &relative, const QByteArray &content) {
            const QString path = dir.filePath(relative);
            QDir().mkpath(QFileInfo(path).absolutePath());
            QFile file(path);
            const bool opened = file.open(QIODevice::WriteOnly);
            file.write(content);
            return opened ? path : QString();
        };
        const QByteArray one(5000, '1');
        const QByteArray two(7000, '2');
        const QString door1 = write(QStringLiteral("new/take1/door.wav"), one);
        const QString door2 = write(QStringLiteral("new/take2/door.wav"), two);
        const QString renamed = write(QStringLiteral("new/other/storm-final.wav"), QByteArray(3000, '3'));
        const QString unique = write(QStringLiteral("new/music/theme.mp3"), QByteArray(1000, '4'));
        QVERIFY(!door1.isEmpty() && !door2.isEmpty() && !renamed.isEmpty() && !unique.isEmpty());

        Project project;
        project.library.palettes.append(Palette::create(QStringLiteral("Act 1")));
        auto &jingles = project.library.palettes[0].jingles;
        // Written on another computer, one file per case.
        jingles[0].path = QStringLiteral("/old/door.wav"); // two files share the name
        jingles[0].fingerprint = Project::fingerprint(door2);
        jingles[1].path = QStringLiteral("C:\\Sounds\\storm.wav"); // renamed, Windows path
        jingles[1].fingerprint = Project::fingerprint(renamed);
        jingles[2].path = QStringLiteral("/old/THEME.mp3"); // unique name, other case
        jingles[3].path = QStringLiteral("/old/gone.wav");  // nowhere
        jingles[4].tracks.append({QStringLiteral("/old/THEME.mp3"), 0.0, QString(), QString()}); // in a list
        jingles[4].path = renamed;                          // present: not missing
        jingles[5].path = QStringLiteral("http://x.org/live"); // not a file
        project.library.hot.jingles[0].path = QStringLiteral("/old/door.wav"); // used twice

        const QVector<MissingSound> missing = findMissingSounds(project);
        QCOMPARE(missing.size(), 4);
        QCOMPARE(missing[0].path, QStringLiteral("/old/door.wav"));
        QCOMPARE(missing[0].usedBy, (QStringList{QStringLiteral("Act 1, 1"), QStringLiteral("H1")}));

        const auto found = searchFolder(missing, dir.filePath(QStringLiteral("new")));
        QCOMPARE(found[QStringLiteral("/old/door.wav")].found, door2); // told apart by content
        QCOMPARE(found[QStringLiteral("C:\\Sounds\\storm.wav")].found, renamed);
        QVERIFY(found[QStringLiteral("C:\\Sounds\\storm.wav")].byContent);
        QCOMPARE(found[QStringLiteral("/old/THEME.mp3")].found, unique);
        QVERIFY(found[QStringLiteral("/old/gone.wav")].found.isEmpty());

        // Without a fingerprint, two files with the same name are not guessed.
        MissingSound plain{QStringLiteral("/old/door.wav"), QString(), {}};
        const auto ambiguous = searchFolder({plain}, dir.filePath(QStringLiteral("new")));
        QVERIFY(ambiguous[plain.path].found.isEmpty());
        QCOMPARE(ambiguous[plain.path].alternatives.size(), 2);

        // The changes apply to every button that used the old path.
        QHash<QString, QString> changes;
        for (auto it = found.cbegin(); it != found.cend(); ++it)
            changes.insert(it.key(), it.value().found);
        QCOMPARE(applyRelinks(project, changes), 5); // 4 relinked buttons + the hot one
        QCOMPARE(jingles[4].tracks[0].path, unique);
        QCOMPARE(jingles[0].path, door2);
        QCOMPARE(project.library.hot.jingles[0].path, door2);
        QCOMPARE(jingles[3].path, QStringLiteral("/old/gone.wav"));
        QCOMPARE(findMissingSounds(project).size(), 1);
    }

    void collectProject()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto write = [&](const QString &relative, const QByteArray &content) {
            const QString path = dir.filePath(relative);
            QDir().mkpath(QFileInfo(path).absolutePath());
            QFile file(path);
            const bool opened = file.open(QIODevice::WriteOnly);
            file.write(content);
            return opened ? path : QString();
        };
        const QString a = write(QStringLiteral("disk1/door.wav"), QByteArray(1000, 'a'));
        const QString b = write(QStringLiteral("disk2/door.wav"), QByteArray(2000, 'b')); // same name, other sound
        const QString c = write(QStringLiteral("disk2/music.mp3"), QByteArray(3000, 'c'));
        const QString inside = write(QStringLiteral("show/Sounds/here.wav"), QByteArray(500, 'd'));
        const QString twin = write(QStringLiteral("show/Sounds/music.mp3"), QByteArray(3000, 'c')); // same content as c
        QVERIFY(!a.isEmpty() && !b.isEmpty() && !c.isEmpty() && !inside.isEmpty() && !twin.isEmpty());

        Project project;
        project.library.palettes.append(Palette::create(QStringLiteral("P")));
        auto &jingles = project.library.palettes[0].jingles;
        jingles[0].path = a;
        jingles[1].path = b;
        jingles[2].path = c;
        jingles[3].path = a; // used twice
        jingles[7].path = inside;
        jingles[7].tracks.append({b, 0.0, QString(), QString()}); // in a list
        jingles[4].path = inside;
        jingles[5].path = QStringLiteral("http://x.org/live");
        jingles[6].path = dir.filePath(QStringLiteral("gone.wav"));
        project.library.hot.jingles[0].path = b;

        const QString folder = dir.filePath(QStringLiteral("show/Sounds"));
        const CollectPlan plan = planCollect(project, folder);
        QCOMPARE(plan.items.size(), 4); // a, b, c, inside: each once
        QCOMPARE(plan.missing, QStringList{dir.filePath(QStringLiteral("gone.wav"))});
        QCOMPARE(plan.copyCount(), 2); // c is already there with the same content, inside stays
        QCOMPARE(plan.bytesToCopy, qint64(3000));
        QCOMPARE(plan.items[0].target, folder + QStringLiteral("/door.wav"));
        QCOMPARE(plan.items[1].target, folder + QStringLiteral("/door (2).wav")); // name clash
        QCOMPARE(plan.items[2].target, twin);
        QVERIFY(!plan.items[2].needsCopy);
        QCOMPARE(plan.items[3].target, inside);

        int calls = 0;
        const CollectResult result = runCollect(plan, [&](int, int) { ++calls; return true; });
        QCOMPARE(result.copied, 2);
        QVERIFY(result.errors.isEmpty());
        QVERIFY(!result.cancelled);
        QVERIFY(calls >= 2);
        QVERIFY(QFileInfo(folder + QStringLiteral("/door.wav")).size() == 1000);
        QVERIFY(QFileInfo(folder + QStringLiteral("/door (2).wav")).size() == 2000);

        // a (2 buttons), b (2 buttons and a hot jingle) and c (it uses the identical copy) change.
        QCOMPARE(applyCollect(project, plan), 6);
        QCOMPARE(jingles[7].tracks[0].path, folder + QStringLiteral("/door (2).wav"));
        QCOMPARE(jingles[0].path, folder + QStringLiteral("/door.wav"));
        QCOMPARE(jingles[3].path, folder + QStringLiteral("/door.wav"));
        QCOMPARE(jingles[1].path, folder + QStringLiteral("/door (2).wav"));
        QCOMPARE(project.library.hot.jingles[0].path, folder + QStringLiteral("/door (2).wav"));
        QCOMPARE(jingles[2].path, twin);
        QCOMPARE(jingles[4].path, inside);
        QCOMPARE(jingles[5].path, QStringLiteral("http://x.org/live"));
        QCOMPARE(project.soundRoot, folder);

        // Cancelling stops before the next copy and nothing is overwritten.
        QTemporaryDir other;
        const CollectPlan second = planCollect(project, other.filePath(QStringLiteral("Sounds")));
        QVERIFY(second.copyCount() > 0);
        const CollectResult cancelled = runCollect(second, [](int, int) { return false; });
        QVERIFY(cancelled.cancelled);
        QCOMPARE(cancelled.copied, 0);
    }

    void relinkMovedFolder()
    {
        QCOMPARE(remapPath(QStringLiteral("/old/Show/Sounds/a/b.wav"), QStringLiteral("/old/Show/Sounds"),
                           QStringLiteral("/usb/Sounds")),
                 QStringLiteral("/usb/Sounds/a/b.wav"));
        QCOMPARE(remapPath(QStringLiteral("D:\\Show\\a.wav"), QStringLiteral("D:\\Show"), QStringLiteral("/mnt/show")),
                 QStringLiteral("/mnt/show/a.wav"));
        QVERIFY(remapPath(QStringLiteral("/other/a.wav"), QStringLiteral("/old"), QStringLiteral("/new")).isEmpty());
        QVERIFY(remapPath(QStringLiteral("/older/a.wav"), QStringLiteral("/old"), QStringLiteral("/new")).isEmpty());
        QCOMPARE(folderOf(QStringLiteral("C:\\Sounds\\a.wav")), QStringLiteral("C:\\Sounds"));
        QCOMPARE(nameOf(QStringLiteral("/x/y/z.wav")), QStringLiteral("z.wav"));
        QCOMPARE(nameOf(QStringLiteral("z.wav")), QStringLiteral("z.wav"));
    }

    void gridRoundTripAndOldFiles()
    {
        Library library;
        Palette wide = Palette::create(QStringLiteral("Wide"));
        wide.setGrid(3, 10);
        wide.jingles[29].path = QStringLiteral("/end.wav");
        library.palettes.append(wide);
        Library copy;
        QVERIFY(copy.fromJson(library.toJson()));
        QCOMPARE(copy.palettes[0].rows, 3);
        QCOMPARE(copy.palettes[0].columns, 10);
        QCOMPARE(copy.palettes[0].jingles[29].path, QStringLiteral("/end.wav"));
        QCOMPARE(copy.hot.jingles.size(), 12);
        QCOMPARE(MidiMap::allActions(120).size(), 120 + 12 + 14);

        // A version 1 file has no grid: 5 rows of 6 buttons, hot jingles in the first slots.
        const QByteArray v1 = R"({"format":"open-jingle-palette","version":1,
            "hot":{"id":"hot","name":"Hot jingles","jingles":[{"slot":11,"path":"/h.wav"}]},
            "palettes":[{"id":"a","name":"Old","jingles":[{"slot":29,"path":"/old.wav"}]}]})";
        Library old;
        QVERIFY(old.fromJson(v1));
        QCOMPARE(old.palettes[0].rows, 5);
        QCOMPARE(old.palettes[0].columns, 6);
        QCOMPARE(old.palettes[0].jingles[29].path, QStringLiteral("/old.wav"));
        QCOMPARE(old.hot.jingles.size(), 12);
        QCOMPARE(old.hot.jingles[11].path, QStringLiteral("/h.wav"));

        // A grid outside the limits is brought back inside, buttons outside are ignored.
        const QByteArray odd = R"({"format":"open-jingle-palette","version":2,
            "palettes":[{"id":"b","name":"Odd","rows":99,"columns":1,
            "jingles":[{"slot":5000,"path":"/x.wav"}]}]})";
        Library clamped;
        QVERIFY(clamped.fromJson(odd));
        QCOMPARE(clamped.palettes[0].rows, Palette::kMaxRows);
        QCOMPARE(clamped.palettes[0].columns, Palette::kMinColumns);
    }

    void jsonRoundTrip()
    {
        Library library;
        Palette a = Palette::create(QStringLiteral("Morning"));
        a.jingles[0].path = QStringLiteral("/a.wav");
        a.jingles[0].gainDb = -3.5;
        a.jingles[29].path = QStringLiteral("/b.ogg");
        a.jingles[29].loop = true;
        a.jingles[29].mode = PlayMode::Touch;
        a.jingles[29].noStop = true;
        a.jingles[29].startSeconds = 1.25;
        a.jingles[29].endSeconds = 4.5;
        a.jingles[29].effects.eq[1] = -3.0;
        a.jingles[29].effects.reverbMix = 30.0;
        a.jingles[29].effects.reverbRoom = 70.0;
        a.jingles[29].effects.tempo = 10.0;
        a.jingles[29].effects.pitch = -2.5;
        a.jingles[29].label = QStringLiteral("Big intro");
        a.jingles[29].color = QStringLiteral("#1565c0");
        library.palettes.append(a);
        library.palettes.append(Palette::create(QStringLiteral("Evening")));
        library.hot.jingles[3].path = QStringLiteral("/hot.wav");

        Library copy;
        QString error;
        QVERIFY2(copy.fromJson(library.toJson(), &error), qPrintable(error));
        QCOMPARE(copy.palettes.size(), 2);
        QCOMPARE(copy.palettes[0].id, a.id);
        QCOMPARE(copy.palettes[0].name, QStringLiteral("Morning"));
        QCOMPARE(copy.palettes[0].jingles[0], a.jingles[0]);
        QCOMPARE(copy.palettes[0].jingles[29], a.jingles[29]);
        QCOMPARE(copy.palettes[0].jingles[29].caption(), QStringLiteral("Big intro"));
        QCOMPARE(copy.palettes[0].jingles[0].caption(), QStringLiteral("a"));
        QVERIFY(copy.palettes[0].jingles[1].isEmpty());
        QCOMPARE(copy.hot.jingles[3].path, QStringLiteral("/hot.wav"));
        QCOMPARE(copy.hot.id, QStringLiteral("hot"));
    }

    void uniqueNames()
    {
        Library library;
        library.palettes.append(Palette::create(QStringLiteral("Show")));
        QCOMPARE(library.uniqueName(QStringLiteral("show")), QStringLiteral("show (2)"));
        QCOMPARE(library.uniqueName(QStringLiteral("Other")), QStringLiteral("Other"));
    }

    void cueListRoundTripsThroughCsv()
    {
        Cue a;
        a.number = QStringLiteral("Q1");
        a.title = QStringLiteral("The \"postman\"; enters");
        a.script = QStringLiteral("p. 14");
        a.note = QStringLiteral("Wait\nfor the line, é à");
        a.line = QStringLiteral("“Who is it?”; he says");
        Cue b;
        b.number = QStringLiteral("3A");
        b.title = QStringLiteral("Follows");
        b.follow = CueFollow::AfterEnd;
        b.followDelay = 1.5;
        const QString csv = cuesToCsv({a, b});
        QVERIFY(csv.startsWith(QStringLiteral("Number;Title")));
        QVector<Cue> back;
        QVERIFY(cuesFromCsv(csv, back));
        QCOMPARE(back.size(), 2);
        QCOMPARE(back[0].title, a.title);
        QCOMPARE(back[0].note, a.note);
        QCOMPARE(back[0].script, a.script);
        QCOMPARE(back[0].line, a.line);
        QCOMPARE(back[1].number, QStringLiteral("3A"));
        QVERIFY(back[1].follow == CueFollow::AfterEnd);
        QCOMPARE(back[1].followDelay, 1.5);
        QVERIFY(back[0].follow == CueFollow::None);
    }

    void csvFromASpreadsheetIsUnderstood()
    {
        QVector<Cue> cues;
        // Excel: BOM, commas, CRLF, no header, a decimal comma in the wait column is not mixed up.
        QVERIFY(cuesFromCsv(QString::fromUtf8("\xEF\xBB\xBF" "Q1,Opening,p1,\"Dim, then go\"\r\nQ2,Rain,,\r\n\r\n"), cues));
        QCOMPARE(cues.size(), 2);
        QCOMPARE(cues[0].number, QStringLiteral("Q1"));
        QCOMPARE(cues[0].note, QStringLiteral("Dim, then go"));
        QCOMPARE(cues[1].title, QStringLiteral("Rain"));
        // Tabs, with a header in French-style capitalisation.
        QVERIFY(cuesFromCsv(QStringLiteral("Number\tTitle\tScript\tNote\tStarts\tWait\n5\tThunder\t\t\tstart\t2\n"), cues));
        QCOMPARE(cues.size(), 1);
        QVERIFY(cues[0].follow == CueFollow::AfterStart);
        QCOMPARE(cues[0].followDelay, 2.0);
        // Semicolons with a decimal comma.
        QVERIFY(cuesFromCsv(QStringLiteral("7;Bell;;;end;0,5\n"), cues));
        QCOMPARE(cues[0].followDelay, 0.5);
        QVERIFY(!cuesFromCsv(QStringLiteral("Number;Title\n\n"), cues));
        QVERIFY(!cuesFromCsv(QString(), cues));
    }

    void mergingCuesKeepsWhatTheyDo()
    {
        Cue existing;
        existing.number = QStringLiteral("Q2");
        existing.title = QStringLiteral("Old title");
        existing.steps = {CueStep{QStringLiteral("uid-1")}};
        QVector<Cue> list = {existing};
        Cue update;
        update.number = QStringLiteral("Q2");
        update.title = QStringLiteral("New title");
        update.note = QStringLiteral("Careful");
        Cue fresh;
        fresh.number = QStringLiteral("Q3");
        fresh.title = QStringLiteral("Added");
        Cue unnumbered;
        unnumbered.title = QStringLiteral("No number");
        const CueMergeResult result = mergeCues(list, {update, fresh, unnumbered, unnumbered});
        QCOMPARE(result.updated, 1);
        QCOMPARE(result.added, 3);
        QCOMPARE(list.size(), 4);
        QCOMPARE(list[0].title, QStringLiteral("New title"));
        QCOMPARE(list[0].note, QStringLiteral("Careful"));
        QCOMPARE(list[0].steps.size(), 1); // still starts its sound
    }

    void midiMessages()
    {
        auto on = MidiMessage::parse({0x92, 60, 100});
        QVERIFY(on);
        QCOMPARE(on->kind, MidiMessage::Kind::Note);
        QCOMPARE(on->channel, 2);
        QCOMPARE(on->number, 60);
        QVERIFY(on->pressed);
        QVERIFY(!MidiMessage::parse({0x92, 60, 0})->pressed); // note on with velocity 0
        QVERIFY(!MidiMessage::parse({0x82, 60, 64})->pressed);
        QVERIFY(MidiMessage::parse({0xB0, 7, 127})->pressed);
        QVERIFY(!MidiMessage::parse({0xB0, 7, 10})->pressed);
        QCOMPARE(MidiMessage::parse({0xC0, 4})->kind, MidiMessage::Kind::Program);
        QVERIFY(!MidiMessage::parse({0xF8}));
        QVERIFY(!MidiMessage::parse({}));

        MidiMap map;
        map.bind(*on, QStringLiteral("button:1"));
        QCOMPARE(map.actionFor(*on), QStringLiteral("button:1"));
        QCOMPARE(map.actionFor(*MidiMessage::parse({0x92, 60, 0})), QStringLiteral("button:1")); // release too
        QVERIFY(map.actionFor(*MidiMessage::parse({0x91, 60, 100})).isEmpty()); // other channel
        // Binding the same note elsewhere moves it.
        map.bind(*on, QStringLiteral("stop-all"));
        QVERIFY(!map.bindingFor(QStringLiteral("button:1")));
        map.bind(*MidiMessage::parse({0xB0, 20, 127}), QStringLiteral("hot:3"));
        MidiMap copy;
        copy.fromJson(map.toJson());
        QCOMPARE(copy.bindings().size(), 2);
        QCOMPARE(copy.actionFor(*MidiMessage::parse({0xB0, 20, 0})), QStringLiteral("hot:3"));
        QCOMPARE(MidiMap::allActions().size(), 56);
    }

    void logFileKeepsTheRunsAndHidesTheHomeFolder()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto read = [&](const QString &name) {
            QFile file(QDir(dir.path()).filePath(name));
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };

        // Six runs: only the last four are kept.
        for (int run = 1; run <= 6; ++run) {
            log::setDetailed(false);
            log::start(dir.path());
            log::info(QStringLiteral("run %1").arg(run));
            log::stop();
        }
        QVERIFY(read(QStringLiteral("openjp.log")).contains(QLatin1String("run 6")));
        QVERIFY(read(QStringLiteral("openjp.1.log")).contains(QLatin1String("run 5")));
        QVERIFY(read(QStringLiteral("openjp.3.log")).contains(QLatin1String("run 3")));
        QVERIFY(!QFile::exists(QDir(dir.path()).filePath(QStringLiteral("openjp.4.log"))));

        // The header describes the program and the system, and the end says it closed normally.
        const QString last = read(QStringLiteral("openjp.log"));
        QVERIFY(last.contains(QStringLiteral("Open Jingle Palette %1").arg(QStringLiteral(OJP_VERSION))));
        QVERIFY(last.contains(QLatin1String("FFmpeg")));
        QVERIFY(last.trimmed().endsWith(QLatin1String("Closed normally")));

        // The home folder is hidden, and details only appear when asked for.
        log::start(dir.path());
        log::warning(QStringLiteral("File %1/sounds/a.wav is missing").arg(QDir::homePath()));
        log::detail(QStringLiteral("a button was pressed"));
        QVERIFY(!read(QStringLiteral("openjp.log")).contains(QLatin1String("a button was pressed")));
        log::setDetailed(true);
        log::detail(QStringLiteral("a button was pressed"));
        for (int i = 0; i < 5; ++i)
            log::warning(QStringLiteral("same message"));
        log::setDetailed(false);
        const QString text = read(QStringLiteral("openjp.log"));
        QVERIFY(text.contains(QLatin1String("File ~/sounds/a.wav is missing")));
        QVERIFY(!text.contains(QDir::homePath() + QLatin1String("/sounds")));
        QVERIFY(text.contains(QLatin1String("a button was pressed")));
        QCOMPARE(text.count(QLatin1String("same message")), 1); // repeats are collapsed
        QVERIFY(log::diagnostic().contains(QLatin1String("same message")));
        log::stop();
        QVERIFY(log::anonymised(QDir::homePath() + QLatin1String("/x")).startsWith(QLatin1String("~/")));
    }

    void versionComparison()
    {
        QCOMPARE(UpdateChecker::compareVersions(QStringLiteral("v0.2.0"), QStringLiteral("0.1.0")), 1);
        QCOMPARE(UpdateChecker::compareVersions(QStringLiteral("0.1.0"), QStringLiteral("0.1")), 0);
        QCOMPARE(UpdateChecker::compareVersions(QStringLiteral("1.2.9"), QStringLiteral("1.2.10")), -1);
        QCOMPARE(UpdateChecker::compareVersions(QStringLiteral("v1.0.0-beta"), QStringLiteral("1.0.0")), 0);
    }

    void legacyImport()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QDir(dir.path()).mkpath(QStringLiteral("Audio_Sample"));
        QVERIFY(test::writeSineWav(dir.filePath(QStringLiteral("Audio_Sample/Country Club.wav")), 0.1));
        QVERIFY(test::writeSineWav(dir.filePath(QStringLiteral("moved.wav")), 0.1));

        QFile ini(dir.filePath(QStringLiteral("palette.ini")));
        QVERIFY(ini.open(QIODevice::WriteOnly));
        ini.write("[Demo]\r\n"
                  "Path_0=audio_sample\\country club.wav\r\n"
                  "Volm_0=50\r\n"
                  "Loop_0=0\r\n"
                  "Path_2=D:\\Old\\Folder\\Moved.wav\r\n"
                  "Volm_2=100\r\n"
                  "Loop_2=255\r\n"
                  "Path_5=Z:\\nowhere\\gone.mp3\r\n"
                  "[Second show]\r\n"
                  "Path_29=http://example.org/stream\r\n");
        ini.close();

        const LegacyImportResult result = importLegacyPalettes(ini.fileName());
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        QCOMPARE(result.palettes.size(), 2);
        const Palette &demo = result.palettes[0];
        QCOMPARE(demo.name, QStringLiteral("Demo"));
        QCOMPARE(demo.jingles[0].path, dir.filePath(QStringLiteral("Audio_Sample/Country Club.wav")));
        QVERIFY(qAbs(demo.jingles[0].gainDb - -6.0) < 0.1);
        QVERIFY(!demo.jingles[0].loop);
        QCOMPARE(demo.jingles[2].path, dir.filePath(QStringLiteral("moved.wav")));
        QVERIFY(demo.jingles[2].loop);
        QCOMPARE(demo.jingles[2].gainDb, 0.0);
        QVERIFY(!demo.jingles[5].isEmpty());
        QCOMPARE(result.jingleCount, 4);
        QCOMPARE(result.missingCount, 1);
        QCOMPARE(result.palettes[1].jingles[29].path, QStringLiteral("http://example.org/stream"));
    }

    void backupsAreThrottledAndOnlyTheNewestAreKept()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Backups backups(dir.filePath(QStringLiteral("backups")));
        const QDateTime start(QDate(2026, 1, 1), QTime(10, 0, 0));
        QVERIFY(backups.saveIfDue("first", start));
        QVERIFY(!backups.saveIfDue("too soon", start.addSecs(Backups::kIntervalSeconds - 1)));
        QDir folder(backups.folder());
        QCOMPARE(folder.entryList({QStringLiteral("autosave-*.json")}, QDir::Files).size(), 1);
        for (int i = 1; i <= Backups::kKeep + 5; ++i)
            QVERIFY(backups.saveIfDue("copy", start.addSecs(i * Backups::kIntervalSeconds)));
        const QStringList kept = folder.entryList({QStringLiteral("autosave-*.json")}, QDir::Files, QDir::Name);
        QCOMPARE(kept.size(), Backups::kKeep);
        // The oldest copies went first.
        QVERIFY(!kept.contains(QStringLiteral("autosave-20260101-100000.json")));
    }

    void crashCopiesKeepTheFilesAsTheyWere()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString source = dir.filePath(QStringLiteral("show.ojp"));
        QFile file(source);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("content");
        file.close();
        const QString target = dir.filePath(QStringLiteral("kept"));
        const QStringList copies = Session::keepCopies({source, QString(), dir.filePath(QStringLiteral("missing"))}, target);
        QCOMPARE(copies.size(), 1);
        QVERIFY(QFileInfo(copies.first()).fileName().startsWith(QStringLiteral("after-crash-")));
        QVERIFY(copies.first().endsWith(QStringLiteral("show.ojp")));
        QFile copy(copies.first());
        QVERIFY(copy.open(QIODevice::ReadOnly));
        QCOMPARE(copy.readAll(), QByteArray("content"));
    }

    void preloadListsLocalSoundsOnceAndTheShownPaletteFirst()
    {
        Library library;
        Palette first = Palette::create(QStringLiteral("A"));
        Palette second = Palette::create(QStringLiteral("B"));
        first.jingles[0].path = QStringLiteral("/s/a.wav");
        first.jingles[1].path = QStringLiteral("http://radio.example.org/live");
        second.jingles[0].path = QStringLiteral("/s/b.wav");
        second.jingles[1].path = QStringLiteral("/s/a.wav"); // twice in the project
        library.palettes = {first, second};
        library.hot.jingles[0].path = QStringLiteral("/s/hot.wav");
        const QStringList paths = preloadPaths(library);
        QCOMPARE(paths, (QStringList{QStringLiteral("/s/a.wav"), QStringLiteral("/s/b.wav"), QStringLiteral("/s/hot.wav")}));
        // The palette being played goes first, the rest keeps its order.
        QCOMPARE(preloadOrder(paths, second),
                 (QStringList{QStringLiteral("/s/b.wav"), QStringLiteral("/s/a.wav"), QStringLiteral("/s/hot.wav")}));
    }
};

QTEST_GUILESS_MAIN(TestModel)
#include "tst_model.moc"
