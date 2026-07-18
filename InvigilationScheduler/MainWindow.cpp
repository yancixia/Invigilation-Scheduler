#include "MainWindow.h"

#include "BarChartWidget.h"
#include "DataLoader.h"
#include "Exporter.h"
#include "Scheduler.h"
#include "Statistics.h"
#include "Validator.h"

#include <QAbstractItemView>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QVBoxLayout>

namespace
{
QString defaultSavePath(const QString& fileName)
{
    return QDir::current().filePath(fileName);
}

bool isValidDateText(const QString& date)
{
    return QDate::fromString(date.trimmed(), "yyyy-MM-dd").isValid();
}

QString normalizedText(const QString& text)
{
    return text.trimmed();
}

bool isSameExamRecord(const ExamRecord& left, const ExamRecord& right)
{
    return normalizedText(left.course) == normalizedText(right.course) &&
           normalizedText(left.rawTeacherField) == normalizedText(right.rawTeacherField) &&
           normalizedText(left.rawExamTime) == normalizedText(right.rawExamTime) &&
           normalizedText(left.examRoom) == normalizedText(right.examRoom);
}

QString findNotificationScriptPath(const QString& folderName, const QString& scriptName)
{
    const QString relativeScript = folderName + "/" + scriptName;
    const QString outputsRelativeScript = "outputs/" + folderName + "/" + scriptName;
    const QString siblingRelativeScript = "../" + folderName + "/" + scriptName;
    const QStringList startPaths{QDir::currentPath(), QCoreApplication::applicationDirPath()};

    for (const QString& startPath : startPaths) {
        QDir dir(startPath);
        for (int i = 0; i < 8; ++i) {
            const QStringList candidates{
                dir.filePath(relativeScript),
                dir.filePath(outputsRelativeScript),
                dir.filePath(siblingRelativeScript)
            };
            for (const QString& candidate : candidates) {
                const QFileInfo info(candidate);
                if (info.exists() && info.isFile()) {
                    return info.absoluteFilePath();
                }
            }
            if (!dir.cdUp()) {
                break;
            }
        }
    }
    return QString();
}

QString findEmailScriptPath()
{
    return findNotificationScriptPath("EmailInvigilationSender", "send_invigilation_email.py");
}

QString findWeComScriptPath()
{
    return findNotificationScriptPath("WeComInvigilationSender", "send_invigilation_wecom.py");
}

QString projectRootPath()
{
    const QStringList startPaths{QDir::currentPath(), QCoreApplication::applicationDirPath()};
    for (const QString& startPath : startPaths) {
        QDir dir(startPath);
        for (int i = 0; i < 8; ++i) {
            if (QFileInfo::exists(dir.filePath("CMakeLists.txt")) &&
                QFileInfo::exists(dir.filePath("MainWindow.cpp"))) {
                return dir.absolutePath();
            }
            if (!dir.cdUp()) {
                break;
            }
        }
    }
    return QDir::currentPath();
}

QString savedSchedulePath()
{
    return QDir(projectRootPath()).filePath("saved_invigilation_records.csv");
}

QString firstExistingFile(const QDir& dir, const QStringList& fileNames)
{
    for (const QString& fileName : fileNames) {
        const QFileInfo info(dir.filePath(fileName));
        if (info.exists() && info.isFile()) {
            return info.absoluteFilePath();
        }
    }
    return QString();
}

QString processText(const QByteArray& text)
{
    return QString::fromUtf8(text).trimmed();
}
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    buildUi();
    resize(1280, 820);
    setWindowTitle("监考安排系统 - InvigilationScheduler");
    addLog("欢迎使用监考安排系统。请先导入教师名单，再导入考试安排表。");
    loadSavedSchedule();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    const QMessageBox::StandardButton choice = QMessageBox::question(
        this,
        "确认退出",
        "确定退出吗？\n\n如果当前有监考安排，系统会自动保存，下次打开会自动恢复。",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (choice != QMessageBox::Yes) {
        event->ignore();
        return;
    }

    QString error;
    if (!saveCurrentScheduleSilently(&error) && !error.isEmpty()) {
        const QMessageBox::StandardButton exitAnyway = QMessageBox::question(
            this,
            "自动保存失败",
            "退出前自动保存失败：\n" + error + "\n\n仍然退出吗？",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (exitAnyway != QMessageBox::Yes) {
            event->ignore();
            return;
        }
    }

    event->accept();
}

void MainWindow::buildUi()
{
    QWidget* central = new QWidget(this);
    QVBoxLayout* rootLayout = new QVBoxLayout(central);

    QGroupBox* importBox = new QGroupBox("文件导入", this);
    QGridLayout* importLayout = new QGridLayout(importBox);
    m_importTeacherButton = new QPushButton("导入教师名单", this);
    m_importExamButton = new QPushButton("导入考试安排表", this);
    m_importScheduleButton = new QPushButton("导入监考安排", this);
    m_teacherPathLabel = new QLabel("当前教师名单：未导入", this);
    m_examPathLabel = new QLabel("当前考试安排表：未导入", this);
    m_importedSchedulePathLabel = new QLabel("当前监考安排文件：未导入", this);
    m_teacherPathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_examPathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_importedSchedulePathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    importLayout->addWidget(m_importTeacherButton, 0, 0);
    importLayout->addWidget(m_teacherPathLabel, 0, 1);
    importLayout->addWidget(m_importExamButton, 1, 0);
    importLayout->addWidget(m_examPathLabel, 1, 1);
    importLayout->addWidget(m_importScheduleButton, 2, 0);
    importLayout->addWidget(m_importedSchedulePathLabel, 2, 1);
    importLayout->setColumnStretch(1, 1);

    QGroupBox* actionBox = new QGroupBox("核心操作", this);
    QHBoxLayout* actionLayout = new QHBoxLayout(actionBox);
    m_filterButton = new QPushButton("筛选本系考试", this);
    m_scheduleButton = new QPushButton("生成监考安排", this);
    m_clearSavedScheduleButton = new QPushButton("清除以前数据", this);
    m_exportButton = new QPushButton("导出监考安排", this);
    m_statisticsButton = new QPushButton("生成统计文件", this);
    m_sendEmailButton = new QPushButton("通知邮件", this);
    m_sendWeComButton = new QPushButton("企业微信通知", this);
    actionLayout->addWidget(m_filterButton);
    actionLayout->addWidget(m_scheduleButton);
    actionLayout->addWidget(m_clearSavedScheduleButton);
    actionLayout->addWidget(m_exportButton);
    actionLayout->addWidget(m_statisticsButton);
    actionLayout->addWidget(m_sendEmailButton);
    actionLayout->addWidget(m_sendWeComButton);
    actionLayout->addStretch();

    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);
    m_table = new QTableWidget(this);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->setVisible(false);
    splitter->addWidget(m_table);

    QWidget* sidePanel = new QWidget(this);
    QVBoxLayout* sideLayout = new QVBoxLayout(sidePanel);

    QGroupBox* editBox = new QGroupBox("新增和修改", this);
    QFormLayout* formLayout = new QFormLayout(editBox);
    m_courseEdit = new QLineEdit(this);
    m_instructorEdit = new QLineEdit(this);
    m_timeEdit = new QLineEdit(this);
    m_roomEdit = new QLineEdit(this);
    m_studentCountEdit = new QLineEdit(this);
    m_classNameEdit = new QLineEdit(this);
    m_classCompositionEdit = new QLineEdit(this);
    m_invigilator1Edit = new QLineEdit(this);
    m_invigilator2Edit = new QLineEdit(this);
    m_invigilator3Edit = new QLineEdit(this);
    m_timeEdit->setPlaceholderText("2024-06-20(16:00-18:00)");
    formLayout->addRow("课程名称", m_courseEdit);
    formLayout->addRow("任课教师", m_instructorEdit);
    formLayout->addRow("考试时间", m_timeEdit);
    formLayout->addRow("考试教室", m_roomEdit);
    formLayout->addRow("考场人数", m_studentCountEdit);
    formLayout->addRow("教学班名称", m_classNameEdit);
    formLayout->addRow("班级组成", m_classCompositionEdit);
    formLayout->addRow("监考教师1", m_invigilator1Edit);
    formLayout->addRow("监考教师2", m_invigilator2Edit);
    formLayout->addRow("监考教师3", m_invigilator3Edit);

    QPushButton* addButton = new QPushButton("新增记录", this);
    QPushButton* batchButton = new QPushButton("批量新增考试", this);
    QPushButton* updateButton = new QPushButton("修改选中记录", this);
    QPushButton* deleteButton = new QPushButton("删除选中记录", this);
    QPushButton* clearButton = new QPushButton("清空输入", this);
    QGridLayout* editButtonLayout = new QGridLayout();
    editButtonLayout->addWidget(addButton, 0, 0);
    editButtonLayout->addWidget(batchButton, 0, 1);
    editButtonLayout->addWidget(updateButton, 1, 0);
    editButtonLayout->addWidget(deleteButton, 1, 1);
    editButtonLayout->addWidget(clearButton, 2, 0, 1, 2);
    formLayout->addRow(editButtonLayout);

    QGroupBox* queryBox = new QGroupBox("查询", this);
    QFormLayout* queryLayout = new QFormLayout(queryBox);
    m_teacherQueryEdit = new QLineEdit(this);
    m_dateQueryEdit = new QLineEdit(this);
    m_dateQueryEdit->setPlaceholderText("YYYY-MM-DD");
    QPushButton* teacherQueryButton = new QPushButton("查询教师监考", this);
    QPushButton* dateQueryButton = new QPushButton("查询日期监考", this);
    QPushButton* exportQueryButton = new QPushButton("导出查询结果", this);
    QPushButton* showAllButton = new QPushButton("显示全部安排", this);
    queryLayout->addRow("教师姓名", m_teacherQueryEdit);
    queryLayout->addRow(teacherQueryButton);
    queryLayout->addRow("日期", m_dateQueryEdit);
    queryLayout->addRow(dateQueryButton);
    queryLayout->addRow(exportQueryButton);
    queryLayout->addRow(showAllButton);

    sideLayout->addWidget(editBox);
    sideLayout->addWidget(queryBox);
    sideLayout->addStretch();

    QScrollArea* sideScroll = new QScrollArea(this);
    sideScroll->setWidget(sidePanel);
    sideScroll->setWidgetResizable(true);
    sideScroll->setMinimumWidth(350);
    splitter->addWidget(sideScroll);
    splitter->setStretchFactor(0, 4);
    splitter->setStretchFactor(1, 1);

    QGroupBox* logBox = new QGroupBox("日志", this);
    QVBoxLayout* logLayout = new QVBoxLayout(logBox);
    m_logEdit = new QTextEdit(this);
    m_logEdit->setReadOnly(true);
    m_logEdit->setMinimumHeight(130);
    logLayout->addWidget(m_logEdit);

    QGroupBox* chartBox = new QGroupBox("监考数量柱状图", this);
    QVBoxLayout* chartLayout = new QVBoxLayout(chartBox);
    m_chartWidget = new BarChartWidget(this);
    QScrollArea* chartScroll = new QScrollArea(this);
    chartScroll->setWidget(m_chartWidget);
    chartScroll->setWidgetResizable(false);
    chartScroll->setMinimumHeight(180);
    chartLayout->addWidget(chartScroll);

    QSplitter* bottomSplitter = new QSplitter(Qt::Horizontal, this);
    bottomSplitter->addWidget(logBox);
    bottomSplitter->addWidget(chartBox);
    bottomSplitter->setStretchFactor(0, 3);
    bottomSplitter->setStretchFactor(1, 2);

    rootLayout->addWidget(importBox);
    rootLayout->addWidget(actionBox);
    rootLayout->addWidget(splitter, 1);
    rootLayout->addWidget(bottomSplitter);
    setCentralWidget(central);

    connect(m_importTeacherButton, &QPushButton::clicked, this, &MainWindow::importTeachers);
    connect(m_importExamButton, &QPushButton::clicked, this, &MainWindow::importExams);
    connect(m_importScheduleButton, &QPushButton::clicked, this, &MainWindow::importExportedSchedule);
    connect(m_filterButton, &QPushButton::clicked, this, &MainWindow::filterDepartment);
    connect(m_scheduleButton, &QPushButton::clicked, this, &MainWindow::generateSchedule);
    connect(m_clearSavedScheduleButton, &QPushButton::clicked, this, &MainWindow::clearSavedSchedule);
    connect(m_exportButton, &QPushButton::clicked, this, &MainWindow::exportSchedule);
    connect(m_statisticsButton, &QPushButton::clicked, this, &MainWindow::generateStatisticsFile);
    connect(m_sendEmailButton, &QPushButton::clicked, this, &MainWindow::sendEmailNotifications);
    connect(m_sendWeComButton, &QPushButton::clicked, this, &MainWindow::sendWeComNotifications);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addRecord);
    connect(batchButton, &QPushButton::clicked, this, &MainWindow::batchImportRecords);
    connect(updateButton, &QPushButton::clicked, this, &MainWindow::updateSelectedRecord);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::deleteSelectedRecord);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::clearInputFields);
    connect(teacherQueryButton, &QPushButton::clicked, this, &MainWindow::queryTeacher);
    connect(dateQueryButton, &QPushButton::clicked, this, &MainWindow::queryDate);
    connect(exportQueryButton, &QPushButton::clicked, this, &MainWindow::exportQueryResult);
    connect(showAllButton, &QPushButton::clicked, this, &MainWindow::showAllRecords);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &MainWindow::loadSelectedRowIntoForm);

    resetDisplayToAll();
}

