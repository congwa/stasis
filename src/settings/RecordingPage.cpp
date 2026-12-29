#include "settings/RecordingPage.h"

#include "output/RecordingOutput.h"
#include "settings/PageLayout.h"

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
}

} // namespace stasis::settings
