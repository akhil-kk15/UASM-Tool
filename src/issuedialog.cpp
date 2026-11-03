#include "issuedialog.h"
#include "ui_issuedialog.h"
#include "databasemanager.h"
#include <QDate>

IssueDialog::IssueDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::IssueDialog)
{
    ui->setupUi(this);
    this->setWindowTitle("Issue Uniform from Size Pool (GDPR Compliant)");
    ui->issueDateEdit->setDate(QDate::currentDate());

    connect(ui->employeeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &IssueDialog::onEmployeeChanged);
}

IssueDialog::~IssueDialog()
{
    delete ui;
}

UniformIssue IssueDialog::getIssueData() const
{
    return m_issue;
}

void IssueDialog::setEmployeeList(const QList<Employee>& employees)
{
    m_employees = employees;
    ui->employeeCombo->clear();
    for (const Employee& emp : employees) {
        ui->employeeCombo->addItem(
            QString("[#%1] %2 (%3)").arg(emp.getId()).arg(emp.getName(), emp.getDepartment()),
            emp.getId()
        );
    }
}

void IssueDialog::setUniformList(const QList<Uniform>& uniforms, DatabaseManager* dbManager)
{
    m_uniforms = uniforms;
    m_dbManager = dbManager;
    ui->uniformCombo->clear();
    for (const Uniform& uni : uniforms) {
        int avail = m_dbManager ? m_dbManager->getAvailableStockForUniform(uni.getId()) : uni.getQuantity();
        QString label = QString("%1 (%2) - Size %3 Pool [Available: %4 / %5]")
                        .arg(uni.getType(), uni.getTeam().isEmpty() ? "General" : uni.getTeam(),
                             uni.getSize().isEmpty() ? "Standard" : uni.getSize())
                        .arg(avail)
                        .arg(uni.getQuantity());
        ui->uniformCombo->addItem(label, uni.getId());
    }
    onEmployeeChanged(ui->employeeCombo->currentIndex());
}

void IssueDialog::onEmployeeChanged(int index)
{
    if (index < 0 || index >= m_employees.size() || m_uniforms.isEmpty()) return;
    const QString empTeam = m_employees[index].getDepartment();
    for (int i = 0; i < m_uniforms.size(); ++i) {
        int avail = m_dbManager ? m_dbManager->getAvailableStockForUniform(m_uniforms[i].getId()) : m_uniforms[i].getQuantity();
        if (m_uniforms[i].getTeam() == empTeam && avail > 0) {
            ui->uniformCombo->setCurrentIndex(i);
            break;
        }
    }
}

void IssueDialog::on_okBtn_clicked()
{
    m_issue.setEmployeeId(ui->employeeCombo->currentData().toInt());
    m_issue.setUniformId(ui->uniformCombo->currentData().toInt());
    m_issue.setQuantity(ui->quantitySpinBox->value());
    m_issue.setIssueDate(ui->issueDateEdit->date());
    m_issue.setStatus("Issued");
    accept();
}

void IssueDialog::on_cancelBtn_clicked()
{
    reject();
}
