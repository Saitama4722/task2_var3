#include "main_window.h"
#include "ode_solver.h"
#include "solver_worker.h"

#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QFrame>
#include <QDoubleValidator>
#include <QLocale>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QHeaderView>
#include <QFont>
#include <QScrollArea>
#include <QDateTime>
#include <QApplication>
#include <QStringConverter>
#include <QGraphicsDropShadowEffect>
#include <QEasingCurve>
#include <QMetaType>

#include <algorithm>
#include <limits>
#include <cmath>

// Регистрируем тип, который мы передаём по сигналу между потоками.
// Заворачиваем в typedef, потому что запятая в шаблоне ломает макрос.
using SolutionPointsType = std::vector<std::pair<double, double>>;
Q_DECLARE_METATYPE(SolutionPointsType)

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Решение ОДУ - Модифицированный метод Эйлера");
    setMinimumSize(1200, 800);

    qRegisterMetaType<std::vector<std::pair<double, double>>>("std::vector<std::pair<double,double>>");

    buildUi();
    applyStyles();

    // Таймер обновления оставшегося времени
    m_etaTimer = new QTimer(this);
    m_etaTimer->setInterval(500);
    connect(m_etaTimer, &QTimer::timeout, this, &MainWindow::updateEtaLabel);
}

MainWindow::~MainWindow()
{
    if (m_workerThread) {
        m_workerThread->quit();
        m_workerThread->wait();
    }
}

// Вспомогательная функция для создания заголовка секции
static QLabel* createSectionHeader(const QString& text)
{
    QLabel* label = new QLabel(text);
    label->setObjectName("sectionHeader");
    return label;
}

// Вспомогательная функция: создаёт строку с подписью и значением
static QWidget* createInfoRow(const QString& caption, const QString& value)
{
    QWidget* row = new QWidget();
    QVBoxLayout* lay = new QVBoxLayout(row);
    lay->setContentsMargins(0, 2, 0, 2);
    lay->setSpacing(2);

    QLabel* cap = new QLabel(caption);
    cap->setObjectName("captionLabel");

    QLabel* val = new QLabel(value);
    val->setObjectName("valueLabel");
    val->setWordWrap(true);

    lay->addWidget(cap);
    lay->addWidget(val);
    return row;
}

