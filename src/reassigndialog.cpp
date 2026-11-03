#include "reassigndialog.h"
#include "ui_reassigndialog.h"
#include <QMessageBox>

ReassignDialog::ReassignDialog(DatabaseManager* dbManager, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ReassignDialog)
    , m_dbManager(dbManager)
    , m_scheduler(dbManager)
{
    ui->setupUi(this);

    // Populate employees
    QList<Employee> employees = m_dbManager->getAllEmployees();
    for (const Employee& emp : employees) {
        QString games = emp.getGameKnowledge().isEmpty() ? "Standard" : emp.getGameKnowledge();
        ui->employeeCombo->addItem(
            QString("[%1] %2 (Role: %3 | Team: %4 | Games: %5)")
                .arg(emp.getId())
                .arg(emp.getName(), emp.getRoleType(), emp.getDepartment(), games),
            emp.getId()
        );
    }

    // Populate teams
    QList<Team> teams = m_dbManager->getAllTeams();
    for (const Team& team : teams) {
        ui->targetTeamCombo->addItem(
            QString("%1 [%2 | Games: %3]")
                .arg(team.getName(), team.getTeamType(), team.getUniqueGames().join(", ")),
            team.getName()
        );
    }

    ui->sizePoolCombo->setCurrentText("M");

    connect(ui->employeeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ReassignDialog::onEmployeeChanged);
    connect(ui->targetTeamCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ReassignDialog::onTargetTeamChanged);
    connect(ui->sizePoolCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ReassignDialog::onTargetTeamChanged);

    if (!employees.isEmpty()) {
        onEmployeeChanged(0);
    }
}

ReassignDialog::~ReassignDialog()
{
    delete ui;
}

ReassignmentResult ReassignDialog::getResult() const
{
    return m_result;
}

void ReassignDialog::onEmployeeChanged(int index)
{
    Q_UNUSED(index);
    int empId = ui->employeeCombo->currentData().toInt();
    if (empId <= 0) return;

    Employee emp = m_dbManager->getEmployee(empId);
    QString games = emp.getGameKnowledge().isEmpty() ? "N/A" : emp.getGameKnowledge();
    ui->currentDetailsLabel->setText(
        QString("<b>#%1 - %2</b> | Role: <b>%3</b> | Team: <b>%4</b><br>Game Knowledge: <b>%5</b>")
        .arg(emp.getId())
        .arg(emp.getName(), emp.getRoleType(), emp.getDepartment(), games)
    );

    updateStockStatus();
}

void ReassignDialog::onTargetTeamChanged(int index)
{
    Q_UNUSED(index);
    updateStockStatus();
}

void ReassignDialog::updateStockStatus()
{
    int empId = ui->employeeCombo->currentData().toInt();
    QString targetTeamName = ui->targetTeamCombo->currentData().toString();
    if (empId <= 0 || targetTeamName.isEmpty()) return;

    Employee emp = m_dbManager->getEmployee(empId);
    Team targetTeam = m_dbManager->getTeamByName(targetTeamName);

    // 1. Role compatibility check
    if (!targetTeam.hasCompatibleRole(emp)) {
        QString note = targetTeam.isGameShowTeam()
            ? "Game Show Host teams require role 'Game Show Host' or 'Both'."
            : "Standard Dealer teams require role 'Dealer' or 'Both'.";
        ui->stockStatusLabel->setText(
            QString("<font color='red'><b>Incompatible Role:</b> %1 (%2) cannot join %3 (%4).<br><i>%5</i></font>")
            .arg(emp.getName(), emp.getRoleType(), targetTeam.getName(), targetTeam.getTeamType(), note)
        );
        ui->reassignBtn->setEnabled(false);
        return;
    }

    // 2. Game Knowledge compatibility check
    if (!targetTeam.hasRequiredGameKnowledge(emp)) {
        QStringList missing = targetTeam.getMissingGames(emp);
        ui->stockStatusLabel->setText(
            QString("<font color='red'><b>Missing Game Knowledge:</b> %1 knows [%2], but %3 requires [%4].<br>"
                    "<i>Missing games: %5</i></font>")
            .arg(emp.getName(), emp.getGameKnowledge(), targetTeam.getName(),
                 targetTeam.getUniqueGames().join(", "), missing.join(", "))
        );
        ui->reassignBtn->setEnabled(false);
        return;
    }

    ui->reassignBtn->setEnabled(true);

    // 3. GDPR-compliant Uniform Size Pool stock check
    QString selectedSize = ui->sizePoolCombo->currentText().trimmed();
    int count = m_dbManager->getAvailableUniformCountForTeam(targetTeamName, targetTeam.getUniformType(), selectedSize);
    if (count > 0) {
        ui->stockStatusLabel->setText(
            QString("<font color='green'><b>Compatible Role &amp; Game Knowledge | Size %1 Pool Available (%2 left -> %3 after issue)</b></font>")
            .arg(selectedSize).arg(count).arg(count - 1)
        );
    } else {
        ui->stockStatusLabel->setText(
            QString("<font color='red'><b>Size %1 Pool Out of Stock for %2!</b></font><br>"
                    "<i>System will automatically search and redirect to a compatible alternative team with Size %1 available.</i>")
            .arg(selectedSize, targetTeam.getUniformType())
        );
    }
}

void ReassignDialog::on_reassignBtn_clicked()
{
    int empId = ui->employeeCombo->currentData().toInt();
    QString targetTeam = ui->targetTeamCombo->currentData().toString();
    QString reason = ui->reasonEdit->text().trimmed();
    QString selectedSizePool = ui->sizePoolCombo->currentText().trimmed();

    if (empId <= 0) {
        m_result.success = false;
        m_result.message = "Please select an employee to reassign.";
        accept();
        return;
    }

    if (targetTeam.isEmpty()) {
        m_result.success = false;
        m_result.message = "Please select a target team.";
        accept();
        return;
    }

    m_result = m_scheduler.reassignEmployee(empId, targetTeam, reason, selectedSizePool);
    accept();
}

void ReassignDialog::on_cancelBtn_clicked()
{
    reject();
}
