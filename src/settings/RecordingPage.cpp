#include "settings/RecordingPage.h"

#include "output/RecordingOutput.h"
#include "settings/PageLayout.h"

#include <QCheckBox>
#include <QLabel>
#include <QVBoxLayout>

namespace stasis::settings {

RecordingPage::RecordingPage()
{
    createHeader(this, tr("settings.recordings.title"), nullptr, tr("settings.recordings.hint"));
    auto *content = new ScrollingContent;
    layout()->addWidget(content);
    auto *card = new Card(content->widget());
    content->contentLayout()->addWidget(card);
    content->contentLayout()->addStretch();

    addDirectory(card, tr("settings.recordings.directory"), output::recordingDirectory, output::setRecordingDirectory)
        ->setObjectName("recordingDirectory");
    auto *opensFolder = new QCheckBox(tr("settings.recordings.showInFolder"));
    opensFolder->setChecked(output::opensRecordingFolder());
    connect(opensFolder, &QCheckBox::toggled, this, output::setOpensRecordingFolder);
    addOption(card, opensFolder);
}

} // namespace stasis::settings