void MainWindow::buildUi()
{
    // Центральный виджет с горизонтальным разделением
    QWidget* central = new QWidget(this);
    QHBoxLayout* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(10, 10, 10, 10);
    rootLayout->setSpacing(10);

    // ===== ЛЕВАЯ ПАНЕЛЬ =====
    QFrame* leftPanel = new QFrame();
    leftPanel->setObjectName("leftPanel");
    leftPanel->setFixedWidth(320);

    QVBoxLayout* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(15, 15, 15, 15);
    leftLayout->setSpacing(10);

    // Параметры задачи
    leftLayout->addWidget(createSectionHeader("Параметры задачи"));
    leftLayout->addWidget(createInfoRow("Уравнение:", "y' = x² - y²"));
    leftLayout->addWidget(createInfoRow("Интервал:", "[0; 2.5]"));
    leftLayout->addWidget(createInfoRow("Начальное условие:", "y(0) = -1"));
    leftLayout->addWidget(createInfoRow("Метод:", "Модифицированный метод Эйлера"));

    // Разделитель
    QFrame* sep1 = new QFrame();
    sep1->setFrameShape(QFrame::HLine);
    sep1->setObjectName("separator");
    leftLayout->addWidget(sep1);

    // Настройки вычислений
    leftLayout->addWidget(createSectionHeader("Настройки вычислений"));

    QLabel* epsCaption = new QLabel("Точность ε:");
    epsCaption->setObjectName("captionLabel");
    leftLayout->addWidget(epsCaption);

    m_epsilonEdit = new QLineEdit("0.0001");
    {
        auto* v = new QDoubleValidator(1e-10, 0.1, 12, this);
        v->setNotation(QDoubleValidator::ScientificNotation);
        v->setLocale(QLocale::c());
        m_epsilonEdit->setValidator(v);
    }
    leftLayout->addWidget(m_epsilonEdit);

    QLabel* hCaption = new QLabel("Начальный шаг h:");
    hCaption->setObjectName("captionLabel");
    leftLayout->addWidget(hCaption);

    m_initialStepEdit = new QLineEdit("0.1");
    {
        auto* v = new QDoubleValidator(1e-6, 1.0, 8, this);
        v->setNotation(QDoubleValidator::StandardNotation);
        v->setLocale(QLocale::c());
        m_initialStepEdit->setValidator(v);
    }
    leftLayout->addWidget(m_initialStepEdit);

    // Кнопка "РЕШИТЬ"
    m_solveButton = new QPushButton("РЕШИТЬ");
    m_solveButton->setObjectName("primaryButton");
    m_solveButton->setMinimumHeight(45);
    leftLayout->addWidget(m_solveButton);
    connect(m_solveButton, &QPushButton::clicked, this, &MainWindow::onSolveClicked);

    // Разделитель
    QFrame* sep2 = new QFrame();
    sep2->setFrameShape(QFrame::HLine);
    sep2->setObjectName("separator");
    leftLayout->addWidget(sep2);

    // Прогресс-панель (по умолчанию скрыта)
    m_progressPanel = static_cast<QFrame*>(buildProgressPanel());
    m_progressPanel->setVisible(false);
    leftLayout->addWidget(m_progressPanel);

    // Результаты
    leftLayout->addWidget(createSectionHeader("Результаты"));

    m_stepLabel  = new QLabel("Шаг h: —");
    m_countLabel = new QLabel("Количество точек: —");
    m_maxYLabel  = new QLabel("Максимум y: —");
    m_minYLabel  = new QLabel("Минимум y: —");
    for (QLabel* l : {m_stepLabel, m_countLabel, m_maxYLabel, m_minYLabel}) {
        l->setObjectName("resultLabel");
        leftLayout->addWidget(l);
    }

    // Метка предупреждения о расходимости (скрыта по умолчанию)
    m_divergenceLabel = new QLabel();
    m_divergenceLabel->setObjectName("divergenceLabel");
    m_divergenceLabel->setWordWrap(true);
    m_divergenceLabel->setVisible(false);
    leftLayout->addWidget(m_divergenceLabel);

    // Кнопка сохранения
    m_saveButton = new QPushButton("Сохранить в файл");
    m_saveButton->setObjectName("secondaryButton");
    m_saveButton->setMinimumHeight(35);
    m_saveButton->setEnabled(false);
    leftLayout->addWidget(m_saveButton);
    connect(m_saveButton, &QPushButton::clicked, this, &MainWindow::onSaveClicked);

    leftLayout->addStretch(1);

    // Статус
    m_statusLabel = new QLabel("Готово к расчёту");
    m_statusLabel->setObjectName("statusLabel");
    m_statusLabel->setWordWrap(true);
    leftLayout->addWidget(m_statusLabel);

    // ===== ПРАВАЯ ПАНЕЛЬ =====
    QFrame* rightPanel = new QFrame();
    rightPanel->setObjectName("rightPanel");
    QVBoxLayout* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(10, 10, 10, 10);

    m_tabs = new QTabWidget();
    m_tabs->setObjectName("mainTabs");

    // Вкладка график
    m_chart = new ChartWidget();
    m_tabs->addTab(m_chart, "График");

    // Вкладка таблица
    m_table = new QTableWidget();
    m_table->setColumnCount(3);
    m_table->setHorizontalHeaderLabels({"№", "x", "y"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setAlternatingRowColors(true);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->verticalHeader()->setVisible(false);
    QFont mono("Consolas");
    mono.setStyleHint(QFont::Monospace);
    m_table->setFont(mono);
    m_tabs->addTab(m_table, "Таблица");

    rightLayout->addWidget(m_tabs);

    rootLayout->addWidget(leftPanel);
    rootLayout->addWidget(rightPanel, 1);

    setCentralWidget(central);
}

void MainWindow::applyStyles()
{
    const QString qss = R"(
        QMainWindow, QWidget {
            background-color: #1e1e2e;
            color: #e2e8f0;
            font-family: "Segoe UI", Arial, sans-serif;
            font-size: 10pt;
        }
        QFrame#leftPanel, QFrame#rightPanel {
            background-color: #2a2a3e;
            border-radius: 8px;
        }
        QLabel#sectionHeader {
            color: #a78bfa;
            font-size: 12pt;
            font-weight: bold;
            padding: 6px 0px 4px 0px;
            border-bottom: 1px solid #3a3a5e;
        }
        QLabel#captionLabel {
            color: #94a3b8;
            font-size: 9pt;
        }
        QLabel#valueLabel {
            color: #e2e8f0;
            font-size: 10pt;
            font-weight: 600;
            padding-bottom: 4px;
        }
        QLabel#resultLabel {
            color: #cbd5e1;
            font-size: 10pt;
            padding: 3px 5px;
            background-color: #1e1e2e;
            border-radius: 4px;
            margin: 1px 0px;
        }
        QLabel#statusLabel {
            color: #94a3b8;
            font-size: 9pt;
            font-style: italic;
            padding: 6px;
            background-color: #1e1e2e;
            border-radius: 4px;
        }
        QFrame#separator {
            color: #3a3a5e;
            background-color: #3a3a5e;
            max-height: 1px;
            margin: 8px 0px;
        }
        QLineEdit {
            background-color: #1e1e2e;
            border: 1px solid #3a3a5e;
            border-radius: 4px;
            padding: 6px 8px;
            color: #e2e8f0;
            font-size: 10pt;
            selection-background-color: #7c3aed;
        }
        QLineEdit:focus {
            border: 1px solid #7c3aed;
        }
        QPushButton#primaryButton {
            background-color: #7c3aed;
            color: white;
            border: none;
            border-radius: 6px;
            font-size: 12pt;
            font-weight: bold;
            padding: 8px;
        }
        QPushButton#primaryButton:hover {
            background-color: #8b5cf6;
        }
        QPushButton#primaryButton:pressed {
            background-color: #6d28d9;
        }
        QPushButton#secondaryButton {
            background-color: #3a3a5e;
            color: #e2e8f0;
            border: 1px solid #4a4a6e;
            border-radius: 6px;
            padding: 6px;
        }
        QPushButton#secondaryButton:hover {
            background-color: #4a4a6e;
        }
        QPushButton#secondaryButton:disabled {
            background-color: #2a2a3e;
            color: #64748b;
        }
        QTabWidget::pane {
            border: 1px solid #3a3a5e;
            border-radius: 4px;
            background-color: #1e1e2e;
        }
        QTabBar::tab {
            background-color: #2a2a3e;
            color: #94a3b8;
            padding: 8px 20px;
            border-top-left-radius: 4px;
            border-top-right-radius: 4px;
            margin-right: 2px;
        }
        QTabBar::tab:selected {
            background-color: #7c3aed;
            color: white;
        }
        QTabBar::tab:hover:!selected {
            background-color: #3a3a5e;
            color: #e2e8f0;
        }
        QTableWidget {
            background-color: #1e1e2e;
            alternate-background-color: #252538;
            color: #e2e8f0;
            gridline-color: #3a3a5e;
            border: none;
            selection-background-color: #7c3aed;
        }
        QHeaderView::section {
            background-color: #3a3a5e;
            color: #e2e8f0;
            padding: 6px;
            border: none;
            font-weight: bold;
        }
        QScrollBar:vertical {
            background-color: #1e1e2e;
            width: 12px;
        }
        QScrollBar::handle:vertical {
            background-color: #3a3a5e;
            border-radius: 6px;
            min-height: 20px;
        }
        QScrollBar::handle:vertical:hover {
            background-color: #7c3aed;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QToolTip {
            background-color: #2a2a3e;
            color: #e2e8f0;
            border: 1px solid #7c3aed;
            padding: 4px;
        }
        QLabel#divergenceLabel {
            color: #fbbf24;
            background-color: #2a1f0f;
            border: 1px solid #b45309;
            border-radius: 4px;
            padding: 6px 8px;
            font-size: 10pt;
            font-weight: 600;
            margin-top: 4px;
        }
        QFrame#progressPanel {
            background-color: #1e1e2e;
            border: 1px solid #3a3a5e;
            border-radius: 8px;
        }
        QLabel#phaseLabel {
            color: #e2e8f0;
            font-size: 14px;
            font-weight: bold;
        }
        QLabel#detailLabel {
            color: #94a3b8;
            font-size: 11px;
        }
        QLabel#etaLabel {
            color: #64748b;
            font-size: 11px;
            font-style: italic;
        }
        QProgressBar#solverProgress {
            background-color: #2a2a3e;
            border: 1px solid #3a3a5e;
            border-radius: 6px;
            text-align: center;
            color: #e2e8f0;
            font-size: 9px;
            font-weight: bold;
        }
        QProgressBar#solverProgress::chunk {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                              stop:0 #7c3aed,
                                              stop:0.5 #8b5cf6,
                                              stop:1 #a78bfa);
            border-radius: 5px;
        }
    )";
    setStyleSheet(qss);
}