void MainWindow::addLog(const QString& message)
{
    m_logEdit->append(QDateTime::currentDateTime().toString("[yyyy-MM-dd HH:mm:ss] ") + message);
}

void MainWindow::showError(const QString& title, const QString& message)
{
    QMessageBox::warning(this, title, message);
    addLog(message);
}

void MainWindow::showInfo(const QString& message)
{
    QMessageBox::information(this, "提示", message);
    addLog(message);
}

bool MainWindow::confirmOverwrite(const QString& dataName)
{
    return confirmAction("确认覆盖",
                         QString("导入新的%1会覆盖当前已加载的数据，是否继续？").arg(dataName));
}

bool MainWindow::confirmAction(const QString& title, const QString& message)
{
    return QMessageBox::question(this, title, message, QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes;
}

void MainWindow::importTeachers()
{
    const QString filePath = QFileDialog::getOpenFileName(this, "选择教师名单 CSV", QString(), "CSV 文件 (*.csv)");
    if (filePath.isEmpty()) {
        addLog("已取消导入教师名单。");
        return;
    }
    if (!m_teachers.isEmpty() && !confirmOverwrite("教师名单")) {
        addLog("已保留当前教师名单。");
        return;
    }

    QString error;
    QVector<Teacher> teachers = DataLoader::loadTeachers(filePath, &error);
    if (!error.isEmpty() || teachers.isEmpty()) {
        showError("导入失败", error.isEmpty() ? "教师名单为空，请检查文件。" : error);
        return;
    }

    m_teachers = teachers;
    m_teacherFilePath = filePath;
    m_teacherPathLabel->setText("当前教师名单：" + filePath);
    m_filtered = false;
    m_scheduleGenerated = false;
    if (!m_rawExams.isEmpty()) {
        m_exams = m_rawExams;
        resetDisplayToAll();
    }
    updateStatisticsChart();
    addLog(QString("教师名单导入成功，共 %1 位教师。下一步请导入考试安排表或重新筛选本系考试。").arg(m_teachers.size()));
}

void MainWindow::importExams()
{
    const QString filePath = QFileDialog::getOpenFileName(this, "选择考试安排 CSV", QString(), "CSV 文件 (*.csv)");
    if (filePath.isEmpty()) {
        addLog("已取消导入考试安排表。");
        return;
    }
    if ((!m_rawExams.isEmpty() || !m_exams.isEmpty()) && !confirmOverwrite("考试安排")) {
        addLog("已保留当前考试安排数据。");
        return;
    }

    QString error;
    QStringList warnings;
    QVector<ExamRecord> exams = DataLoader::loadExamRecords(filePath, &warnings, &error);
    if (!error.isEmpty() || exams.isEmpty()) {
        showError("导入失败", error.isEmpty() ? "没有读取到考试记录。" : error);
        return;
    }

    m_rawExams = exams;
    m_exams = exams;
    m_examFilePath = filePath;
    m_examPathLabel->setText("当前考试安排表：" + filePath);
    m_filtered = false;
    m_scheduleGenerated = false;
    resetDisplayToAll();
    updateStatisticsChart();

    addLog(QString("考试安排表导入成功，共 %1 条记录。下一步请点击“筛选本系考试”。").arg(m_rawExams.size()));
    for (const QString& warning : warnings) {
        addLog("提醒：" + warning);
    }
}

void MainWindow::importExportedSchedule()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "选择已导出的监考安排 CSV",
        QString(),
        "CSV 文件 (*.csv)");
    if (filePath.isEmpty()) {
        addLog("已取消导入监考安排。");
        return;
    }
    if ((!m_rawExams.isEmpty() || !m_exams.isEmpty()) && !confirmOverwrite("监考安排")) {
        addLog("已保留当前监考安排。");
        return;
    }

    QString error;
    QStringList warnings;
    QVector<ExamRecord> exams = DataLoader::loadExamRecords(filePath, &warnings, &error);
    if (!error.isEmpty() || exams.isEmpty()) {
        showError("导入失败", error.isEmpty() ? "没有读取到监考安排记录。" : error);
        return;
    }

    int invigilatorCount = 0;
    for (const ExamRecord& exam : exams) {
        invigilatorCount += exam.invigilators.size();
    }

    m_rawExams = exams;
    m_exams = exams;
    m_examFilePath = filePath;
    m_importedScheduleFilePath = filePath;
    m_examPathLabel->setText("当前考试安排表：" + filePath);
    m_importedSchedulePathLabel->setText("当前监考安排文件：" + filePath);
    m_filtered = true;
    m_scheduleGenerated = invigilatorCount > 0;
    resetDisplayToAll();
    updateStatisticsChart();

    addLog(QString("监考安排导入成功，共 %1 场考试，读取到 %2 个监考教师填写项。")
               .arg(m_exams.size())
               .arg(invigilatorCount));
    if (invigilatorCount == 0) {
        addLog("提醒：这个文件没有读取到监考教师1/2/3列，请确认导入的是导出的 examinations 文件，不是统计.csv。");
    }
    for (const QString& warning : warnings) {
        addLog("提醒：" + warning);
    }
}

