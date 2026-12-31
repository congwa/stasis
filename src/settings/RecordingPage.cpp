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
    Card *card = addCard(content->contentLayout());
    content->contentLayout()->addStretch();

    addDirectory(card, tr("settings.recordings.directory"), output::recordingDirectory, output::setRecordingDirectory)
        ->setObjectName("recordingDirectory");
    QCheckBox *opensFolder = addOption(card, tr("settings.recordings.showInFolder"));
    opensFolder->setChecked(output::opensRecordingFolder());
    connect(opensFolder, &QCheckBox::toggled, this, output::setOpensRecordingFolder);
}

} // namespace stasis::settings
