// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

// Small helpers shared by the files that implement MainWindow.

#pragma once

#include "model/Palette.h"

#include <QCoreApplication>
#include <QLocale>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QVector>

namespace ojp::window_support {

constexpr int kHotColumns = Library::kHotColumns;

// "19, 22 and 25" for buttons given by slot (numbers shown start at 1).
inline QString buttonNumbers(const QVector<int> &buttons)
{
    QStringList numbers;
    for (int slot : buttons)
        numbers << QString::number(slot + 1);
    return QLocale().createSeparatedList(numbers);
}

inline QString audioFileFilter()
{
    return QCoreApplication::translate("ojp::MainWindow", "Audio files")
           + QStringLiteral(" (*.wav *.mp3 *.mp2 *.mp1 *.mpa *.ogg *.oga *.opus *.flac *.m4a *.aac *.wma "
                            "*.aif *.aiff *.mod *.xm *.s3m *.it);;")
           + QCoreApplication::translate("ojp::MainWindow", "All files") + QStringLiteral(" (*)");
}

inline QPushButton *makeToggle(const QString &text, const QString &objectName, const QString &toolTip, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    button->setCheckable(true);
    button->setObjectName(objectName);
    button->setToolTip(toolTip);
    button->setFocusPolicy(Qt::NoFocus);
    button->setMinimumHeight(38);
    return button;
}

} // namespace ojp::window_support
