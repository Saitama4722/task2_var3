#include "solver_worker.h"
#include "ode_solver.h"

#include <QThread>
#include <QString>
#include <cmath>
#include <algorithm>

SolverWorker::SolverWorker(QObject* parent)
    : QObject(parent)
{
}

void SolverWorker::setProblem(double x0, double y0, double xEnd)
{
    m_x0 = x0;
    m_y0 = y0;
    m_xEnd = xEnd;
}

void SolverWorker::setNumerics(double epsilon, double initialH)
{
    m_epsilon = epsilon;
    m_initialH = initialH;
}

// Маленькая пауза для того, чтобы UI успевал отрисовать промежуточные фазы
// (даже на очень быстрых задачах пользователь видит прогресс).
static void uiTick(int ms)
{
    // Небольшая пауза, чтобы UI успевал отрисовать промежуточные фазы.
    // Ограничиваем сверху, чтобы не растягивать общее время.
    if (ms > 80) ms = 80;
    QThread::msleep(ms);
}

// Вспомогательная функция для отображения числа с фиксированной точностью
static QString fmt(double v, int precision = 6)
{
    return QString::number(v, 'f', precision);
}

// Интегрирование с заданным шагом и отправкой прогресса.
// percentFrom..percentTo - диапазон процентов, который занимает этот проход.
static SolutionPoints integrateWithProgress(SolverWorker* worker,
                                            const OdeFunction& f,
                                            double x0, double y0, double xEnd,
                                            double h,
                                            int percentFrom, int percentTo,
                                            const QString& mainMsg)
{
    SolutionPoints points;
    if (h <= 0.0) {
        return points;
    }

    double x = x0;
    double y = y0;
    points.emplace_back(x, y);

    const double range = xEnd - x0;
    int lastReported = -1;

    const double divergenceLimit = 50.0;
    const size_t maxPoints       = 500;

    while (x < xEnd - 1e-15) {
        double step = h;
        if (x + step > xEnd) {
            step = xEnd - x;
        }
        double k1 = f(x, y);
        double yPredicted = y + step * k1;
        double k2 = f(x + step, yPredicted);
        double yNext = y + (step / 2.0) * (k1 + k2);

        // Тот же предел расходимости, что и в integrateWithStep:
        // не добавляем точку, ушедшую за порог.
        if (!std::isfinite(yNext) || std::fabs(yNext) > divergenceLimit) {
            break;
        }

        x = x + step;
        y = yNext;
        points.emplace_back(x, y);

        if (points.size() >= maxPoints) {
            break;
        }

        // Отправляем прогресс не чаще, чем меняется целочисленный процент
        double frac = (x - x0) / range;
        int percent = percentFrom + static_cast<int>(frac * (percentTo - percentFrom));
        if (percent != lastReported) {
            lastReported = percent;
            QString detail = QString("Шаг h = %1, текущая точка x = %2")
                                 .arg(fmt(h, 6))
                                 .arg(fmt(x, 4));
            emit worker->progressChanged(percent, mainMsg, detail);
        }
    }
    return points;
}

// Вычисление максимального отклонения двух решений в общих узлах
static double maxDifference(const SolutionPoints& coarse, const SolutionPoints& fine)
{
    double maxDiff = 0.0;
    for (size_t i = 0; i < coarse.size(); ++i) {
        size_t j = i * 2;
        if (j >= fine.size()) {
            break;
        }
        double diff = std::fabs(coarse[i].second - fine[j].second);
        if (diff > maxDiff) {
            maxDiff = diff;
        }
    }
    return maxDiff;
}