void MainWindow::filterDepartment()
{
    if (m_teachers.isEmpty()) {
        showError("无法筛选", "请先导入教师名单。");
        return;
    }
    if (m_rawExams.isEmpty()) {
        showError("无法筛选", "请先导入考试安排表。");
        return;
    }

    m_exams = DataLoader::filterDepartmentExams(m_rawExams, m_teachers);
    m_filtered = true;
    m_scheduleGenerated = false;
    resetDisplayToAll();
    updateStatisticsChart();
    addLog(QString("筛选完成：从 %1 条考试记录中找到 %2 条本系考试。筛选依据是任课教师姓名，并排除开课学院明确不是计算机相关学院的重名记录。")
        .arg(m_rawExams.size())
        .arg(m_exams.size()));
}

bool MainWindow::ensureReadyForSchedule()
{
    if (m_teachers.isEmpty()) {
        showError("无法生成安排", "请先导入教师名单。");
        return false;
    }
    if (m_exams.isEmpty()) {
        showError("无法生成安排", "当前没有考试记录，请先导入并筛选考试安排。");
        return false;
    }
    if (!m_filtered && !m_rawExams.isEmpty()) {
        if (!confirmAction("需要先筛选",
                           "当前考试安排还没有按本系教师筛选。是否现在按教师名单筛选本系考试？")) {
            addLog("已取消生成安排。请先点击“筛选本系考试”。");
            return false;
        }
        m_exams = DataLoader::filterDepartmentExams(m_rawExams, m_teachers);
        m_filtered = true;
        addLog(QString("已自动筛选本系考试，共 %1 条。").arg(m_exams.size()));
    }
    return true;
}

