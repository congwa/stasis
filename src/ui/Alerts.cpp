#include "ui/Alerts.h"

#include <QCoreApplication>
#include <QMessageBox>
#include <QPushButton>

namespace stasis::ui {

void showWarning(const QString &title, const QString &detail)
{
    QMessageBox box(QMessageBox::Warning, title, title);
    box.setInformativeText(detail);
    box.addButton(QCoreApplication::translate("stasis::ui", "alert.ok"), QMessageBox::AcceptRole);
    box.exec();
}

bool confirm(const QString &title, const QString &detail, const QString &action)
{
    QMessageBox box(QMessageBox::Information, title, title);
    box.setInformativeText(detail);
    QPushButton *actionButton = box.addButton(action, QMessageBox::AcceptRole);
    box.addButton(QCoreApplication::translate("stasis::ui", "alert.cancel"), QMessageBox::RejectRole);
    box.setDefaultButton(actionButton);
    box.exec();
    return box.clickedButton() == actionButton;
}

SaveChoice askToSave(const QString &title, const QString &detail, const QString &save)
{
    QMessageBox box(QMessageBox::Warning, title, title);
    box.setInformativeText(detail);
    QPushButton *saveButton = box.addButton(save, QMessageBox::AcceptRole);
    const QPushButton *discardButton =
        box.addButton(QCoreApplication::translate("stasis::ui", "alert.dontSave"), QMessageBox::DestructiveRole);
    box.addButton(QCoreApplication::translate("stasis::ui", "alert.cancel"), QMessageBox::RejectRole);
    box.setDefaultButton(saveButton);
    box.exec();
    if (box.clickedButton() == saveButton)
        return SaveChoice::Save;
    return box.clickedButton() == discardButton ? SaveChoice::Discard : SaveChoice::Cancel;
}

} // namespace stasis::ui
