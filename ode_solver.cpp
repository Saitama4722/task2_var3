#include "ode_solver.h"

#include <cmath>
#include <algorithm>

// Правая часть уравнения: y' = x^2 - y^2
double odeRightHandSide(double x, double y)
{
    return x * x - y * y;
}

// Интегрирование на отрезке [x0, xEnd] модифицированным методом Эйлера
// с фиксированным шагом h
SolutionPoints integrateWithStep(const OdeFunction& f,
                                 double x0,
                                 double y0,
                                 double xEnd,
                                 double h)
{
    SolutionPoints points;
    if (h <= 0.0) {
        return points;
    }

    // Жёсткая защита по числу точек и по росту значения.
    // Для задач такого типа (стабильное ОДУ 2-го порядка точности) больше
    // нескольких сотен точек никогда не нужно.
    const size_t maxPoints       = 500;
    const double divergenceLimit = 50.0;     // |y| > этого считаем уходом в бесконечность

    double x = x0;
    double y = y0;
    points.emplace_back(x, y);

    while (x < xEnd - 1e-15) {
        double step = h;
        if (x + step > xEnd) {
            step = xEnd - x;
        }

        // Предиктор: явный метод Эйлера
        double k1 = f(x, y);
        double yPredicted = y + step * k1;

        // Корректор: усреднение наклонов
        double k2 = f(x + step, yPredicted);
        double yNext = y + (step / 2.0) * (k1 + k2);

        // Защита от расходимости: НЕ добавляем точку, которая ушла за порог
        if (!std::isfinite(yNext) || std::fabs(yNext) > divergenceLimit) {
            break;
        }

        x = x + step;
        y = yNext;
        points.emplace_back(x, y);

        if (points.size() > maxPoints) {
            break;
        }
    }

    return points;
}

// Сравнение двух решений в общих узлах: вычисление максимального отклонения.
// pointsCoarse получено с шагом h, pointsFine - с шагом h/2,
// поэтому каждой точке грубой сетки соответствует точка с чётным индексом
// в мелкой сетке.
static double maxDifference(const SolutionPoints& pointsCoarse,
                            const SolutionPoints& pointsFine)
{
    double maxDiff = 0.0;
    for (size_t i = 0; i < pointsCoarse.size(); ++i) {
        size_t j = i * 2;
        if (j >= pointsFine.size()) {
            break;
        }
        double diff = std::fabs(pointsCoarse[i].second - pointsFine[j].second);
        if (diff > maxDiff) {
            maxDiff = diff;
        }
    }
    return maxDiff;
}

SolutionPoints solveModifiedEuler(const OdeFunction& f,
                                  double x0,
                                  double y0,
                                  double xEnd,
                                  double epsilon,
                                  double initialH)
{
    // Защита от некорректных входных данных
    if (xEnd <= x0 || epsilon <= 0.0 || initialH <= 0.0) {
        return SolutionPoints{};
    }

    double h = initialH;
    // Жёсткие пределы: минимальный шаг и максимум итераций
    const double minStep = 1e-6;
    const int maxIterations = 12;

    SolutionPoints coarse = integrateWithStep(f, x0, y0, xEnd, h);
    SolutionPoints fine   = integrateWithStep(f, x0, y0, xEnd, h / 2.0);

    int iteration = 0;
    while (iteration < maxIterations) {
        double err = maxDifference(coarse, fine);
        if (std::isfinite(err) && err <= epsilon) {
            break;
        }
        if (!std::isfinite(err)) {
            break;
        }
        if (h / 2.0 < minStep) {
            break;
        }
        h = h / 2.0;
        coarse = fine;
        fine = integrateWithStep(f, x0, y0, xEnd, h / 2.0);
        ++iteration;
    }

    return fine;
}
