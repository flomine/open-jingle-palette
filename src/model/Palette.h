// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QJsonObject>
#include <QString>
#include <QVector>

#include <array>

namespace ojp {

// One button of a palette.
struct Jingle {
    QString path;        // local file path or URL; empty means an unassigned button
    double gainDb = 0.0; // individual volume, in decibels
    bool loop = false;

    bool isEmpty() const { return path.isEmpty(); }
    // Button caption derived from the file name, like the original program did.
    QString displayName() const;

    QJsonObject toJson() const;
    static Jingle fromJson(const QJsonObject &object);
    bool operator==(const Jingle &other) const;
    bool operator!=(const Jingle &other) const { return !(*this == other); }
};

// A named page of jingles.
struct Palette {
    static constexpr int kSize = 30;

    QString id;   // stable identifier, survives renaming
    QString name;
    std::array<Jingle, kSize> jingles;

    static Palette create(const QString &name);
    QJsonObject toJson() const;
    static Palette fromJson(const QJsonObject &object);
};

// All palettes of the user, stored as a single JSON file.
class Library {
public:
    QVector<Palette> palettes;

    int indexOfId(const QString &id) const;
    int indexOfName(const QString &name) const;
    // Returns `base`, or `base (2)`, `base (3)`... so that names stay unique.
    QString uniqueName(const QString &base) const;

    QByteArray toJson() const;
    bool fromJson(const QByteArray &data, QString *error = nullptr);
    bool load(const QString &fileName, QString *error = nullptr);
    bool save(const QString &fileName, QString *error = nullptr) const;
};

double gainFromDb(double db);
double dbFromGain(double gain);

} // namespace ojp