void MainWindow::generateSchedule()
{
    if (!ensureReadyForSchedule()) {
        return;
    }

    QStringList warnings;
    scheduleInvigilators(m_exams, m_teachers, warnings);
    m_scheduleGenerated = true;
    resetDisplayToAll();
    updateStatisticsChart();
    addLog(QString("监考安排生成成功，共处理 %1 场考试。").arg(m_exams.size()));
    for (const QString& warning : warnings) {
        addLog("提醒：" + warning);
    }
    addLog("下一步可以查看表格、按教师或日期查询，也可以直接导出监考安排。");
}

void MainWindow::loadSavedSchedule()
{
    const QString filePath = savedSchedulePath();
    if (!QFileInfo::exists(filePath)) {
        return;
    }

    QString error;
    QStringList warnings;
    QVector<ExamRecord> exams = DataLoader::loadExamRecords(filePath, &warnings, &error);
    if (!error.isEmpty() || exams.isEmpty()) {
        addLog("自动恢复上次监考安排失败：" + (error.isEmpty() ? "保存文件为空。" : error));
        return;
    }

    m_rawExams = exams;
    m_exams = exams;
    m_examFilePath = filePath;
    m_importedScheduleFilePath = filePath;
    m_examPathLabel->setText("当前考试安排表：" + filePath);
    m_importedSchedulePathLabel->setText("当前监考安排文件：" + filePath);
    m_filtered = true;
    m_scheduleGenerated = true;
    resetDisplayToAll();
    updateStatisticsChart();

    addLog(QString("已自动恢复上次保存的监考安排，共 %1 场考试。").arg(m_exams.size()));
    for (const QString& warning : warnings) {
        addLog("提醒：" + warning);
    }
}

bool MainWindow::saveCurrentScheduleSilently(QString* errorMessage) const
{
    if (!m_scheduleGenerated || m_exams.isEmpty()) {
        return true;
    }

    return Exporter::exportExamSchedule(savedSchedulePath(), m_exams, errorMessage);
}

void MainWindow::clearArrangementData()
{
    m_rawExams.clear();
    m_exams.clear();
    m_displayIndices.clear();
    m_currentQueryRecords.clear();
    m_examFilePath.clear();
    m_importedScheduleFilePath.clear();
    m_currentQueryTeacher.clear();
    m_currentQueryDate.clear();
    m_filtered = false;
    m_scheduleGenerated = false;
    m_displayMode = DisplayMode::AllRecords;

    m_examPathLabel->setText("当前考试安排表：未导入");
    m_importedSchedulePathLabel->setText("当前监考安排文件：未导入");
    m_teacherQueryEdit->clear();
    m_dateQueryEdit->clear();
    clearInputFields();
    resetDisplayToAll();
    updateStatisticsChart();
}

void MainWindow::clearSavedSchedule()
{
    const QString filePath = savedSchedulePath();
    const bool hasSavedFile = QFileInfo::exists(filePath);
    const bool hasCurrentArrangement = !m_rawExams.isEmpty() || !m_exams.isEmpty();

    if (!hasSavedFile && !hasCurrentArrangement) {
        showInfo("当前没有以前保存的监考安排，也没有正在显示的安排。");
        return;
    }

    if (!confirmAction("确认清除以前数据",
                       "将清空当前界面中的所有监考安排，并删除自动保存的上次结果。\n\n是否继续？")) {
        addLog("已取消清除以前数据。");
        return;
    }

    if (hasSavedFile && !QFile::remove(filePath)) {
        showError("清除失败", "无法删除自动保存文件：" + filePath);
        return;
    }

    clearArrangementData();
    showInfo("以前保存的监考安排和当前安排已清除。");
}

void MainWindow::exportSchedule()
{
    if (!m_scheduleGenerated) {
        showError("无法导出", "请先生成监考安排。");
        return;
    }

    const QString filePath = QFileDialog::getSaveFileName(
        this,
        "导出监考安排",
        defaultSavePath("计算机系_examinations.csv"),
        "CSV 文件 (*.csv)");
    if (filePath.isEmpty()) {
        addLog("已取消导出监考安排。");
        return;
    }

    QString error;
    if (!Exporter::exportExamSchedule(filePath, m_exams, &error)) {
        showError("导出失败", error);
        return;
    }
    addLog("监考安排导出成功：" + filePath);
}

void MainWindow::generateStatisticsFile()
{
    if (!m_scheduleGenerated) {
        showError("无法生成统计", "请先生成监考安排。");
        return;
    }

    const QVector<StatisticItem> statistics = generateStatistics(m_exams, m_teachers);
    const QString filePath = QFileDialog::getSaveFileName(
        this,
        "生成统计文件",
        defaultSavePath("统计.csv"),
        "CSV 文件 (*.csv)");
    if (filePath.isEmpty()) {
        addLog("已取消生成统计文件。");
        return;
    }

    QString error;
    if (!Exporter::exportStatistics(filePath, statistics, &error)) {
        showError("生成失败", error);
        return;
    }
    addLog("统计文件生成成功：" + filePath);
}