void MainWindow::onSolveClicked()
{
    // Валидация ввода
    bool okEps = false;
    bool okH   = false;
    QLocale c(QLocale::C);
    double epsilon = c.toDouble(m_epsilonEdit->text().replace(',', '.'), &okEps);
    double h0      = c.toDouble(m_initialStepEdit->text().replace(',', '.'), &okH);

    if (!okEps || epsilon <= 0.0 || epsilon > 0.1) {
        QMessageBox::warning(this, "Ошибка ввода",
                             "Точность должна быть положительным числом в диапазоне (0; 0.1]");
        return;
    }
    if (!okH || h0 <= 0.0 || h0 > 1.0) {
        QMessageBox::warning(this, "Ошибка ввода",
                             "Начальный шаг должен быть положительным числом в диапазоне (0; 1]");
        return;
    }

    // Если предыдущий поток жив - подождём его завершения
    if (m_workerThread && m_workerThread->isRunning()) {
        return;
    }

    // Подготовка UI к запуску
    m_solveButton->setEnabled(false);
    m_saveButton->setEnabled(false);
    m_statusLabel->setText("Выполняется расчёт...");
    if (m_divergenceLabel) m_divergenceLabel->setVisible(false);
    showProgressPanel();
    m_progressBar->setValue(0);
    m_lastPercent = 0;
    m_phaseLabel->setText("Подготовка к вычислениям...");
    m_detailLabel->setText("Инициализация воркера");
    m_etaLabel->setText("Осталось примерно: вычисляется...");

    m_elapsed.start();
    m_etaTimer->start();

    // Создаём поток и воркер (заново при каждом запуске)
    m_workerThread = new QThread(this);
    m_worker = new SolverWorker();
    m_worker->setProblem(0.0, -1.0, 2.5);
    m_worker->setNumerics(epsilon, h0);
    m_worker->moveToThread(m_workerThread);

    connect(m_workerThread, &QThread::started,  m_worker, &SolverWorker::run);
    connect(m_worker, &SolverWorker::progressChanged,
            this,     &MainWindow::onWorkerProgress, Qt::QueuedConnection);
    connect(m_worker, &SolverWorker::finished,
            this,     &MainWindow::onWorkerFinished, Qt::QueuedConnection);
    connect(m_worker, &SolverWorker::errorOccurred,
            this,     &MainWindow::onWorkerError, Qt::QueuedConnection);

    // Самоуборка
    connect(m_worker, &SolverWorker::finished,
            m_workerThread, &QThread::quit, Qt::QueuedConnection);
    connect(m_worker, &SolverWorker::errorOccurred,
            m_workerThread, &QThread::quit, Qt::QueuedConnection);
    connect(m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(m_workerThread, &QThread::finished, m_workerThread, &QObject::deleteLater);
    connect(m_workerThread, &QThread::finished, this, [this]() {
        m_worker = nullptr;
        m_workerThread = nullptr;
    });

    m_workerThread->start();
}

void MainWindow::onWorkerProgress(int percent, const QString& mainMsg, const QString& detailMsg)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    m_lastPercent = percent;
    animateProgressTo(percent);
    m_phaseLabel->setText(mainMsg);
    m_detailLabel->setText(detailMsg);
}

