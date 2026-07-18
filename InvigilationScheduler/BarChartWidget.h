#ifndef BARCHARTWIDGET_H
#define BARCHARTWIDGET_H

#include "Statistics.h"

#include <QWidget>
#include <QVector>

class BarChartWidget : public QWidget
{
    Q_OBJECT

public:
    explicit BarChartWidget(QWidget* parent = nullptr);

    void setStatistics(const QVector<StatisticItem>& statistics);
    void clearData();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QVector<StatisticItem> m_statistics;
};

#endif
