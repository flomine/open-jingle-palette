// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "AboutDialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QVBoxLayout>

extern "C" {
#include <libavformat/avformat.h>
}
#include <miniaudio.h>

namespace ojp {

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("About Open Jingle Palette"));
    auto *layout = new QVBoxLayout(this);
    auto *top = new QHBoxLayout;
    auto *icon = new QLabel(this);
    icon->setPixmap(QIcon(QStringLiteral(":/resources/openjp.svg")).pixmap(96, 96));
    top->addWidget(icon, 0, Qt::AlignTop);

    auto *text = new QLabel(this);
    text->setTextFormat(Qt::RichText);
    text->setOpenExternalLinks(true);
    text->setWordWrap(true);
    text->setText(
        tr("<h2>Open Jingle Palette %1</h2>"
           "<p>An instant jingle player for radio studios, for Linux and Windows.</p>"
           "<p>A free rewrite of <a href=\"https://github.com/nagyrobi/Jingle_Palette\">Jingle Palette</a> "
           "4.4.5, whose source code was published under the GNU General Public License.</p>"
           "<p>This program is free software: you can redistribute it and/or modify it under the terms of the "
           "GNU General Public License as published by the Free Software Foundation, either version 2 of the "
           "License, or (at your option) any later version. It comes with ABSOLUTELY NO WARRANTY.</p>"
           "<p>Built with Qt %2, FFmpeg (%3), SoundTouch and miniaudio %4.</p>"
           "<p><a href=\"https://github.com/flomine/open-jingle-palette\">"
           "github.com/flomine/open-jingle-palette</a></p>")
            .arg(QStringLiteral(OJP_VERSION), QString::fromLatin1(qVersion()),
                 QString::fromLatin1(LIBAVFORMAT_IDENT), QString::fromLatin1(MA_VERSION_STRING)));
    top->addWidget(text, 1);
    layout->addLayout(top);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    resize(520, 340);
}

} // namespace ojp