void MainWindow::onWorkerFinished(const std::vector<std::pair<double, double>>& points, double usedStep)
{
    m_etaTimer->stop();
    animateProgressTo(100);

    double elapsedSec = m_elapsed.elapsed() / 1000.0;

    if (points.empty()) {
        m_phaseLabel->setText("Расчёт не дал результата");
        m_detailLabel->setText("Проверьте параметры");
        m_etaLabel->setText("");
        m_solveButton->setEnabled(true);
        QTimer::singleShot(1500, this, &MainWindow::hideProgressPanel);
        return;
    }

    m_currentSolution = points;
    m_currentStep = usedStep;

    m_chart->plotSolution(points);
    fillTable(points);
    updateResultLabels(points, usedStep);

    // Проверяем, дошло ли решение до конца интервала [0; 2.5].
    // Если последняя точка существенно меньше xEnd - значит, было обрезание
    // из-за расходимости.
    const double xEnd = 2.5;
    double lastX = points.back().first;
    if (lastX < xEnd - 1e-6) {
        double lastY = points.back().second;
        QString dir = (lastY < 0) ? "-∞" : "+∞";
        m_divergenceLabel->setText(
            QString("⚠ Решение расходится при x ≈ %1 (y → %2)")
                .arg(lastX, 0, 'f', 3)
                .arg(dir));
        m_divergenceLabel->setVisible(true);
    } else {
        m_divergenceLabel->setVisible(false);
    }

    m_saveButton->setEnabled(true);
    m_solveButton->setEnabled(true);

    m_phaseLabel->setText("✓ Расчёт завершён");
    m_detailLabel->setText(QString("Вычислено за %1 сек | Точек: %2 | h = %3")
                               .arg(elapsedSec, 0, 'f', 2)
                               .arg(points.size())
                               .arg(usedStep, 0, 'g', 4));
    m_etaLabel->setText(QString("Готово! Вычислено за %1 сек").arg(elapsedSec, 0, 'f', 2));
    m_statusLabel->setText(QString("Расчёт завершён. Точек: %1").arg(points.size()));

    // Автоматически скрыть прогресс-панель через 1.5 секунды и переключиться на график
    QTimer::singleShot(1500, this, &MainWindow::hideProgressPanel);
    m_tabs->setCurrentIndex(0);
}

