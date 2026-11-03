#ifndef ISSUEDIALOG_H
#define ISSUEDIALOG_H

#include <QDialog>
#include <QList>
#include "uniformissue.h"
#include "employee.h"
#include "uniform.h"

class DatabaseManager;

namespace Ui {
class IssueDialog;
}

class IssueDialog : public QDialog
{
    Q_OBJECT

public:
    explicit IssueDialog(QWidget *parent = nullptr);
    ~IssueDialog();

    UniformIssue getIssueData() const;
    void setEmployeeList(const QList<Employee>& employees);
    void setUniformList(const QList<Uniform>& uniforms, DatabaseManager* dbManager = nullptr);

private slots:
    void onEmployeeChanged(int index);
    void on_okBtn_clicked();
    void on_cancelBtn_clicked();

private:
    Ui::IssueDialog *ui;
    UniformIssue m_issue;
    QList<Employee> m_employees;
    QList<Uniform> m_uniforms;
    DatabaseManager* m_dbManager = nullptr;
};

#endif // ISSUEDIALOG_H
