#pragma once

#include <QObject>
#include <QString>
#include <vector>
#include <utility>

// Воркер, исполняющий решение ОДУ в отдельном потоке.
// Запускается из MainWindow через moveToThread + сигнал start().
//
// Сигнал progressChanged(percent, mainMsg, detailMsg) передаёт ход вычислений
// в UI; сигнал finished(points, step) - финальный результат.
class SolverWorker : public QObject
{
    Q_OBJECT
public:
    explicit SolverWorker(QObject* parent = nullptr);
    ~SolverWorker() override = default;

    // Параметры задачи (фиксированные для текущего варианта)
    void setProblem(double x0, double y0, double xEnd);
    // Параметры численного метода
    void setNumerics(double epsilon, double initialH);

public slots:
    // Запуск вычислений. Должен вызываться через очередь сигналов
    // в рабочем потоке (Qt::QueuedConnection).
    void run();

signals:
    // Прогресс: percent в [0..100]
    void progressChanged(int percent, const QString& mainMsg, const QString& detailMsg);
    // Готовый результат
    void finished(const std::vector<std::pair<double, double>>& points, double usedStep);
    // Ошибка в процессе вычислений
    void errorOccurred(const QString& message);

private:
    double m_x0       = 0.0;
    double m_y0       = -1.0;
    double m_xEnd     = 2.5;
    double m_epsilon  = 1e-4;
    double m_initialH = 0.1;
};