void MainWindow::onWorkerError(const QString& message)
{
    m_etaTimer->stop();
    m_solveButton->setEnabled(true);
    hideProgressPanel();
    m_statusLabel->setText("Ошибка расчёта");
    QMessageBox::critical(this, "Ошибка вычисления", message);
}

void MainWindow::updateEtaLabel()
{
    if (m_lastPercent >= 100) {
        return;
    }
    // Слишком рано для оценки
    if (m_lastPercent < 5) {
        m_etaLabel->setText("Оцениваем время...");
        return;
    }

    double elapsedSec = m_elapsed.elapsed() / 1000.0;          // секунды с начала
    double progress   = static_cast<double>(m_lastPercent);    // 0..100
    // remaining = elapsed / progress * (100 - progress)
    double remainingSec = elapsedSec / progress * (100.0 - progress);
    if (remainingSec < 0.0) remainingSec = 0.0;

    QString text;
    if (remainingSec < 1.0) {
        text = "Осталось примерно: менее 1 сек";
    } else if (remainingSec < 60.0) {
        text = QString("Осталось примерно: %1 сек").arg(static_cast<int>(remainingSec + 0.5));
    } else {
        int minutes = static_cast<int>(remainingSec) / 60;
        int seconds = static_cast<int>(remainingSec) % 60;
        text = QString("Осталось примерно: %1 мин %2 сек").arg(minutes).arg(seconds);
    }
    m_etaLabel->setText(text);
}

void MainWindow::hideProgressPanel()
{
    if (m_progressPanel) {
        m_progressPanel->setVisible(false);
    }
}

void MainWindow::showProgressPanel()
{
    if (m_progressPanel) {
        m_progressPanel->setVisible(true);
    }
}

void MainWindow::animateProgressTo(int value)
{
    if (!m_progressAnim) {
        m_progressAnim = new QPropertyAnimation(m_progressBar, "value", this);
        m_progressAnim->setEasingCurve(QEasingCurve::OutCubic);
    }
    m_progressAnim->stop();
    m_progressAnim->setStartValue(m_progressBar->value());
    m_progressAnim->setEndValue(value);
    m_progressAnim->setDuration(250);
    m_progressAnim->start();
}

QWidget* MainWindow::buildProgressPanel()
{
    QFrame* panel = new QFrame();
    panel->setObjectName("progressPanel");

    QVBoxLayout* lay = new QVBoxLayout(panel);
    lay->setContentsMargins(12, 12, 12, 12);
    lay->setSpacing(8);

    m_phaseLabel = new QLabel("Подготовка...");
    m_phaseLabel->setObjectName("phaseLabel");
    m_phaseLabel->setWordWrap(true);
    lay->addWidget(m_phaseLabel);

    m_progressBar = new QProgressBar();
    m_progressBar->setObjectName("solverProgress");
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);
    m_progressBar->setFixedHeight(14);
    lay->addWidget(m_progressBar);

    // Тонкое свечение для прогресс-бара
    auto* glow = new QGraphicsDropShadowEffect(panel);
    glow->setBlurRadius(18);
    glow->setColor(QColor(124, 58, 237, 180));
    glow->setOffset(0, 0);
    m_progressBar->setGraphicsEffect(glow);

    m_detailLabel = new QLabel("");
    m_detailLabel->setObjectName("detailLabel");
    m_detailLabel->setWordWrap(true);
    lay->addWidget(m_detailLabel);

    m_etaLabel = new QLabel("");
    m_etaLabel->setObjectName("etaLabel");
    m_etaLabel->setWordWrap(true);
    lay->addWidget(m_etaLabel);

    return panel;
}

