#pragma once

#include <vector>
#include <utility>
#include <functional>

// Тип функции правой части ОДУ: f(x, y)
using OdeFunction = std::function<double(double, double)>;

// Тип результата: вектор пар (x, y)
using SolutionPoints = std::vector<std::pair<double, double>>;

// Функция правой части конкретного уравнения: y' = x^2 - y^2
double odeRightHandSide(double x, double y);

// Решение ОДУ модифицированным методом Эйлера (метод Хойна)
// с автоматическим выбором шага по правилу Рунге (деление шага пополам)
//
// Параметры:
//   f         - функция правой части f(x, y)
//   x0        - начальная точка интервала
//   y0        - начальное значение y(x0)
//   xEnd      - конец интервала
//   epsilon   - требуемая точность
//   initialH  - начальный шаг интегрирования
//
// Возвращает вектор точек решения (x, y).
SolutionPoints solveModifiedEuler(const OdeFunction& f,
                                  double x0,
                                  double y0,
                                  double xEnd,
                                  double epsilon,
                                  double initialH);

// Вычисление одного "прохода" модифицированным методом Эйлера
// с заданным шагом h. Используется как вспомогательная функция.
SolutionPoints integrateWithStep(const OdeFunction& f,
                                 double x0,
                                 double y0,
                                 double xEnd,
                                 double h);
