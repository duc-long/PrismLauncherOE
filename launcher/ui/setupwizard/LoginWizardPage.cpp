#include "LoginWizardPage.h"
#include "minecraft/auth/AccountList.h"
#include "ui/dialogs/ChooseOfflineNameDialog.h"
#include "ui_LoginWizardPage.h"

#include "Application.h"

LoginWizardPage::LoginWizardPage(QWidget* parent) : BaseWizardPage(parent), ui(new Ui::LoginWizardPage)
{
    ui->setupUi(this);
}

LoginWizardPage::~LoginWizardPage()
{
    delete ui;
}

void LoginWizardPage::initializePage() {}

bool LoginWizardPage::validatePage()
{
    return true;
}

void LoginWizardPage::retranslate()
{
    ui->retranslateUi(this);
}

void LoginWizardPage::on_pushButton_clicked()
{
    wizard()->hide();
    ChooseOfflineNameDialog dialog(tr("Please enter your desired username to add your account."), this);
    if (dialog.exec() == QDialog::Accepted && !dialog.getUsername().isEmpty()) {
        if (const MinecraftAccountPtr account = MinecraftAccount::createOffline(dialog.getUsername())) {
            account->login()->start();
            APPLICATION->accounts()->addAccount(account);
            APPLICATION->accounts()->setDefaultAccount(account);
            wizard()->show();
            if (wizard()->currentId() == wizard()->pageIds().last()) {
                wizard()->accept();
            } else {
                wizard()->next();
            }
            return;
        }
    }
    wizard()->show();
}