void MainWindow::fillTable(const std::vector<std::pair<double, double>>& points)
{
    // Сначала отфильтруем неконечные и заведомо разошедшиеся значения
    const double yAbsLimit = 1e6;
    std::vector<std::pair<double, double>> clean;
    clean.reserve(points.size());
    for (const auto& p : points) {
        if (!std::isfinite(p.first) || !std::isfinite(p.second)) continue;
        if (std::fabs(p.second) > yAbsLimit) continue;
        clean.push_back(p);
    }

    m_table->setRowCount(static_cast<int>(clean.size()));
    for (int i = 0; i < static_cast<int>(clean.size()); ++i) {
        QTableWidgetItem* numItem = new QTableWidgetItem(QString::number(i + 1));
        QTableWidgetItem* xItem   = new QTableWidgetItem(QString::number(clean[i].first,  'f', 6));
        QTableWidgetItem* yItem   = new QTableWidgetItem(QString::number(clean[i].second, 'f', 6));
        numItem->setTextAlignment(Qt::AlignCenter);
        xItem->setTextAlignment(Qt::AlignCenter);
        yItem->setTextAlignment(Qt::AlignCenter);
        m_table->setItem(i, 0, numItem);
        m_table->setItem(i, 1, xItem);
        m_table->setItem(i, 2, yItem);
    }
}

void MainWindow::updateResultLabels(const std::vector<std::pair<double, double>>& points,
                                    double usedStep)
{
    double yMin = std::numeric_limits<double>::max();
    double yMax = std::numeric_limits<double>::lowest();
    for (const auto& p : points) {
        yMin = std::min(yMin, p.second);
        yMax = std::max(yMax, p.second);
    }
    m_stepLabel->setText(QString("Шаг h: %1").arg(usedStep, 0, 'g', 6));
    m_countLabel->setText(QString("Количество точек: %1").arg(points.size()));
    m_maxYLabel->setText(QString("Максимум y: %1").arg(yMax, 0, 'f', 6));
    m_minYLabel->setText(QString("Минимум y: %1").arg(yMin, 0, 'f', 6));
}

void MainWindow::onSaveClicked()
{
    if (m_currentSolution.empty()) {
        QMessageBox::information(this, "Нет данных", "Сначала выполните расчёт.");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Сохранить результаты",
        QString("ode_solution_%1.txt").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")),
        "Текстовые файлы (*.txt);;Все файлы (*.*)"
    );

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Ошибка",
                              QString("Не удалось открыть файл для записи:\n%1").arg(fileName));
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    out << "Результаты решения ОДУ\n";
    out << "================================================\n";
    out << "Уравнение:          y' = x^2 - y^2\n";
    out << "Интервал:           [0; 2.5]\n";
    out << "Начальное условие:  y(0) = -1\n";
    out << "Метод:              Модифицированный метод Эйлера (Хойна)\n";
    out << "Шаг h:              " << QString::number(m_currentStep, 'g', 8) << "\n";
    out << "Количество точек:   " << m_currentSolution.size() << "\n";
    out << "Дата расчёта:       "
        << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss") << "\n";
    out << "================================================\n\n";

    out << QString("%1 %2 %3\n")
               .arg("№",  5)
               .arg("x", 14)
               .arg("y", 16);
    out << "------------------------------------------------\n";

    for (size_t i = 0; i < m_currentSolution.size(); ++i) {
        out << QString("%1 %2 %3\n")
                   .arg(i + 1, 5)
                   .arg(QString::number(m_currentSolution[i].first,  'f', 6), 14)
                   .arg(QString::number(m_currentSolution[i].second, 'f', 6), 16);
    }
    file.close();

    QMessageBox::information(this, "Успех",
                             QString("Результаты сохранены в файл:\n%1").arg(fileName));
}
