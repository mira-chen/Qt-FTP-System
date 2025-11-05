#ifndef RECORDSDIALOG_H
#define RECORDSDIALOG_H
#pragma once
#include <QDialog>
#include <QSqlTableModel>

namespace Ui { class RecordsDialog; }

class RecordsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RecordsDialog(QWidget *parent = nullptr);
    ~RecordsDialog() override;

private slots:
    void onRefresh();
    void onApplyFilter();
    void onClearFilter();
    void onExportCsv();

private:
    Ui::RecordsDialog *ui;
    QSqlTableModel *model;
    void setupModelAndView();
    QString currentFilter() const;
};


#endif // RECORDSDIALOG_H