void MainWindow::sendEmailNotifications()
{
    const QString scriptPath = findEmailScriptPath();
    if (scriptPath.isEmpty()) {
        showError("找不到邮件脚本",
                  "没有找到 EmailInvigilationSender/send_invigilation_email.py。请确认邮件脚本文件夹和 Qt 项目都在 outputs 目录下。");
        return;
    }

    const QFileInfo scriptInfo(scriptPath);
    const QDir scriptDir = scriptInfo.absoluteDir();
    const QString mappingPath = scriptDir.filePath("teacher_email_mapping.csv");
    if (!QFileInfo::exists(mappingPath)) {
        showError("缺少邮箱对照表",
                  "没有找到 teacher_email_mapping.csv。请先在邮件脚本文件夹里填写老师姓名和邮箱。");
        return;
    }
    const QString statisticsPath = scriptDir.filePath("统计.csv");
    if (!QFileInfo::exists(statisticsPath)) {
        showError("缺少统计文件",
                  "没有找到统计.csv。请先把要测试的统计.csv 放到邮件脚本文件夹里，或用“生成统计文件”手动导出到该文件夹。");
        return;
    }

    if (!confirmAction("确认执行邮件脚本",
                       "系统将直接读取邮件脚本文件夹里已有的“统计.csv”，然后运行 Python 邮件脚本。\n\n"
                       "如果脚本中 REALLY_SEND = False，只会预览；如果改成 True，会真实发送邮件。\n\n"
                       "是否继续？")) {
        addLog("已取消通知邮件。");
        return;
    }

    addLog("邮件脚本将读取已有统计文件：" + statisticsPath);

    QStringList attempts;
    QString finalOutput;
    QString finalError;
    int exitCode = -1;
    bool started = false;

    QList<QPair<QString, QStringList>> commands{
        {QString("python"), QStringList{scriptPath}},
        {QString("py"), QStringList{"-3", scriptPath}}
    };
    const QString bundledPython = QDir::home().filePath(".cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe");
    if (QFileInfo::exists(bundledPython)) {
        commands.append({bundledPython, QStringList{scriptPath}});
    }

    for (const auto& command : commands) {
        QProcess process;
        process.setWorkingDirectory(scriptDir.absolutePath());
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert("PYTHONIOENCODING", "utf-8");
        process.setProcessEnvironment(env);

        process.start(command.first, command.second);
        if (!process.waitForStarted(3000)) {
            attempts.append(command.first);
            continue;
        }

        started = true;
        if (!process.waitForFinished(120000)) {
            process.kill();
            process.waitForFinished();
            showError("邮件脚本超时", "Python 邮件脚本运行超过 120 秒，系统已停止等待。请检查邮箱配置或网络。");
            return;
        }

        exitCode = process.exitCode();
        finalOutput = processText(process.readAllStandardOutput());
        finalError = processText(process.readAllStandardError());
        break;
    }

    if (!started) {
        showError("无法运行 Python",
                  "系统尝试运行 python 和 py 都失败了。请在 VS Code 或系统环境中安装 Python，并确认命令行可以运行 python。");
        addLog("尝试过的 Python 命令：" + attempts.join("、"));
        return;
    }

    if (!finalOutput.isEmpty()) {
        addLog("邮件脚本输出：\n" + finalOutput);
    }
    if (!finalError.isEmpty()) {
        addLog("邮件脚本错误信息：\n" + finalError);
    }

    if (exitCode == 0) {
        showInfo("邮件脚本执行完成。请查看日志确认是预览模式还是真实发送模式。");
    } else {
        showError("邮件脚本执行失败",
                  QString("Python 脚本返回错误码：%1。请查看日志中的错误信息。").arg(exitCode));
    }
}

void MainWindow::sendWeComNotifications()
{
    const QString scriptPath = findWeComScriptPath();
    if (scriptPath.isEmpty()) {
        showError("找不到企业微信脚本",
                  "没有找到 WeComInvigilationSender/send_invigilation_wecom.py。请确认企业微信脚本文件夹和 Qt 项目都在 outputs 目录下。");
        return;
    }

    const QFileInfo scriptInfo(scriptPath);
    const QDir scriptDir = scriptInfo.absoluteDir();
    const QString mappingPath = scriptDir.filePath("teacher_wecom_mapping.csv");
    if (!QFileInfo::exists(mappingPath)) {
        showError("缺少企业微信对照表",
                  "没有找到 teacher_wecom_mapping.csv。请先在企业微信脚本文件夹里放入老师姓名对照表；UserID 可用于群里 @ 老师。");
        return;
    }

    const QString statisticsPath = scriptDir.filePath("统计.csv");
    if (!QFileInfo::exists(statisticsPath)) {
        showError("缺少统计文件",
                  "没有找到统计.csv。请先把要测试的统计.csv 放到企业微信脚本文件夹里。");
        return;
    }

    if (!confirmAction("确认执行企业微信脚本",
                       "系统将直接读取企业微信脚本文件夹里已有的“统计.csv”：\n" + statisticsPath + "\n\n"
                       "如果脚本中 REALLY_SEND = False，只会预览；如果改成 True，会通过企业微信群机器人 Webhook 真实发送消息。\n\n"
                       "是否继续？")) {
        addLog("已取消企业微信通知。");
        return;
    }

    addLog("企业微信脚本将读取已有统计文件：" + statisticsPath);

    QStringList attempts;
    QString finalOutput;
    QString finalError;
    int exitCode = -1;
    bool started = false;

    QList<QPair<QString, QStringList>> commands{
        {QString("python"), QStringList{scriptPath}},
        {QString("py"), QStringList{"-3", scriptPath}}
    };
    const QString bundledPython = QDir::home().filePath(".cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe");
    if (QFileInfo::exists(bundledPython)) {
        commands.append({bundledPython, QStringList{scriptPath}});
    }

    for (const auto& command : commands) {
        QProcess process;
        process.setWorkingDirectory(scriptDir.absolutePath());
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert("PYTHONIOENCODING", "utf-8");
        process.setProcessEnvironment(env);

        process.start(command.first, command.second);
        if (!process.waitForStarted(3000)) {
            attempts.append(command.first);
            continue;
        }

        started = true;
        if (!process.waitForFinished(120000)) {
            process.kill();
            process.waitForFinished();
            showError("企业微信脚本超时", "Python 企业微信脚本运行超过 120 秒，系统已停止等待。请检查企业微信配置或网络。");
            return;
        }

        exitCode = process.exitCode();
        finalOutput = processText(process.readAllStandardOutput());
        finalError = processText(process.readAllStandardError());
        break;
    }

    if (!started) {
        showError("无法运行 Python",
                  "系统尝试运行 python 和 py 都失败了。请在 VS Code 或系统环境中安装 Python，并确认命令行可以运行 python。");
        addLog("尝试过的 Python 命令：" + attempts.join("、"));
        return;
    }

    if (!finalOutput.isEmpty()) {
        addLog("企业微信脚本输出：\n" + finalOutput);
    }
    if (!finalError.isEmpty()) {
        addLog("企业微信脚本错误信息：\n" + finalError);
    }

    if (exitCode == 0) {
        showInfo("企业微信脚本执行完成。请查看日志确认是预览模式还是真实发送模式。");
    } else {
        showError("企业微信脚本执行失败",
                  QString("Python 脚本返回错误码：%1。请查看日志中的错误信息。").arg(exitCode));
    }
}

