#pragma once

#include <QMainWindow>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QComboBox>
#include <QLabel>
#include <QTableWidget>
#include <QPushButton>
#include <QGroupBox>
#include <QSplitter>
#include <QTabWidget>
#include <QScrollArea>
#include <QCheckBox>

#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QChart>
#include <QtCharts/QValueAxis>

#include "calculator.h"
#include "materials.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onMaterialChanged(const QString& name);
    void onStripPresetChanged(int index);
    void onCalculate();
    void onExportPdf();

private:
    // ── Построение интерфейса ──────────────────────────────────────────────
    void     setupUi();
    QWidget* createInputPanel();
    QWidget* createResultPanel();

    QGroupBox* createMotorGroup();
    QGroupBox* createDrumGroup();
    QGroupBox* createStripGroup();
    QGroupBox* createMaterialGroup();
    QGroupBox* createFrictionGroup();
    QGroupBox* createCalcGroup();

    QWidget* createSummaryTab();
    QWidget* createTableTab();
    QWidget* createChartsTab();

    // ── Обновление результатов ────────────────────────────────────────────
    void updateSummary(const CalculationResult& res);
    void updateTable(const CalculationResult& res);
    void updateCharts(const CalculationResult& res);

    // ── Сбор параметров из формы ──────────────────────────────────────────
    WinderParams collectParams() const;

    // ── Вспомогательные ──────────────────────────────────────────────────
    QDoubleSpinBox* makeSpinBox(double min, double max, double val,
                                int decimals, const QString& suffix = {});

    // ─── Виджеты ввода ────────────────────────────────────────────────────
    // Двигатель
    QDoubleSpinBox* spMotorPower;
    QSpinBox*       spNumDrives;
    QDoubleSpinBox* spBaseSpeed;
    QDoubleSpinBox* spMaxSpeed;
    QDoubleSpinBox* spOverload;
    QDoubleSpinBox* spGearRatio;

    // Барабан
    QDoubleSpinBox* spDrumRadius;
    QDoubleSpinBox* spDrumWeight;
    QDoubleSpinBox* spShaftWeight;
    QDoubleSpinBox* spDrumInertia;

    // Полоса
    QComboBox*      cbStripPreset;
    QDoubleSpinBox* spStripThickness;
    QDoubleSpinBox* spStripWidth;
    QDoubleSpinBox* spStripSpeed;
    QDoubleSpinBox* spTension;

    // Материал
    QComboBox*      cbMaterial;
    QDoubleSpinBox* spYieldStrength;
    QDoubleSpinBox* spDensity;

    // Трение
    QDoubleSpinBox* spFrictionCoeff;
    QDoubleSpinBox* spFrictionDiam;

    // Параметры расчёта
    QDoubleSpinBox* spMaxCoilRadius;
    QDoubleSpinBox* spTimeStep;

    QPushButton* btnCalculate;
    QPushButton* btnExportPdf;

    // ─── Виджеты результатов ──────────────────────────────────────────────
    // Сводка
    QLabel* lblNomTorque;
    QLabel* lblMaxRequired;
    QLabel* lblMaxRequiredMotor;
    QLabel* lblMotorOvlTorque;
    QLabel* lblStatus;
    QLabel* lblStripLength;
    QLabel* lblFinalRadius;
    QLabel* lblFinalWeight;
    QLabel* lblTotalTime;
    QLabel* lblTotalRev;

    // Таблица
    QTableWidget* tableResults;

    // Графики
    QChartView* chartViewAll;       // Все моменты вместе (сравнительный)
    // Отдельный чарт для каждого момента
    QChartView* chartViewInertia;   // Момент инерции рулона
    QChartView* chartViewTension;   // Момент натяжения
    QChartView* chartViewBend;      // Момент изгиба
    QChartView* chartViewFriction;  // Момент трения
    QChartView* chartViewDynamic;   // Динамический момент
    QChartView* chartViewTotal;     // Суммарный момент
    QChartView* chartViewRpm;       // Обороты

    // ─── Состояние ────────────────────────────────────────────────────────
    CalculationResult  lastResult;
    WinderParams       lastParams;
    QMap<QString, Material> materials;
    bool resultReady = false;
};
