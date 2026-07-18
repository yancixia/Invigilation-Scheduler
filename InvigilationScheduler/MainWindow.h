#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "ExamRecord.h"
#include "Teacher.h"

#include <QMainWindow>
#include <QString>
#include <QVector>

class BarChartWidget;
class QCloseEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QTextEdit;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void importTeachers();
    void importExams();
    void importExportedSchedule();
    void filterDepartment();
    void generateSchedule();
    void clearSavedSchedule();
    void exportSchedule();
    void generateStatisticsFile();
    void sendEmailNotifications();
    void sendWeComNotifications();
    void addRecord();
    void batchImportRecords();
    void updateSelectedRecord();
    void deleteSelectedRecord();
    void queryTeacher();
    void queryDate();
    void exportQueryResult();
    void showAllRecords();
    void loadSelectedRowIntoForm();

private:
    enum class DisplayMode
    {
        AllRecords,
        TeacherQuery,
        DateQuery
    };

    void buildUi();
    void addLog(const QString& message);
    void showError(const QString& title, const QString& message);
    void showInfo(const QString& message);
    bool confirmOverwrite(const QString& dataName);
    bool confirmAction(const QString& title, const QString& message);

    void refreshTable();
    void setCell(int row, int column, const QString& text);
    void resetDisplayToAll();
    int selectedExamIndex() const;

    bool applyInputsToRecord(ExamRecord& record, QStringList& errors, bool includeInvigilators) const;
    QStringList collectInvigilatorInputs() const;
    bool examRecordExists(const ExamRecord& record, int ignoredIndex = -1) const;
    bool hasSevereValidationIssues(const QStringList& messages) const;
    bool ensureReadyForSchedule();
    void rescheduleAndRefresh(const QString& reason);
    void clearInputFields();
    void updateStatisticsChart();
    void loadSavedSchedule();
    bool saveCurrentScheduleSilently(QString* errorMessage = nullptr) const;
    void clearArrangementData();
    QVector<int> teacherQueryIndices(const QString& teacherName) const;
    QVector<int> dateQueryIndices(const QString& date) const;

    QPushButton* m_importTeacherButton = nullptr;
    QPushButton* m_importExamButton = nullptr;
    QPushButton* m_importScheduleButton = nullptr;
    QPushButton* m_filterButton = nullptr;
    QPushButton* m_scheduleButton = nullptr;
    QPushButton* m_clearSavedScheduleButton = nullptr;
    QPushButton* m_exportButton = nullptr;
    QPushButton* m_statisticsButton = nullptr;
    QPushButton* m_sendEmailButton = nullptr;
    QPushButton* m_sendWeComButton = nullptr;

    QLabel* m_teacherPathLabel = nullptr;
    QLabel* m_examPathLabel = nullptr;
    QLabel* m_importedSchedulePathLabel = nullptr;
    QTableWidget* m_table = nullptr;
    QTextEdit* m_logEdit = nullptr;
    BarChartWidget* m_chartWidget = nullptr;

    QLineEdit* m_courseEdit = nullptr;
    QLineEdit* m_instructorEdit = nullptr;
    QLineEdit* m_timeEdit = nullptr;
    QLineEdit* m_roomEdit = nullptr;
    QLineEdit* m_studentCountEdit = nullptr;
    QLineEdit* m_classNameEdit = nullptr;
    QLineEdit* m_classCompositionEdit = nullptr;
    QLineEdit* m_invigilator1Edit = nullptr;
    QLineEdit* m_invigilator2Edit = nullptr;
    QLineEdit* m_invigilator3Edit = nullptr;

    QLineEdit* m_teacherQueryEdit = nullptr;
    QLineEdit* m_dateQueryEdit = nullptr;

    QVector<Teacher> m_teachers;
    QVector<ExamRecord> m_rawExams;
    QVector<ExamRecord> m_exams;
    QVector<int> m_displayIndices;
    QVector<ExamRecord> m_currentQueryRecords;

    QString m_teacherFilePath;
    QString m_examFilePath;
    QString m_importedScheduleFilePath;
    QString m_currentQueryTeacher;
    QString m_currentQueryDate;
    DisplayMode m_displayMode = DisplayMode::AllRecords;
    bool m_filtered = false;
    bool m_scheduleGenerated = false;
};

#endif