QStringList MainWindow::collectInvigilatorInputs() const
{
    QStringList names;
    const QList<QLineEdit*> edits{m_invigilator1Edit, m_invigilator2Edit, m_invigilator3Edit};
    for (const QLineEdit* edit : edits) {
        const QString name = edit->text().trimmed();
        if (!name.isEmpty()) {
            names.append(name);
        }
    }
    return names;
}

bool MainWindow::applyInputsToRecord(ExamRecord& record, QStringList& errors, bool includeInvigilators) const
{
    QStringList missing;
    record.course = m_courseEdit->text().trimmed();
    record.rawTeacherField = m_instructorEdit->text().trimmed();
    record.rawExamTime = m_timeEdit->text().trimmed();
    record.examRoom = m_roomEdit->text().trimmed();
    record.teachingClassName = m_classNameEdit->text().trimmed();
    record.classComposition = m_classCompositionEdit->text().trimmed();

    if (record.course.isEmpty()) {
        missing.append("课程名称");
    }
    if (record.rawTeacherField.isEmpty()) {
        missing.append("任课教师");
    }
    if (record.rawExamTime.isEmpty()) {
        missing.append("考试时间");
    }
    if (record.examRoom.isEmpty()) {
        missing.append("考试教室");
    }
    if (m_studentCountEdit->text().trimmed().isEmpty()) {
        missing.append("考场人数");
    }
    if (!missing.isEmpty()) {
        errors.append("缺少必填项：" + missing.join("、"));
    }

    bool ok = false;
    const int studentCount = m_studentCountEdit->text().trimmed().toInt(&ok);
    if (!ok || studentCount <= 0) {
        errors.append("考场人数必须是正整数。");
    } else {
        record.studentCount = studentCount;
    }

    record.instructorNames = parseTeacherNames(record.rawTeacherField);
    record.examTime = parseExamTime(record.rawExamTime);
    if (!record.examTime.valid) {
        errors.append(record.examTime.error);
    }

    if (includeInvigilators) {
        record.invigilators = collectInvigilatorInputs();
    }

    return errors.isEmpty();
}

bool MainWindow::examRecordExists(const ExamRecord& record, int ignoredIndex) const
{
    for (int i = 0; i < m_exams.size(); ++i) {
        if (i == ignoredIndex) {
            continue;
        }
        if (isSameExamRecord(m_exams.at(i), record)) {
            return true;
        }
    }
    return false;
}

bool MainWindow::hasSevereValidationIssues(const QStringList& messages) const
{
    for (const QString& message : messages) {
        if (message.startsWith("错误：")) {
            return true;
        }
    }
    return false;
}

void MainWindow::addRecord()
{
    if (m_teachers.isEmpty()) {
        showError("无法新增", "请先导入教师名单，新记录需要自动安排监考教师。");
        return;
    }
    if (!m_filtered && !m_rawExams.isEmpty()) {
        showError("无法新增", "请先筛选本系考试，再新增本系考试记录。");
        return;
    }

    ExamRecord record;
    record.openCollege = "计算机学院";
    record.invigilatingCollege = "计算机系";

    QStringList errors;
    applyInputsToRecord(record, errors, false);
    if (examRecordExists(record)) {
        errors.append("已经存在课程、任课教师、考试时间和考试教室都相同的记录。");
    }
    if (!errors.isEmpty()) {
        showError("新增失败", errors.join("\n"));
        return;
    }

    m_exams.append(record);
    rescheduleAndRefresh(QString("新增记录成功：%1。系统已重新生成监考安排。").arg(record.course));
    clearInputFields();
}

