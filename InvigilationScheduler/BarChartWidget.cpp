#include "BarChartWidget.h"

#include <QPainter>
#include <QPaintEvent>

#include <algorithm>

BarChartWidget::BarChartWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumHeight(240);
    setMinimumWidth(640);
}

void BarChartWidget::setStatistics(const QVector<StatisticItem>& statistics)
{
    m_statistics.clear();
    for (const StatisticItem& item : statistics) {
        if (item.teacherName != "合计") {
            m_statistics.append(item);
        }
    }
    setMinimumWidth(std::max(640, static_cast<int>(m_statistics.size()) * 58 + 120));
    update();
}

void BarChartWidget::clearData()
{
    m_statistics.clear();
    setMinimumWidth(640);
    update();
}

void BarChartWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor("#ffffff"));

    const QRect chartRect = rect().adjusted(55, 20, -25, -55);
    painter.setPen(QColor("#444444"));
    painter.drawText(rect().adjusted(10, 8, -10, -10),
                     Qt::AlignTop | Qt::AlignHCenter,
                     "教师监考课程数量柱状图");

    if (m_statistics.isEmpty()) {
        painter.setPen(QColor("#777777"));
        painter.drawText(chartRect, Qt::AlignCenter, "生成监考安排后显示统计图");
        return;
    }

    int maxCount = 1;
    for (const StatisticItem& item : m_statistics) {
        maxCount = std::max(maxCount, item.totalInvigilationCount);
    }

    painter.setPen(QPen(QColor("#666666"), 1));
    painter.drawLine(chartRect.bottomLeft(), chartRect.bottomRight());
    painter.drawLine(chartRect.bottomLeft(), chartRect.topLeft());

    painter.setPen(QColor("#555555"));
    painter.drawText(QRect(5, chartRect.top(), 45, 20), Qt::AlignRight | Qt::AlignVCenter, QString::number(maxCount));
    painter.drawText(QRect(5, chartRect.bottom() - 10, 45, 20), Qt::AlignRight | Qt::AlignVCenter, "0");

    const int count = m_statistics.size();
    const int slotWidth = std::max(48, chartRect.width() / std::max(1, count));
    const int barWidth = std::min(32, slotWidth - 14);
    const int usableHeight = chartRect.height() - 8;
    const QFontMetrics metrics(font());

    for (int i = 0; i < count; ++i) {
        const StatisticItem& item = m_statistics.at(i);
        const int slotX = chartRect.left() + i * slotWidth;
        const int barHeight = qRound(static_cast<double>(item.totalInvigilationCount) / maxCount * usableHeight);
        const int barX = slotX + (slotWidth - barWidth) / 2;
        const int barY = chartRect.bottom() - barHeight;

        QColor barColor("#4f8fef");
        painter.setPen(Qt::NoPen);
        painter.setBrush(barColor);
        painter.drawRoundedRect(QRect(barX, barY, barWidth, barHeight), 3, 3);

        painter.setPen(QColor("#222222"));
        painter.drawText(QRect(slotX, barY - 20, slotWidth, 18),
                         Qt::AlignCenter,
                         QString::number(item.totalInvigilationCount));

        const QString label = metrics.elidedText(item.teacherName, Qt::ElideRight, slotWidth - 4);
        painter.drawText(QRect(slotX, chartRect.bottom() + 6, slotWidth, 36),
                         Qt::AlignTop | Qt::AlignHCenter,
                         label);
    }
}
