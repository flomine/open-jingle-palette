// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "AboutDialog.h"

#include "app/Log.h"
#include "app/UpdateChecker.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>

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
           "<p>An instant jingle player for radio studios, for Linux, Windows and macOS (beta).</p>"
           "<p>Website and manual: <a href=\"https://flomine.github.io/open-jingle-palette/\">"
           "flomine.github.io/open-jingle-palette</a></p>"
           "<p>This program is free software: you can redistribute it and/or modify it under the terms of the "
           "GNU General Public License as published by the Free Software Foundation, either version 3 of the "
           "License, or (at your option) any later version. It comes with ABSOLUTELY NO WARRANTY.</p>"
           "<p>Built with Qt %2, FFmpeg (%3), SoundTouch and miniaudio %4.</p>"
           "<p>Source code: <a href=\"https://github.com/flomine/open-jingle-palette\">"
           "github.com/flomine/open-jingle-palette</a></p>")
            .arg(QStringLiteral(OJP_VERSION), QString::fromLatin1(qVersion()),
                 QString::fromLatin1(LIBAVFORMAT_IDENT), QString::fromLatin1(MA_VERSION_STRING)));
    top->addWidget(text, 1);
    layout->addLayout(top);

    auto *updateStatus = new QLabel(this);
    updateStatus->setOpenExternalLinks(true);
    updateStatus->setWordWrap(true);
    layout->addWidget(updateStatus);
    // A message below the text must not squeeze it.
    const auto grow = [this, layout] { resize(width(), std::max(height(), layout->totalHeightForWidth(width()))); };

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto *check = buttons->addButton(tr("Check for updates"), QDialogButtonBox::ActionRole);
    auto *checker = new UpdateChecker(this);
    connect(check, &QPushButton::clicked, this, [check, checker, updateStatus, grow] {
        check->setEnabled(false);
        updateStatus->setText(tr("Checking…"));
        grow();
        checker->check(QStringLiteral(OJP_VERSION));
    });
    connect(checker, &UpdateChecker::finished, this,
            [check, updateStatus, grow](UpdateChecker::Result result, const QString &latest, const QUrl &page,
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
                grow();
            });
    // For a bug report: where the log file is, and the information to paste in the report.
    auto *tools = new QHBoxLayout;
    auto *openLog = new QPushButton(tr("Open the log folder"), this);
    openLog->setToolTip(tr("The log file records problems and useful events, to help find the cause of a "
                           "bug. Nothing is sent anywhere."));
    connect(openLog, &QPushButton::clicked, this, [] {
        const QString folder = log::folder();
        if (!folder.isEmpty())
            QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
    });
    auto *copyInfo = new QPushButton(tr("Copy the diagnostic information"), this);
    copyInfo->setToolTip(tr("Copies the version, the system and the last lines of the log, to paste in a bug "
                            "report. The folder of the user is replaced by ~."));
    connect(copyInfo, &QPushButton::clicked, this, [updateStatus, grow] {
        QGuiApplication::clipboard()->setText(log::diagnostic());
        updateStatus->setText(tr("The diagnostic information was copied."));
        grow();
    });
    tools->addWidget(openLog);
    tools->addWidget(copyInfo);
    tools->addStretch(1);
    layout->addLayout(tools);
    layout->addWidget(buttons);
    // The text wraps, more or less by language: the window is as tall as it needs.
    resize(520, std::max(360, layout->totalHeightForWidth(520)));
}

} // namespace ojp
