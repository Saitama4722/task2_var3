#pragma once

#include <QWidget>
#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

#include <vector>
#include <utility>

// Виджет для отображения графика решения ОДУ.
// Внутри использует QChartView из модуля QtCharts.
class ChartWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ChartWidget(QWidget* parent = nullptr);
    ~ChartWidget() override = default;

    // Отрисовать решение, переданное в виде вектора точек (x, y).
    void plotSolution(const std::vector<std::pair<double, double>>& points);

    // Очистить график
    void clearChart();

private slots:
    // Обработка наведения мыши на точку графика - показ всплывающей подсказки
    void onSeriesHovered(const QPointF& point, bool state);

private:
    QChart*       m_chart       = nullptr;
    QChartView*   m_chartView   = nullptr;
    QLineSeries*  m_series      = nullptr;
    QValueAxis*   m_axisX       = nullptr;
    QValueAxis*   m_axisY       = nullptr;

    // Настроить тёмную тему графика
    void applyDarkTheme();
};