void MainWindow::batchImportRecords()
{
    if (m_teachers.isEmpty()) {
        showError("无法批量新增", "请先导入教师名单。");
        return;
    }
    if (!m_filtered && !m_rawExams.isEmpty()) {
        showError("无法批量新增", "请先筛选本系考试，再批量新增本系考试记录。");
        return;
    }

    const QString filePath = QFileDialog::getOpenFileName(this, "选择批量新增 CSV", QString(), "CSV 文件 (*.csv)");
    if (filePath.isEmpty()) {
        addLog("已取消批量新增。");
        return;
    }

    QString error;
    QStringList warnings;
    QVector<ExamRecord> imported = DataLoader::loadExamRecords(filePath, &warnings, &error);
    if (!error.isEmpty() || imported.isEmpty()) {
        showError("批量新增失败", error.isEmpty() ? "没有读取到可新增的考试记录。" : error);
        return;
    }

    int addedCount = 0;
    int skippedCount = 0;
    for (ExamRecord& record : imported) {
        QStringList rowErrors;
        if (record.course.trimmed().isEmpty()) {
            rowErrors.append("课程为空");
        }
        if (record.rawTeacherField.trimmed().isEmpty()) {
            rowErrors.append("任课教师为空");
        }
        if (!record.examTime.valid) {
            rowErrors.append("考试时间格式错误");
        }
        if (record.examRoom.trimmed().isEmpty()) {
            rowErrors.append("考试教室为空");
        }
        if (record.studentCount <= 0) {
            rowErrors.append("考场人数不是正整数");
        }
        if (examRecordExists(record)) {
            rowErrors.append("相同考试记录已存在");
        }

        if (!rowErrors.isEmpty()) {
            ++skippedCount;
            addLog(QString("跳过课程“%1”：%2。").arg(record.course, rowErrors.join("、")));
            continue;
        }

        if (record.openCollege.isEmpty()) {
            record.openCollege = "计算机学院";
        }
        if (record.invigilatingCollege.isEmpty()) {
            record.invigilatingCollege = "计算机系";
        }
        m_exams.append(record);
        ++addedCount;
    }

    for (const QString& warning : warnings) {
        addLog("提醒：" + warning);
    }

    if (addedCount == 0) {
        showError("批量新增未完成", QString("没有新增记录，已跳过 %1 条。").arg(skippedCount));
        return;
    }

    rescheduleAndRefresh(QString("批量新增完成：新增 %1 条，跳过 %2 条。系统已重新生成监考安排。")
        .arg(addedCount)
        .arg(skippedCount));
}

void MainWindow::updateSelectedRecord()
{
    const int index = selectedExamIndex();
    if (index < 0) {
        showError("无法修改", "请先选择一条考试记录。");
        return;
    }

    ExamRecord updated = m_exams.at(index);
    QStringList errors;
    applyInputsToRecord(updated, errors, true);
    if (examRecordExists(updated, index)) {
        errors.append("已经存在课程、任课教师、考试时间和考试教室都相同的记录。");
    }
    if (!errors.isEmpty()) {
        showError("修改失败", errors.join("\n"));
        return;
    }

    QVector<ExamRecord> candidate = m_exams;
    candidate[index] = updated;
    if (m_scheduleGenerated) {
        const QStringList validationMessages = validateSchedule(candidate, m_teachers);
        if (hasSevereValidationIssues(validationMessages)) {
            showError("修改不合法", validationMessages.join("\n"));
            return;
        }
        for (const QString& message : validationMessages) {
            addLog(message);
        }
    }

    m_exams[index] = updated;
    refreshTable();
    updateStatisticsChart();
    addLog(QString("修改成功：课程“%1”的记录已更新。").arg(updated.course));
}

void MainWindow::deleteSelectedRecord()
{
    const int index = selectedExamIndex();
    if (index < 0) {
        showError("无法删除", "请先选择一条考试记录。");
        return;
    }

    const QString course = m_exams.at(index).course;
    if (!confirmAction("确认删除", QString("确定要删除课程“%1”的考试记录吗？").arg(course))) {
        addLog("已取消删除。");
        return;
    }

    m_exams.removeAt(index);
    if (m_scheduleGenerated) {
        rescheduleAndRefresh(QString("已删除课程“%1”，系统已重新生成监考安排。").arg(course));
    } else {
        resetDisplayToAll();
        updateStatisticsChart();
        addLog(QString("已删除课程“%1”。").arg(course));
    }
}

void MainWindow::rescheduleAndRefresh(const QString& reason)
{
    QStringList warnings;
    scheduleInvigilators(m_exams, m_teachers, warnings);
    m_scheduleGenerated = true;
    resetDisplayToAll();
    updateStatisticsChart();
    addLog(reason);
    for (const QString& warning : warnings) {
        addLog("提醒：" + warning);
    }
}

QVector<int> MainWindow::teacherQueryIndices(const QString& teacherName) const
{
    QVector<int> indices;
    const QString name = teacherName.trimmed();
    for (int i = 0; i < m_exams.size(); ++i) {
        if (m_exams.at(i).invigilators.contains(name)) {
            indices.append(i);
        }
    }
    return indices;
}

QVector<int> MainWindow::dateQueryIndices(const QString& date) const
{
    QVector<int> indices;
    const QString targetDate = date.trimmed();
    for (int i = 0; i < m_exams.size(); ++i) {
        if (m_exams.at(i).examTime.valid && m_exams.at(i).examTime.date == targetDate) {
            indices.append(i);
        }
    }
    return indices;
}

void MainWindow::queryTeacher()
{
    if (!m_scheduleGenerated) {
        showError("无法查询", "请先生成监考安排。");
        return;
    }

    const QString teacherName = m_teacherQueryEdit->text().trimmed();
    if (teacherName.isEmpty()) {
        showError("无法查询", "请输入教师姓名。");
        return;
    }

    m_displayMode = DisplayMode::TeacherQuery;
    m_currentQueryTeacher = teacherName;
    m_currentQueryDate.clear();
    m_displayIndices = teacherQueryIndices(teacherName);
    m_currentQueryRecords = Exporter::queryByTeacher(m_exams, teacherName);
    refreshTable();
    addLog(QString("查询完成：%1 共有 %2 场监考。").arg(teacherName).arg(m_displayIndices.size()));
}

void MainWindow::queryDate()
{
    if (!m_scheduleGenerated) {
        showError("无法查询", "请先生成监考安排。");
        return;
    }

    const QString date = m_dateQueryEdit->text().trimmed();
    if (!isValidDateText(date)) {
        showError("无法查询", "请输入正确日期，格式为 YYYY-MM-DD，例如 2024-06-20。");
        return;
    }

    m_displayMode = DisplayMode::DateQuery;
    m_currentQueryDate = date;
    m_currentQueryTeacher.clear();
    m_displayIndices = dateQueryIndices(date);
    m_currentQueryRecords = Exporter::queryByDate(m_exams, date);
    refreshTable();
    addLog(QString("查询完成：%1 共有 %2 场考试监考。").arg(date).arg(m_displayIndices.size()));
}