void SolverWorker::run()
{
    try {
        // ===== Фаза 1: Подготовка (0..10) =====
        emit progressChanged(0,
                             "Подготовка к вычислениям...",
                             "Проверка параметров задачи и начальных условий");
        uiTick(120);

        if (m_xEnd <= m_x0 || m_epsilon <= 0.0 || m_initialH <= 0.0) {
            emit errorOccurred("Некорректные параметры задачи");
            return;
        }
        emit progressChanged(10,
                             "Подготовка к вычислениям...",
                             QString("Интервал [%1; %2], ε = %3, h₀ = %4")
                                 .arg(fmt(m_x0, 2))
                                 .arg(fmt(m_xEnd, 2))
                                 .arg(QString::number(m_epsilon, 'g', 4))
                                 .arg(fmt(m_initialH, 4)));
        uiTick(120);

        // ===== Фаза 2: Начальное приближение (10..30) =====
        double h = m_initialH;
        SolutionPoints coarse = integrateWithProgress(this, &odeRightHandSide,
                                                      m_x0, m_y0, m_xEnd, h,
                                                      10, 30,
                                                      "Вычисляем начальное приближение...");

        // ===== Фаза 3: Уточнение шага по правилу Рунге (30..60) =====
        emit progressChanged(30,
                             "Уточняем решение...",
                             QString("Проверка точности (требуется ε = %1)")
                                 .arg(QString::number(m_epsilon, 'g', 4)));
        uiTick(100);

        SolutionPoints fine = integrateWithStep(&odeRightHandSide,
                                                m_x0, m_y0, m_xEnd, h / 2.0);

        // Жёсткие ограничения: не допускаем "уход" шага в ноль и бесконечный цикл.
        // Для метода Хойна (2-го порядка) на гладкой задаче 3-4 уполовинивания
        // более чем достаточно; больше - явный признак того, что либо точность
        // нереалистична, либо решение расходится.
        const int    maxIter   = 3;         // не более 3 уполовиниваний: 0.1 -> 0.05 -> 0.025 -> 0.0125
        const double minStep   = 0.01;      // h не уменьшаем ниже 0.01
        const size_t maxPoints = 1000;      // защита от роста памяти

        int    iter         = 0;
        double currentError = maxDifference(coarse, fine);

        // Если уже на самом первом приближении мелкая сетка не дошла до конца
        // интервала - значит, решение имеет особенность. Дальнейшее уполовинивание
        // шага бессмысленно: ошибка возле сингулярности всегда будет огромной,
        // а число точек будет расти вдвое за каждую итерацию.
        auto isTruncatedEarly = [&](const SolutionPoints& p) {
            if (p.empty()) return true;
            return p.back().first < m_xEnd - 1e-6;
        };
        bool singularityDetected = isTruncatedEarly(coarse) || isTruncatedEarly(fine);

        while (iter < maxIter && !singularityDetected) {
            // Сходимость достигнута
            if (std::isfinite(currentError) && currentError <= m_epsilon) {
                break;
            }
            // Защита от NaN/inf - дальше делить шаг бессмысленно
            if (!std::isfinite(currentError)) {
                emit progressChanged(60, "Уточняем решение...",
                                     "Внимание: численная погрешность стала нечисловой; останавливаемся");
                break;
            }
            // Достигнут минимальный шаг - дальше не уменьшаем
            if (h / 2.0 < minStep) {
                emit progressChanged(60, "Уточняем решение...",
                                     QString("Достигнут минимальный шаг h = %1; останавливаемся")
                                         .arg(fmt(minStep, 8)));
                break;
            }
            // Защита по числу точек
            if (fine.size() > maxPoints) {
                emit progressChanged(60, "Уточняем решение...",
                                     "Достигнут лимит количества точек; останавливаемся");
                break;
            }

            ++iter;
            h = h / 2.0;
            coarse = fine;
            fine = integrateWithStep(&odeRightHandSide,
                                     m_x0, m_y0, m_xEnd, h / 2.0);
            currentError = maxDifference(coarse, fine);

            // Прогресс внутри фазы 3: от 30 до 60
            int p = 30 + std::min(28, iter * 3);
            QString errStr = std::isfinite(currentError)
                                 ? QString::number(currentError, 'g', 4)
                                 : QString("inf");
            QString detail = QString("Итерация %1: шаг h = %2, погрешность %3 (нужно ≤ %4)")
                                 .arg(iter)
                                 .arg(fmt(h, 6))
                                 .arg(errStr)
                                 .arg(QString::number(m_epsilon, 'g', 4));
            emit progressChanged(p, "Уточняем решение...", detail);
            uiTick(60);
        }

        // Принудительно ограничиваем итоговый h снизу
        double finalH = h / 2.0;
        if (finalH < minStep) {
            finalH = minStep;
        }
        if (singularityDetected) {
            // При расходимости берём шаг сразу после первого уполовинивания
            finalH = m_initialH / 2.0;
            emit progressChanged(58, "Уточняем решение...",
                                 QString("Обнаружена особенность решения - "
                                         "уполовинивание шага прервано, h = %1")
                                     .arg(fmt(finalH, 4)));
        }

        emit progressChanged(60,
                             "Уточняем решение...",
                             QString("Итоговый шаг h = %1 (итераций уполовинивания: %2)")
                                 .arg(fmt(finalH, 6))
                                 .arg(iter));
        uiTick(120);

        // ===== Фаза 4: Финальный проход (60..85) =====
        SolutionPoints finalPoints = integrateWithProgress(this, &odeRightHandSide,
                                                           m_x0, m_y0, m_xEnd, finalH,
                                                           60, 85,
                                                           "Финальный проход с оптимальным шагом...");

        // Обрезаем хвост, начиная с первой точки, где y = inf/nan
        // ИЛИ |y| > 1000 - это сингулярность решения (например,
        // для y'=x^2-y^2 при y(0)=-1 решение уходит в -inf около x ≈ 1.05).
        const double divergenceLimit = 50.0;
        size_t cutoff = finalPoints.size();
        for (size_t i = 0; i < finalPoints.size(); ++i) {
            double xi = finalPoints[i].first;
            double yi = finalPoints[i].second;
            if (!std::isfinite(xi) || !std::isfinite(yi)
                || std::fabs(yi) > divergenceLimit) {
                cutoff = i;
                break;
            }
        }
        if (cutoff < finalPoints.size()) {
            finalPoints.resize(cutoff);
            emit progressChanged(85,
                                 "Финальный проход с оптимальным шагом...",
                                 QString("Обнаружена расходимость, сохранено %1 конечных точек")
                                     .arg(finalPoints.size()));
        } else {
            emit progressChanged(85,
                                 "Финальный проход с оптимальным шагом...",
                                 QString("Вычислено %1 точек").arg(finalPoints.size()));
        }
        uiTick(100);

        // ===== Фаза 5: Подготовка табличных данных (85..95) =====
        emit progressChanged(85,
                             "Строим таблицу значений...",
                             QString("Обработано %1 точек").arg(finalPoints.size()));
        uiTick(120);
        emit progressChanged(95,
                             "Строим таблицу значений...",
                             QString("Готово к отображению %1 строк").arg(finalPoints.size()));
        uiTick(120);

        // ===== Фаза 6: Готовим график (95..100) =====
        emit progressChanged(96,
                             "Готовим график...",
                             QString("Отрисовка %1 точек на графике").arg(finalPoints.size()));
        uiTick(120);
        emit progressChanged(100,
                             "Готовим график...",
                             QString("Отрисовка %1 точек на графике").arg(finalPoints.size()));

        double usedStep = finalH;
        emit finished(finalPoints, usedStep);
    }
    catch (const std::exception& ex) {
        emit errorOccurred(QString::fromUtf8(ex.what()));
    }
    catch (...) {
        emit errorOccurred("Неизвестная ошибка при расчёте");
    }
}
