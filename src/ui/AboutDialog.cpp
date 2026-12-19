// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "AboutDialog.h"

#include "app/UpdateChecker.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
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
           "<p>Website and manual: <a href=\"https://flomine.github.io/open-jingle-palette/\">"
           "flomine.github.io/open-jingle-palette</a><br>"
           "Source code: <a href=\"https://github.com/flomine/open-jingle-palette\">"
           "github.com/flomine/open-jingle-palette</a></p>")
            .arg(QStringLiteral(OJP_VERSION), QString::fromLatin1(qVersion()),
                 QString::fromLatin1(LIBAVFORMAT_IDENT), QString::fromLatin1(MA_VERSION_STRING)));
    top->addWidget(text, 1);
    layout->addLayout(top);

    auto *updateStatus = new QLabel(this);
    updateStatus->setOpenExternalLinks(true);
    updateStatus->setWordWrap(true);
    layout->addWidget(updateStatus);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto *check = buttons->addButton(tr("Check for updates"), QDialogButtonBox::ActionRole);
    auto *checker = new UpdateChecker(this);
    connect(check, &QPushButton::clicked, this, [check, checker, updateStatus] {
        check->setEnabled(false);
        updateStatus->setText(tr("Checking…"));
        checker->check(QStringLiteral(OJP_VERSION));
    });
    connect(checker, &UpdateChecker::finished, this,
            [check, updateStatus](UpdateChecker::Result result, const QString &latest, const QUrl &page,
                                  const QString &error) {
                check->setEnabled(true);
                switch (result) {
                case UpdateChecker::Result::UpToDate:
                    updateStatus->setText(tr("You have the latest version."));
                    break;
                case UpdateChecker::Result::NewVersion:
                    updateStatus->setText(tr("Version %1 is available: <a href=\"%2\">download it</a>.")
                                              .arg(latest.toHtmlEscaped(), page.toString(QUrl::FullyEncoded)));
                    break;
                case UpdateChecker::Result::NoRelease:
                    updateStatus->setText(tr("No version has been published yet. <a href=\"%1\">Releases</a>")
                                              .arg(page.toString(QUrl::FullyEncoded)));
                    break;
                case UpdateChecker::Result::Error:
                    updateStatus->setText(tr("The check failed: %1").arg(error.toHtmlEscaped()));
                    break;
                }
            });
    layout->addWidget(buttons);
    resize(520, 340);
}

} // namespace ojp
