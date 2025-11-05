#include "RecordsDialog.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include "ui_recordsdialog.h"
RecordsDialog::RecordsDialog(QWidget *parent)
    : QDialog(parent),
      ui(new Ui::RecordsDialog),
      model(nullptr)
{
    ui->setupUi(this);

    // 界面：推荐在 Qt Designer 中创建一个 dialog，包含：
    // - lineEdit_search (QLineEdit)
    // - comboBox_action (QComboBox) 包含: "All","upload","download","delete"
    // - btn_apply (QPushButton)
    // - btn_clear (QPushButton)
    // - btn_refresh (QPushButton)
    // - btn_export (QPushButton)
    // - tableView_logs (QTableView)

    // 如果你没有用 Designer，可以手动 new 控件并布局，但这里假设 ui 文件存在
    setupModelAndView();

    connect(ui->btn_refresh, &QPushButton::clicked, this, &RecordsDialog::onRefresh);
    connect(ui->btn_apply, &QPushButton::clicked, this, &RecordsDialog::onApplyFilter);
    connect(ui->btn_clear, &QPushButton::clicked, this, &RecordsDialog::onClearFilter);
    connect(ui->btn_export, &QPushButton::clicked, this, &RecordsDialog::onExportCsv);
}

RecordsDialog::~RecordsDialog()
{
    delete ui;
}

void RecordsDialog::setupModelAndView()
{
    // 复用已存在的默认连接
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isValid() || !db.isOpen()) {
        QMessageBox::warning(this, "数据库未连接", "请先确保数据库连接已打开。");
        return;
    }

    model = new QSqlTableModel(this, db);
    model->setTable("file_logs");
    model->setEditStrategy(QSqlTableModel::OnManualSubmit); // 只读视图，防止误改
    model->select();

    // 设置表头显示友好文本（如果需要）
    model->setHeaderData(model->fieldIndex("id"), Qt::Horizontal, "ID");
    model->setHeaderData(model->fieldIndex("username"), Qt::Horizontal, "用户名");
    model->setHeaderData(model->fieldIndex("action"), Qt::Horizontal, "操作");
    model->setHeaderData(model->fieldIndex("filename"), Qt::Horizontal, "文件名");
    model->setHeaderData(model->fieldIndex("filesize"), Qt::Horizontal, "大小(bytes)");
    model->setHeaderData(model->fieldIndex("log_time"), Qt::Horizontal, "时间");

    ui->tableView_logs->setModel(model);
    ui->tableView_logs->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView_logs->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView_logs->setEditTriggers(QAbstractItemView::NoEditTriggers); // 只读
    ui->tableView_logs->horizontalHeader()->setStretchLastSection(true);
    ui->tableView_logs->setSortingEnabled(true);
    ui->tableView_logs->sortByColumn(model->fieldIndex("log_time"), Qt::DescendingOrder);

    // 填充 action 下拉选项（若你在 Designer 中已填可忽略）
    ui->comboBox_action->clear();
    ui->comboBox_action->addItem("All");
    ui->comboBox_action->addItem("upload");
    ui->comboBox_action->addItem("download");
    ui->comboBox_action->addItem("delete");
}

QString RecordsDialog::currentFilter() const
{
    QStringList parts;
    QString user = ui->lineEdit_search->text().trimmed();
    if (!user.isEmpty()) {
        parts << QString("username LIKE '%%1%'").arg(user.replace("'", "''"));
    }
    QString action = ui->comboBox_action->currentText();
    if (action != "All") {
        parts << QString("action = '%1'").arg(action);
    }
    return parts.isEmpty() ? QString() : parts.join(" AND ");
}

void RecordsDialog::onApplyFilter()
{
    if (!model) return;
    QString f = currentFilter();
    model->setFilter(f);
    model->select();
}

void RecordsDialog::onClearFilter()
{
    if (!model) return;
    ui->lineEdit_search->clear();
    ui->comboBox_action->setCurrentIndex(0);
    model->setFilter(QString());
    model->select();
}

void RecordsDialog::onRefresh()
{
    if (!model) return;
    model->select();
}

void RecordsDialog::onExportCsv()
{
    if (!model) return;
    QString path = QFileDialog::getSaveFileName(this, "导出为 CSV", QString(), "CSV 文件 (*.csv)");
    if (path.isEmpty()) return;

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "导出失败", "无法打开文件以写入");
        return;
    }

    QTextStream out(&f);
    // 写表头
    QStringList headers;
    for (int c = 0; c < model->columnCount(); ++c) {
        headers << model->headerData(c, Qt::Horizontal).toString();
    }
    out << headers.join(",") << "\n";

    // 写行
    for (int r = 0; r < model->rowCount(); ++r) {
        QStringList rowValues;
        for (int c = 0; c < model->columnCount(); ++c) {
            QVariant v = model->record(r).value(c);
            QString s = v.toString();
            // 简单转义逗号/引号
            if (s.contains(',') || s.contains('"')) s.replace("\"", "\"\"");
            if (s.contains(',')) s = QString("\"%1\"").arg(s);
            rowValues << s;
        }
        out << rowValues.join(",") << "\n";
    }

    f.close();
    QMessageBox::information(this, "导出完成", "已成功导出 CSV 文件");
}
