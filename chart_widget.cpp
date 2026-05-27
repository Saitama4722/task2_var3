#include "chart_widget.h"

#include <QVBoxLayout>
#include <QToolTip>
#include <QPen>
#include <QBrush>
#include <QColor>
#include <QFont>
#include <QPainter>
#include <QtCharts/QChartView>

#include <algorithm>
#include <limits>
#include <cmath>

ChartWidget::ChartWidget(QWidget* parent)
    : QWidget(parent)
{
    // Создаём диаграмму и серию
    m_chart  = new QChart();
    m_series = new QLineSeries();
    m_series->setName("y(x)");

    m_chart->addSeries(m_series);
    m_chart->setTitle("y' = x² - y², y(0) = -1");

    // Оси
    m_axisX = new QValueAxis();
    m_axisY = new QValueAxis();
    m_axisX->setTitleText("x");
    m_axisY->setTitleText("y(x)");
    m_axisX->setLabelFormat("%.2f");
    m_axisY->setLabelFormat("%.3f");

    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    m_chart->addAxis(m_axisY, Qt::AlignLeft);
    m_series->attachAxis(m_axisX);
    m_series->attachAxis(m_axisY);

    // Виджет для отображения диаграммы
    m_chartView = new QChartView(m_chart, this);
    m_chartView->setRenderHint(QPainter::Antialiasing, true);
    m_chartView->setRubberBand(QChartView::RectangleRubberBand);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_chartView);
    setLayout(layout);

    // Подключаем подсказки при наведении
    connect(m_series, &QLineSeries::hovered, this, &ChartWidget::onSeriesHovered);

    applyDarkTheme();
}

void ChartWidget::applyDarkTheme()
{
    // Цветовая палитра тёмной темы
    QColor backgroundColor("#1e1e2e");
    QColor panelColor("#2a2a3e");
    QColor accentColor("#7c3aed");
    QColor textColor("#e2e8f0");
    QColor gridColor("#3a3a5e");

    m_chart->setBackgroundBrush(QBrush(backgroundColor));
    m_chart->setPlotAreaBackgroundBrush(QBrush(panelColor));
    m_chart->setPlotAreaBackgroundVisible(true);

    // Заголовок
    QFont titleFont;
    titleFont.setPointSize(12);
    titleFont.setBold(true);
    m_chart->setTitleFont(titleFont);
    m_chart->setTitleBrush(QBrush(textColor));

    // Легенда
    m_chart->legend()->setLabelColor(textColor);
    m_chart->legend()->setVisible(true);
    m_chart->legend()->setAlignment(Qt::AlignBottom);

    // Линия графика
    QPen pen(accentColor);
    pen.setWidth(2);
    m_series->setPen(pen);

    // Настройка осей
    auto styleAxis = [&](QValueAxis* axis) {
        axis->setLabelsColor(textColor);
        axis->setTitleBrush(QBrush(textColor));
        axis->setGridLineColor(gridColor);
        QPen axisPen(textColor);
        axisPen.setWidth(1);
        axis->setLinePen(axisPen);
        QFont f;
        f.setPointSize(9);
        axis->setLabelsFont(f);
        QFont tf;
        tf.setPointSize(10);
        tf.setBold(true);
        axis->setTitleFont(tf);
    };
    styleAxis(m_axisX);
    styleAxis(m_axisY);

    // Цвет фона самого виджета QChartView
    m_chartView->setBackgroundBrush(QBrush(backgroundColor));
    m_chartView->setStyleSheet("background-color: #1e1e2e; border: none;");
}

void ChartWidget::plotSolution(const std::vector<std::pair<double, double>>& points)
{
    m_series->clear();

    if (points.empty()) {
        return;
    }

    double xMin = std::numeric_limits<double>::max();
    double xMax = std::numeric_limits<double>::lowest();
    double yMin = std::numeric_limits<double>::max();
    double yMax = std::numeric_limits<double>::lowest();

    // QtCharts отказывается рисовать серию, если в ней есть NaN/inf,
    // а одна "огромная" точка (например, 1e15) ломает масштаб оси.
    // Поэтому отбрасываем нечисловые и заведомо разошедшиеся значения.
    const double yAbsLimit = 1e6;
    int validCount = 0;
    for (const auto& p : points) {
        if (!std::isfinite(p.first) || !std::isfinite(p.second)) {
            continue;
        }
        if (std::fabs(p.second) > yAbsLimit) {
            continue;
        }
        m_series->append(p.first, p.second);
        xMin = std::min(xMin, p.first);
        xMax = std::max(xMax, p.first);
        yMin = std::min(yMin, p.second);
        yMax = std::max(yMax, p.second);
        ++validCount;
    }

    if (validCount == 0) {
        return;
    }

    // Авто-подбор диапазона осей с 10% запасом по y
    double yRange = yMax - yMin;
    if (yRange < 1e-12) {
        yRange = std::max(1.0, std::fabs(yMin));
    }
    double yPadding = yRange * 0.1;
    if (xMax - xMin < 1e-12) {
        xMax = xMin + 1.0;
    }

    m_axisX->setRange(xMin, xMax);
    m_axisY->setRange(yMin - yPadding, yMax + yPadding);
}

void ChartWidget::clearChart()
{
    m_series->clear();
}

void ChartWidget::onSeriesHovered(const QPointF& point, bool state)
{
    if (state) {
        QString text = QString("x = %1\ny = %2")
                           .arg(point.x(), 0, 'f', 4)
                           .arg(point.y(), 0, 'f', 6);
        QToolTip::showText(QCursor::pos(), text);
    } else {
        QToolTip::hideText();
    }
}
