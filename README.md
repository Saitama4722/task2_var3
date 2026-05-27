# 🧮 ODE Solver — Modified Euler Method

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt](https://img.shields.io/badge/Qt-6.11.1-41CD52?logo=qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-Build-064F8C?logo=cmake&logoColor=white)
![Windows](https://img.shields.io/badge/Platform-Windows%2010%2F11-0078D6?logo=windows&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-yellow)

---

## 📖 Description

**ODE Solver — Modified Euler Method** is a professional desktop application for numerically solving an ordinary differential equation using the **Modified Euler method (Heun's method)** with **automatic step selection via Runge's rule**.

The application solves the Cauchy problem:

$$y' = x^2 - y^2, \quad x \in [0;\, 2.5], \quad y(0) = -1$$

with a target accuracy of **ε = 0.0001**.

The equation belongs to the class of **Riccati equations** and has a **singularity near x ≈ 1.09**, where the solution diverges to −∞. The solver automatically detects the singularity and stops integration safely.

---

## 🛠️ Technologies

| Component        | Version / Tool                                  |
|------------------|-------------------------------------------------|
| Language         | C++17                                           |
| GUI Framework    | Qt 6.11.1 (Qt Widgets, Qt Charts)               |
| Build system     | CMake                                           |
| IDE              | Visual Studio 2026 (MSVC) / MinGW               |
| Threading        | QThread (non-blocking computation)              |
| Platform         | Windows 10/11 x64                               |

---

## ✨ Features

- 🌑 **Dark-themed professional GUI** — modern, clean interface
- 🎯 **Automatic step size selection** using Runge's rule
- ⏱️ **Real-time progress bar** with phase descriptions and ETA
- 📈 **Interactive chart** with zoom and pan (Qt Charts)
- 📊 **Results table** with all computed (x, y) pairs
- 💾 **Save results to .txt** file via file dialog
- ⚠️ **Singularity detection** — stops integration when the solution diverges
- 🛡️ **Full input validation** — no crashes on any input

---

## 📂 Project Structure

| File                                   | Description                                              |
|----------------------------------------|----------------------------------------------------------|
| `main.cpp`                             | Application entry point                                  |
| `main_window.h` / `main_window.cpp`    | Main window, UI logic, signal/slot wiring                |
| `solver_worker.h` / `solver_worker.cpp`| ODE solver running in a background `QThread`             |
| `chart_widget.h` / `chart_widget.cpp`  | Chart rendering using Qt Charts                          |
| `ode_solver.h` / `ode_solver.cpp`      | Core math: `f(x, y)` and fixed-step integrator           |
| `CMakeLists.txt`                       | CMake build configuration                                |
| `build.bat`                            | MinGW build script                                       |

---

## 🚀 How to Run (Pre-built)

Simply launch the included executable from the project root:

```bat
ode_solver_app.exe
```

All required Qt DLLs are bundled alongside the executable — **no additional installation needed**.

---

## 🏗️ How to Build in Visual Studio 2026

1. Open **Visual Studio 2026**
2. **File → Open → Folder** — select the project folder
3. Visual Studio detects `CMakeLists.txt` automatically
4. Select configuration: **x64-Release**
5. **Build → Build All**

> ⚠️ **Requirements:** Qt 6.11.1 with MSVC 2022 64-bit installed at  
> `C:/Qt/6.11.1/msvc2022_64`

---

## 🔨 How to Build with MinGW

Run the provided batch script from the project root:

```bat
build.bat
```

> ⚠️ **Requirements:** Qt 6.11.1 MinGW installed at  
> `C:/Qt/6.11.1/mingw_64`

---

## 📐 Mathematical Background

### Modified Euler Method (Heun's Method)

The Modified Euler method is a **predictor–corrector scheme** of **second-order accuracy**:

**Predictor (Euler step):**

$$\tilde{y}_{n+1} = y_n + h \cdot f(x_n,\, y_n)$$

**Corrector (trapezoidal average):**

$$y_{n+1} = y_n + \frac{h}{2}\Big(f(x_n,\, y_n) + f(x_{n+1},\, \tilde{y}_{n+1})\Big)$$

### Runge's Rule (Automatic Step Selection)

To guarantee the required accuracy ε, the solver computes the solution with step `h` and step `h/2`, then estimates the local error:

$$R \approx \frac{|y_h - y_{h/2}|}{2^p - 1}, \quad p = 2$$

If `R > ε`, the step is halved and the calculation is repeated until the desired tolerance is reached.

### About the Equation

The equation $y' = x^2 - y^2$ is a **Riccati equation**. With the initial condition `y(0) = -1`, the solution has a **vertical asymptote near x ≈ 1.09**, where `y → −∞`. The solver detects this singularity and stops integration gracefully.

---

## 🖼️ Screenshots

*(screenshots will be added)*

---

## 📬 Contact

- 💬 Telegram: [@VadikQA](https://t.me/VadikQA)

---
---

# 🧮 Решатель ОДУ — Модифицированный метод Эйлера

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt](https://img.shields.io/badge/Qt-6.11.1-41CD52?logo=qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-Build-064F8C?logo=cmake&logoColor=white)
![Windows](https://img.shields.io/badge/Platform-Windows%2010%2F11-0078D6?logo=windows&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-yellow)

---

## 📖 Описание

**Решатель ОДУ — Модифицированный метод Эйлера** — это профессиональное настольное приложение для численного решения обыкновенного дифференциального уравнения с помощью **модифицированного метода Эйлера (метод Хойна)** и **автоматического выбора шага по правилу Рунге**.

Программа решает задачу Коши:

$$y' = x^2 - y^2, \quad x \in [0;\, 2.5], \quad y(0) = -1$$

с заданной точностью **ε = 0.0001**.

Это уравнение относится к классу **уравнений Риккати** и имеет **особенность вблизи x ≈ 1.09**, где решение уходит в −∞. Решатель автоматически обнаруживает особую точку и корректно останавливает вычисления.

---

## 🛠️ Технологии

| Компонент         | Версия / Инструмент                              |
|-------------------|--------------------------------------------------|
| Язык              | C++17                                            |
| GUI-фреймворк     | Qt 6.11.1 (Qt Widgets, Qt Charts)                |
| Система сборки    | CMake                                            |
| Среда разработки  | Visual Studio 2026 (MSVC) / MinGW                |
| Многопоточность   | QThread (вычисления без блокировки UI)           |
| Платформа         | Windows 10/11 x64                                |

---

## ✨ Возможности

- 🌑 **Тёмная профессиональная тема** интерфейса
- 🎯 **Автоматический выбор шага** по правилу Рунге
- ⏱️ **Прогресс-бар в реальном времени** с описанием фаз и оценкой времени
- 📈 **Интерактивный график** с зумом и панорамированием (Qt Charts)
- 📊 **Таблица результатов** со всеми вычисленными значениями (x, y)
- 💾 **Сохранение результатов в .txt** через диалог выбора файла
- ⚠️ **Обнаружение особенности** — остановка при расходимости решения
- 🛡️ **Полная валидация ввода** — программа не падает ни при каком вводе

---

## 📂 Структура проекта

| Файл                                    | Описание                                                |
|-----------------------------------------|---------------------------------------------------------|
| `main.cpp`                              | Точка входа в приложение                                |
| `main_window.h` / `main_window.cpp`     | Главное окно, логика интерфейса, сигналы и слоты        |
| `solver_worker.h` / `solver_worker.cpp` | Решатель ОДУ, работающий в фоновом `QThread`            |
| `chart_widget.h` / `chart_widget.cpp`   | Отрисовка графика средствами Qt Charts                  |
| `ode_solver.h` / `ode_solver.cpp`       | Ядро математики: функция `f(x, y)` и интегратор         |
| `CMakeLists.txt`                        | Конфигурация сборки CMake                               |
| `build.bat`                             | Скрипт сборки под MinGW                                 |

---

## 🚀 Как запустить (готовая сборка)

Просто запустите готовый исполняемый файл из корня проекта:

```bat
ode_solver_app.exe
```

Все необходимые DLL библиотеки Qt уже включены рядом с .exe — **дополнительная установка не требуется**.

---

## 🏗️ Сборка в Visual Studio 2026

1. Откройте **Visual Studio 2026**
2. **Файл → Открыть → Папка** — выберите папку проекта
3. Visual Studio автоматически обнаружит `CMakeLists.txt`
4. Выберите конфигурацию: **x64-Release**
5. **Сборка → Собрать всё**

> ⚠️ **Требования:** установленный Qt 6.11.1 с MSVC 2022 64-bit по пути  
> `C:/Qt/6.11.1/msvc2022_64`

---

## 🔨 Сборка с MinGW

Запустите batch-скрипт из корня проекта:

```bat
build.bat
```

> ⚠️ **Требования:** установленный Qt 6.11.1 MinGW по пути  
> `C:/Qt/6.11.1/mingw_64`

---

## 📐 Математическая основа

### Модифицированный метод Эйлера (метод Хойна)

Модифицированный метод Эйлера — это схема **«предиктор–корректор»** **второго порядка точности**:

**Предиктор (шаг Эйлера):**

$$\tilde{y}_{n+1} = y_n + h \cdot f(x_n,\, y_n)$$

**Корректор (усреднение по правилу трапеций):**

$$y_{n+1} = y_n + \frac{h}{2}\Big(f(x_n,\, y_n) + f(x_{n+1},\, \tilde{y}_{n+1})\Big)$$

### Правило Рунге (автоматический выбор шага)

Чтобы гарантировать заданную точность ε, решатель вычисляет решение с шагом `h` и `h/2`, затем оценивает локальную погрешность:

$$R \approx \frac{|y_h - y_{h/2}|}{2^p - 1}, \quad p = 2$$

Если `R > ε`, шаг делится пополам и вычисление повторяется до достижения требуемой точности.

### О самом уравнении

Уравнение $y' = x^2 - y^2$ — это **уравнение Риккати**. При начальном условии `y(0) = -1` решение имеет **вертикальную асимптоту при x ≈ 1.09**, где `y → −∞`. Решатель обнаруживает эту особенность и корректно завершает вычисления.

---

## 🖼️ Скриншоты

*(скриншоты будут добавлены)*

---

## 📬 Контакты

- 💬 Telegram: [@VadikQA](https://t.me/VadikQA)