void MainWindow::exportQueryResult()
{
    if (m_displayMode == DisplayMode::AllRecords || m_currentQueryRecords.isEmpty()) {
        showError("无法导出", "请先完成一次教师查询或日期查询，并确认查询结果不为空。");
        return;
    }

    QString defaultName;
    if (m_displayMode == DisplayMode::TeacherQuery) {
        defaultName = m_currentQueryTeacher + ".csv";
    } else {
        defaultName = m_currentQueryDate + ".csv";
    }

    const QString filePath = QFileDialog::getSaveFileName(
        this,
        "导出查询结果",
        defaultSavePath(defaultName),
        "CSV 文件 (*.csv)");
    if (filePath.isEmpty()) {
        addLog("已取消导出查询结果。");
        return;
    }

    QString error;
    bool ok = false;
    if (m_displayMode == DisplayMode::TeacherQuery) {
        ok = Exporter::exportTeacherQuery(filePath, m_currentQueryRecords, m_currentQueryTeacher, &error);
    } else {
        ok = Exporter::exportDateQuery(filePath, m_currentQueryRecords, &error);
    }

    if (!ok) {
        showError("导出失败", error);
        return;
    }
    addLog("查询结果导出成功：" + filePath);
}

void MainWindow::showAllRecords()
{
    resetDisplayToAll();
    addLog("已显示全部当前考试安排。");
}

void MainWindow::resetDisplayToAll()
{
    m_displayMode = DisplayMode::AllRecords;
    m_currentQueryRecords.clear();
    m_currentQueryTeacher.clear();
    m_currentQueryDate.clear();
    m_displayIndices.clear();
    for (int i = 0; i < m_exams.size(); ++i) {
        m_displayIndices.append(i);
    }
    refreshTable();
}

void MainWindow::refreshTable()
{
    m_table->clear();

    QStringList headers;
    if (m_displayMode == DisplayMode::TeacherQuery) {
        headers = {"课程", "任课教师", "考试时间", "考试教室", "考场人数", "该教师身份"};
    } else if (m_displayMode == DisplayMode::DateQuery) {
        headers = {"课程", "任课教师", "考试时间", "考试教室", "考场人数",
                   "监考教师1", "监考教师2", "监考教师3"};
    } else {
        headers = {"课程", "教学班名称", "班级组成", "任课教师", "考试时间",
                   "考试教室", "考场人数", "监考教师1", "监考教师2", "监考教师3"};
    }

    m_table->setColumnCount(headers.size());
    m_table->setHorizontalHeaderLabels(headers);
    m_table->setRowCount(m_displayIndices.size());

    for (int row = 0; row < m_displayIndices.size(); ++row) {
        const int index = m_displayIndices.at(row);
        if (index < 0 || index >= m_exams.size()) {
            continue;
        }
        const ExamRecord& exam = m_exams.at(index);
        if (m_displayMode == DisplayMode::TeacherQuery) {
            setCell(row, 0, exam.course);
            setCell(row, 1, exam.rawTeacherField);
            setCell(row, 2, exam.rawExamTime);
            setCell(row, 3, exam.examRoom);
            setCell(row, 4, QString::number(exam.studentCount));
            setCell(row, 5, exam.instructorNames.contains(m_currentQueryTeacher) ? "任课教师监考" : "非任课教师监考");
        } else if (m_displayMode == DisplayMode::DateQuery) {
            setCell(row, 0, exam.course);
            setCell(row, 1, exam.rawTeacherField);
            setCell(row, 2, exam.rawExamTime);
            setCell(row, 3, exam.examRoom);
            setCell(row, 4, QString::number(exam.studentCount));
            setCell(row, 5, exam.invigilatorAt(0));
            setCell(row, 6, exam.invigilatorAt(1));
            setCell(row, 7, exam.invigilatorAt(2));
        } else {
            setCell(row, 0, exam.course);
            setCell(row, 1, exam.teachingClassName);
            setCell(row, 2, exam.classComposition);
            setCell(row, 3, exam.rawTeacherField);
            setCell(row, 4, exam.rawExamTime);
            setCell(row, 5, exam.examRoom);
            setCell(row, 6, QString::number(exam.studentCount));
            setCell(row, 7, exam.invigilatorAt(0));
            setCell(row, 8, exam.invigilatorAt(1));
            setCell(row, 9, exam.invigilatorAt(2));
        }
    }

    m_table->resizeColumnsToContents();
    m_table->horizontalHeader()->setStretchLastSection(true);
}

void MainWindow::setCell(int row, int column, const QString& text)
{
    QTableWidgetItem* item = new QTableWidgetItem(text);
    item->setToolTip(text);
    m_table->setItem(row, column, item);
}

int MainWindow::selectedExamIndex() const
{
    if (!m_table->selectionModel()) {
        return -1;
    }
    const QModelIndexList selectedRows = m_table->selectionModel()->selectedRows();
    if (selectedRows.isEmpty()) {
        return -1;
    }
    const int displayRow = selectedRows.first().row();
    if (displayRow < 0 || displayRow >= m_displayIndices.size()) {
        return -1;
    }
    return m_displayIndices.at(displayRow);
}

void MainWindow::loadSelectedRowIntoForm()
{
    const int index = selectedExamIndex();
    if (index < 0 || index >= m_exams.size()) {
        return;
    }

    const ExamRecord& exam = m_exams.at(index);
    m_courseEdit->setText(exam.course);
    m_instructorEdit->setText(exam.rawTeacherField);
    m_timeEdit->setText(exam.rawExamTime);
    m_roomEdit->setText(exam.examRoom);
    m_studentCountEdit->setText(QString::number(exam.studentCount));
    m_classNameEdit->setText(exam.teachingClassName);
    m_classCompositionEdit->setText(exam.classComposition);
    m_invigilator1Edit->setText(exam.invigilatorAt(0));
    m_invigilator2Edit->setText(exam.invigilatorAt(1));
    m_invigilator3Edit->setText(exam.invigilatorAt(2));
}

void MainWindow::clearInputFields()
{
    const QList<QLineEdit*> edits{m_courseEdit, m_instructorEdit, m_timeEdit, m_roomEdit,
                                  m_studentCountEdit, m_classNameEdit, m_classCompositionEdit,
                                  m_invigilator1Edit, m_invigilator2Edit, m_invigilator3Edit};
    for (QLineEdit* edit : edits) {
        edit->clear();
    }
    addLog("输入区已清空。");
}

void MainWindow::updateStatisticsChart()
{
    if (!m_chartWidget) {
        return;
    }
    if (!m_scheduleGenerated || m_exams.isEmpty()) {
        m_chartWidget->clearData();
        return;
    }
    m_chartWidget->setStatistics(generateStatistics(m_exams, m_teachers));
}
