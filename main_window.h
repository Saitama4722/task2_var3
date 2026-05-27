#pragma once

#include <QMainWindow>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTabWidget>
#include <QTableWidget>
#include <QStatusBar>
#include <QProgressBar>
#include <QFrame>
#include <QThread>
#include <QTimer>
#include <QElapsedTimer>
#include <QPropertyAnimation>

#include <vector>
#include <utility>

#include "chart_widget.h"

class SolverWorker;

// Главное окно приложения - содержит панель параметров слева,
// график и таблицу справа.
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onSolveClicked();
    void onSaveClicked();

    // Слоты для приёма сигналов от воркера
    void onWorkerProgress(int percent, const QString& mainMsg, const QString& detailMsg);
    void onWorkerFinished(const std::vector<std::pair<double, double>>& points, double usedStep);
    void onWorkerError(const QString& message);

    // Периодическое обновление "Осталось примерно: ..."
    void updateEtaLabel();
    // Скрыть прогресс-панель по завершении (с задержкой)
    void hideProgressPanel();

private:
    void buildUi();
    void applyStyles();
    void fillTable(const std::vector<std::pair<double, double>>& points);
    void updateResultLabels(const std::vector<std::pair<double, double>>& points,
                            double usedStep);

    // Создание прогресс-панели
    QWidget* buildProgressPanel();
    // Показ/скрытие прогресс-панели
    void showProgressPanel();
    // Анимация значения прогресс-бара
    void animateProgressTo(int value);

    // Левая панель - ввод и результаты
    QLineEdit*   m_epsilonEdit    = nullptr;
    QLineEdit*   m_initialStepEdit = nullptr;
    QPushButton* m_solveButton    = nullptr;
    QPushButton* m_saveButton     = nullptr;

    QLabel*      m_divergenceLabel = nullptr;
    QLabel*      m_stepLabel      = nullptr;
    QLabel*      m_countLabel     = nullptr;
    QLabel*      m_maxYLabel      = nullptr;
    QLabel*      m_minYLabel      = nullptr;
    QLabel*      m_statusLabel    = nullptr;

    // Прогресс-панель
    QFrame*      m_progressPanel  = nullptr;
    QProgressBar* m_progressBar   = nullptr;
    QLabel*      m_phaseLabel     = nullptr;
    QLabel*      m_detailLabel    = nullptr;
    QLabel*      m_etaLabel       = nullptr;
    QPropertyAnimation* m_progressAnim = nullptr;

    // Правая панель
    QTabWidget*  m_tabs           = nullptr;
    ChartWidget* m_chart          = nullptr;
    QTableWidget* m_table         = nullptr;

    // Текущее решение
    std::vector<std::pair<double, double>> m_currentSolution;
    double m_currentStep = 0.0;

    // Поток воркера и сам воркер
    QThread*      m_workerThread = nullptr;
    SolverWorker* m_worker       = nullptr;

    // Таймеры
    QElapsedTimer m_elapsed;
    QTimer*       m_etaTimer     = nullptr;
    int           m_lastPercent  = 0;
};
