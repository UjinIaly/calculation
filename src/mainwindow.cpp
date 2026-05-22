#include "mainwindow.h"
#include "pdfexporter.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QScrollArea>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QMessageBox>
#include <QFileDialog>
#include <QStatusBar>
#include <QFont>
#include <QFrame>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QLegend>

// ─────────────────────────────────────────────────────────────────────────────
// Конструктор
// ─────────────────────────────────────────────────────────────────────────────
MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    materials = getMaterials();
    setWindowTitle("Расчёт моталки");
    setMinimumSize(1200, 750);
    setupUi();
}

// ─────────────────────────────────────────────────────────────────────────────
// Вспомогательный метод — создание QDoubleSpinBox
// ─────────────────────────────────────────────────────────────────────────────
QDoubleSpinBox* MainWindow::makeSpinBox(double min, double max, double val,
                                         int decimals, const QString& suffix)
{
    auto* sb = new QDoubleSpinBox;
    sb->setRange(min, max);
    sb->setDecimals(decimals);
    sb->setValue(val);
    sb->setSingleStep(std::pow(10.0, -decimals));
    if (!suffix.isEmpty()) sb->setSuffix(" " + suffix);
    sb->setMinimumWidth(130);
    return sb;
}

// ─────────────────────────────────────────────────────────────────────────────
// Построение интерфейса
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::setupUi()
{
    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(6, 6, 6, 6);
    mainLayout->setSpacing(6);

    // ── Горизонтальный разделитель: ввод | результаты ──
    auto* splitter = new QSplitter(Qt::Horizontal);
    splitter->addWidget(createInputPanel());
    splitter->addWidget(createResultPanel());
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({370, 830});

    mainLayout->addWidget(splitter, 1);

    // ── Нижняя строка с кнопкой экспорта ──
    btnExportPdf = new QPushButton("Экспорт в PDF");
    btnExportPdf->setEnabled(false);
    btnExportPdf->setMinimumHeight(34);
    btnExportPdf->setStyleSheet("QPushButton { background-color: #2a6099; color: white; "
                                 "border-radius: 4px; padding: 4px 16px; font-weight: bold; }"
                                 "QPushButton:disabled { background-color: #aaa; }"
                                 "QPushButton:hover { background-color: #3a7ab9; }");
    connect(btnExportPdf, &QPushButton::clicked, this, &MainWindow::onExportPdf);

    auto* botLayout = new QHBoxLayout;
    botLayout->addStretch();
    botLayout->addWidget(btnExportPdf);
    mainLayout->addLayout(botLayout);

    statusBar()->showMessage("Введите параметры и нажмите «Рассчитать»");
}

// ─────────────────────────────────────────────────────────────────────────────
// Левая панель — ввод параметров
// ─────────────────────────────────────────────────────────────────────────────
QWidget* MainWindow::createInputPanel()
{
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumWidth(340);
    scroll->setMaximumWidth(400);

    auto* container = new QWidget;
    auto* vbox = new QVBoxLayout(container);
    vbox->setContentsMargins(4, 4, 4, 4);
    vbox->setSpacing(6);

    vbox->addWidget(createMotorGroup());
    vbox->addWidget(createDrumGroup());
    vbox->addWidget(createStripGroup());
    vbox->addWidget(createMaterialGroup());
    vbox->addWidget(createFrictionGroup());
    vbox->addWidget(createCalcGroup());

    // ── Кнопка расчёта ──
    btnCalculate = new QPushButton("⚙  Рассчитать");
    btnCalculate->setMinimumHeight(38);
    btnCalculate->setStyleSheet("QPushButton { background-color: #27ae60; color: white; "
                                 "border-radius: 4px; padding: 4px 16px; font-weight: bold; font-size: 13px; }"
                                 "QPushButton:hover { background-color: #2ecc71; }");
    connect(btnCalculate, &QPushButton::clicked, this, &MainWindow::onCalculate);
    vbox->addWidget(btnCalculate);
    vbox->addStretch();

    scroll->setWidget(container);
    return scroll;
}

QGroupBox* MainWindow::createMotorGroup()
{
    auto* grp = new QGroupBox("Двигатель");
    auto* form = new QFormLayout(grp);

    spMotorPower = makeSpinBox(1, 99999, 1250, 1, "кВт");
    spNumDrives  = new QSpinBox; spNumDrives->setRange(1, 10); spNumDrives->setValue(1);
    spBaseSpeed  = makeSpinBox(1, 9999, 264, 0, "об/мин");
    spMaxSpeed   = makeSpinBox(1, 9999, 810, 0, "об/мин");
    spOverload   = makeSpinBox(0, 200, 25, 1, "%");
    spGearRatio  = makeSpinBox(0.1, 100, 2.5, 2);

    form->addRow("Мощность:",           spMotorPower);
    form->addRow("Кол-во приводов:",    spNumDrives);
    form->addRow("Базовая скорость:",   spBaseSpeed);
    form->addRow("Макс. скорость:",     spMaxSpeed);
    form->addRow("Перегрузка:",         spOverload);
    form->addRow("Передат. отношение:", spGearRatio);
    return grp;
}

QGroupBox* MainWindow::createDrumGroup()
{
    auto* grp = new QGroupBox("Барабан");
    auto* form = new QFormLayout(grp);

    spDrumRadius  = makeSpinBox(10, 9999, 375, 0, "мм");
    spDrumWeight  = makeSpinBox(0, 99999, 185, 1, "кН");
    spShaftWeight = makeSpinBox(0, 99999, 50,  1, "кН");
    spDrumInertia = makeSpinBox(0, 999999, 1461, 0, "кг·м²");

    form->addRow("Радиус барабана:",      spDrumRadius);
    form->addRow("Вес барабана:",         spDrumWeight);
    form->addRow("Вес вала:",             spShaftWeight);
    form->addRow("Момент инерции бараб.:", spDrumInertia);
    return grp;
}

QGroupBox* MainWindow::createStripGroup()
{
    auto* grp = new QGroupBox("Полоса");
    auto* form = new QFormLayout(grp);

    cbStripPreset = new QComboBox;
    for (const auto& p : getStripPresets())
        cbStripPreset->addItem(p.name);
    connect(cbStripPreset, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onStripPresetChanged);

    spStripThickness = makeSpinBox(0.1, 500, 12, 1, "мм");
    spStripWidth     = makeSpinBox(0.01, 10, 1.1, 2, "м");
    spStripSpeed     = makeSpinBox(0.01, 50, 3.5, 2, "м/с");
    spTension        = makeSpinBox(0, 9999, 8, 1, "МПа");

    form->addRow("Пресет (завод):", cbStripPreset);
    form->addRow("Толщина:",        spStripThickness);
    form->addRow("Ширина:",         spStripWidth);
    form->addRow("Скорость:",       spStripSpeed);
    form->addRow("Натяжение:",      spTension);
    return grp;
}

QGroupBox* MainWindow::createMaterialGroup()
{
    auto* grp = new QGroupBox("Материал");
    auto* form = new QFormLayout(grp);

    cbMaterial = new QComboBox;
    cbMaterial->addItems(getMaterialNames());
    cbMaterial->setCurrentText("Ст3сп (ГОСТ 380)");

    spYieldStrength = makeSpinBox(1, 99999, 245, 0, "МПа");
    spDensity       = makeSpinBox(100, 99999, 7800, 0, "кг/м³");

    // Для "Пользовательский" — поля доступны для редактирования
    spYieldStrength->setReadOnly(false);
    spDensity->setReadOnly(false);

    connect(cbMaterial, &QComboBox::currentTextChanged,
            this, &MainWindow::onMaterialChanged);
    onMaterialChanged(cbMaterial->currentText());

    form->addRow("Марка стали:", cbMaterial);
    form->addRow("σт (предел текучести):", spYieldStrength);
    form->addRow("Плотность:",   spDensity);
    return grp;
}

QGroupBox* MainWindow::createFrictionGroup()
{
    auto* grp = new QGroupBox("Трение");
    auto* form = new QFormLayout(grp);

    spFrictionCoeff = makeSpinBox(0, 1, 0.008, 4);
    spFrictionDiam  = makeSpinBox(1, 9999, 625, 0, "мм");

    form->addRow("Коэф. трения:", spFrictionCoeff);
    form->addRow("Диаметр трения:", spFrictionDiam);
    return grp;
}

QGroupBox* MainWindow::createCalcGroup()
{
    auto* grp = new QGroupBox("Параметры расчёта");
    auto* form = new QFormLayout(grp);

    spMaxCoilRadius = makeSpinBox(10, 99999, 1150, 0, "мм");
    spTimeStep      = makeSpinBox(0.001, 1.0, 0.05, 3, "с");

    form->addRow("Макс. радиус рулона:", spMaxCoilRadius);
    form->addRow("Шаг по времени:",      spTimeStep);
    return grp;
}

// ─────────────────────────────────────────────────────────────────────────────
// Правая панель — результаты
// ─────────────────────────────────────────────────────────────────────────────
QWidget* MainWindow::createResultPanel()
{
    auto* tab = new QTabWidget;
    tab->addTab(createSummaryTab(), "Сводка");
    tab->addTab(createTableTab(),   "Таблица");
    tab->addTab(createChartsTab(),  "Графики");
    return tab;
}

// Вкладка «Сводка»
QWidget* MainWindow::createSummaryTab()
{
    auto* w    = new QWidget;
    auto* grid = new QGridLayout(w);
    grid->setSpacing(10);
    grid->setContentsMargins(16, 16, 16, 16);

    auto makeRow = [&](int row, const QString& label, QLabel*& out) {
        auto* lbl = new QLabel(label);
        lbl->setStyleSheet("font-weight: bold; color: #555;");
        out = new QLabel("—");
        out->setStyleSheet("font-size: 14px;");
        grid->addWidget(lbl, row, 0, Qt::AlignRight);
        grid->addWidget(out, row, 1, Qt::AlignLeft);
    };

    int r = 0;
    makeRow(r++, "Номинальный момент двигателя:",            lblNomTorque);
    makeRow(r++, "Макс. потребный момент (барабан):",         lblMaxRequired);
    makeRow(r++, "Макс. потребный момент (двигатель):",       lblMaxRequiredMotor);
    makeRow(r++, "Доступный момент (с перегрузкой, нач.):",   lblMotorOvlTorque);
    makeRow(r++, "Длина полосы в рулоне:",                    lblStripLength);
    makeRow(r++, "Конечный радиус рулона:",                   lblFinalRadius);
    makeRow(r++, "Вес готового рулона:",                      lblFinalWeight);
    makeRow(r++, "Время намотки:",                            lblTotalTime);
    makeRow(r++, "Число оборотов барабана:",                  lblTotalRev);

    // Статус
    lblStatus = new QLabel("—");
    lblStatus->setAlignment(Qt::AlignCenter);
    lblStatus->setStyleSheet("font-size: 16px; font-weight: bold; "
                              "border-radius: 6px; padding: 8px;");
    grid->addWidget(lblStatus, r++, 0, 1, 2);

    grid->setColumnStretch(1, 1);
    grid->setRowStretch(r, 1);
    return w;
}

// Вкладка «Таблица»
QWidget* MainWindow::createTableTab()
{
    tableResults = new QTableWidget;
    tableResults->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableResults->setAlternatingRowColors(true);
    tableResults->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    tableResults->setSelectionBehavior(QAbstractItemView::SelectRows);

    const QStringList headers = {
        "t, с",
        "v, м/с",
        "n бараб., об/мин",
        "n двиг., об/мин",
        "L, м",
        "R рул., мм",
        "G рул., кН",
        "J рул., кг·м²",
        "M натяж., кН·м",
        "M изгиба, кН·м",
        "M трения, кН·м",
        "M дин., кН·м",
        "M сум., кН·м",
        "M двиг. требуем., кН·м",
        "M двиг. допуст., кН·м"
    };
    tableResults->setColumnCount(headers.size());
    tableResults->setHorizontalHeaderLabels(headers);
    return tableResults;
}

// Вкладка «Графики»
QWidget* MainWindow::createChartsTab()
{
    // Прокручиваемая область для всех графиков
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);

    auto* container = new QWidget;
    auto* vbox = new QVBoxLayout(container);
    vbox->setContentsMargins(4, 4, 4, 4);
    vbox->setSpacing(6);

    // Вспомогательная функция создания пустого чарта
    auto makeChartView = [](const QString& title, QChartView*& view) {
        auto* chart = new QChart;
        chart->setTitle(title);
        chart->setAnimationOptions(QChart::NoAnimation);
        chart->legend()->hide();
        chart->setMargins(QMargins(4, 4, 4, 4));
        view = new QChartView(chart);
        view->setRenderHint(QPainter::Antialiasing);
        view->setMinimumHeight(220);
    };

    // ── 1. Совмещённый график всех моментов (главный, для сравнения) ──
    makeChartView("M = f(n): момент двигателя и суммарный момент, кН·м", chartViewAll);
    chartViewAll->setMinimumHeight(300);
    chartViewAll->chart()->legend()->setAlignment(Qt::AlignBottom);
    chartViewAll->chart()->legend()->show();
    vbox->addWidget(chartViewAll);

    // ── 2. Сетка 2×3: отдельный график на каждый момент ──
    auto* grid = new QGridLayout;
    grid->setSpacing(6);

    struct ChartDef { QChartView** view; QString title; };
    QList<ChartDef> defs = {
        {&chartViewInertia,  "Момент инерции рулона, кН·м"},
        {&chartViewTension,  "Момент натяжения, кН·м"},
        {&chartViewBend,     "Момент изгиба, кН·м"},
        {&chartViewFriction, "Момент трения, кН·м"},
        {&chartViewDynamic,  "Динамический момент, кН·м"},
        {&chartViewTotal,    "Суммарный момент, кН·м"},
    };

    for (int i = 0; i < defs.size(); i++) {
        makeChartView(defs[i].title, *defs[i].view);
        grid->addWidget(*defs[i].view, i / 3, i % 3);
    }
    vbox->addLayout(grid);

    // ── 3. Обороты — во всю ширину снизу ──
    makeChartView("Обороты, об/мин", chartViewRpm);
    chartViewRpm->setMinimumHeight(200);
    vbox->addWidget(chartViewRpm);

    scroll->setWidget(container);
    return scroll;
}

// ─────────────────────────────────────────────────────────────────────────────
// Слоты
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onMaterialChanged(const QString& name)
{
    if (!materials.contains(name)) return;
    const Material& mat = materials[name];

    bool isCustom = (name == "Пользовательский");
    spYieldStrength->setValue(mat.yieldStrength);
    spDensity->setValue(mat.density);
    spYieldStrength->setReadOnly(!isCustom);
    spDensity->setReadOnly(!isCustom);
}

void MainWindow::onStripPresetChanged(int index)
{
    const auto presets = getStripPresets();
    if (index <= 0 || index >= presets.size()) return;
    const StripPreset& p = presets[index];

    spStripThickness->setValue(p.thickness);
    spStripWidth->setValue(p.width);
    spStripSpeed->setValue(p.speed);
    if (!p.materialKey.isEmpty() && materials.contains(p.materialKey))
        cbMaterial->setCurrentText(p.materialKey);
}

void MainWindow::onCalculate()
{
    WinderParams p = collectParams();
    statusBar()->showMessage("Выполняется расчёт...");
    QApplication::processEvents();

    CalculationResult res = Calculator::calculate(p);

    if (!res.errorMessage.isEmpty()) {
        QMessageBox::critical(this, "Ошибка расчёта", res.errorMessage);
        statusBar()->showMessage("Ошибка: " + res.errorMessage);
        return;
    }

    lastResult = res;
    lastParams = p;
    resultReady = true;

    updateSummary(res);
    updateTable(res);
    updateCharts(res);

    btnExportPdf->setEnabled(true);
    statusBar()->showMessage(
        QString("Расчёт выполнен. Строк: %1  |  Время намотки: %2 с  |  "
                "Длина полосы: %3 м")
        .arg(res.rows.size())
        .arg(res.totalTime, 0, 'f', 1)
        .arg(res.finalStripLength, 0, 'f', 1));
}

void MainWindow::onExportPdf()
{
    if (!resultReady) return;

    QString path = QFileDialog::getSaveFileName(
        this, "Сохранить PDF",
        QDir::homePath() + "/расчёт_моталки.pdf",
        "PDF (*.pdf)");
    if (path.isEmpty()) return;

    PdfExporter exporter;
    QList<QChartView*> momentCharts = {
        chartViewInertia, chartViewTension, chartViewBend,
        chartViewFriction, chartViewDynamic, chartViewTotal
    };
    bool ok = exporter.exportPdf(path, lastParams, lastResult,
                                  chartViewAll, momentCharts, chartViewRpm);
    if (ok)
        QMessageBox::information(this, "PDF", "Файл успешно сохранён:\n" + path);
    else
        QMessageBox::critical(this, "Ошибка", "Не удалось сохранить PDF.");
}

// ─────────────────────────────────────────────────────────────────────────────
// Сбор параметров из формы
// ─────────────────────────────────────────────────────────────────────────────
WinderParams MainWindow::collectParams() const
{
    WinderParams p;
    p.motorPower       = spMotorPower->value();
    p.numDrives        = spNumDrives->value();
    p.baseSpeed        = spBaseSpeed->value();
    p.maxSpeed         = spMaxSpeed->value();
    p.overload         = spOverload->value();
    p.gearRatio        = spGearRatio->value();

    p.drumRadius       = spDrumRadius->value();
    p.drumWeight       = spDrumWeight->value();
    p.shaftWeight      = spShaftWeight->value();
    p.drumInertia      = spDrumInertia->value();

    p.stripThickness   = spStripThickness->value();
    p.stripWidth       = spStripWidth->value();
    p.stripSpeed       = spStripSpeed->value();
    p.tension          = spTension->value();
    p.yieldStrength    = spYieldStrength->value();
    p.density          = spDensity->value();

    p.frictionCoeff    = spFrictionCoeff->value();
    p.frictionDiam     = spFrictionDiam->value();

    p.maxCoilRadius    = spMaxCoilRadius->value();
    p.timeStep         = spTimeStep->value();
    return p;
}

// ─────────────────────────────────────────────────────────────────────────────
// Обновление сводки
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::updateSummary(const CalculationResult& res)
{
    auto fmt = [](double v, int d = 2) {
        return QString::number(v, 'f', d);
    };

    lblNomTorque->setText(fmt(res.nominalTorque, 1) + " кН·м");
    lblMaxRequired->setText(fmt(res.maxRequiredTorque, 2) + " кН·м");

    double maxReqMotor = (lastParams.gearRatio > 0)
                         ? res.maxRequiredTorque / lastParams.gearRatio : 0.0;
    lblMaxRequiredMotor->setText(fmt(maxReqMotor, 2) + " кН·м");

    double motorOvl = res.rows.isEmpty() ? 0.0 : res.rows.first().motorTorqueMax;
    lblMotorOvlTorque->setText(fmt(motorOvl, 2) + " кН·м");

    lblStripLength->setText(fmt(res.finalStripLength, 1) + " м");
    lblFinalRadius->setText(fmt(res.finalCoilRadius, 0) + " мм");
    lblFinalWeight->setText(fmt(res.finalCoilWeight, 2) + " кН  ("
                            + fmt(res.finalCoilWeight / 9.81 * 1000, 0) + " кг)");
    lblTotalTime->setText(fmt(res.totalTime, 1) + " с");

    double totalRev = res.rows.isEmpty() ? 0.0 : res.rows.last().revolutions;
    lblTotalRev->setText(fmt(totalRev, 1));

    if (res.torqueOk) {
        lblStatus->setText("✓  Момент двигателя достаточен");
        lblStatus->setStyleSheet("font-size:15px; font-weight:bold; "
                                  "background-color:#d4edda; color:#155724; "
                                  "border-radius:6px; padding:8px;");
    } else {
        lblStatus->setText("✗  Момент двигателя НЕДОСТАТОЧЕН!");
        lblStatus->setStyleSheet("font-size:15px; font-weight:bold; "
                                  "background-color:#f8d7da; color:#721c24; "
                                  "border-radius:6px; padding:8px;");
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Обновление таблицы
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::updateTable(const CalculationResult& res)
{
    tableResults->clearContents();
    tableResults->setRowCount(res.rows.size());

    auto setItem = [&](int r, int c, double val, int dec = 3) {
        auto* item = new QTableWidgetItem(QString::number(val, 'f', dec));
        item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        tableResults->setItem(r, c, item);
    };

    for (int i = 0; i < res.rows.size(); i++) {
        const ResultRow& row = res.rows[i];
        setItem(i,  0, row.time,              2);
        setItem(i,  1, row.stripSpeed,        3);
        setItem(i,  2, row.drumRpm,           2);
        setItem(i,  3, row.motorRpm,          2);
        setItem(i,  4, row.length,            3);
        setItem(i,  5, row.coilRadius,        1);
        setItem(i,  6, row.coilWeight,        3);
        setItem(i,  7, row.coilInertia,       2);
        setItem(i,  8, row.momentTension,     3);
        setItem(i,  9, row.momentBend,        3);
        setItem(i, 10, row.momentFriction,    4);
        setItem(i, 11, row.momentDynamic,     3);
        setItem(i, 12, row.momentTotal,       3);

        double reqMotor = (lastParams.gearRatio > 0)
                          ? row.momentTotal / lastParams.gearRatio : 0.0;
        setItem(i, 13, reqMotor,              3);
        setItem(i, 14, row.motorTorqueMax,    3);

        // Подсветить строки где момент превышает допустимый
        if (reqMotor > row.motorTorqueMax) {
            for (int c = 0; c < tableResults->columnCount(); c++) {
                auto* it = tableResults->item(i, c);
                if (it) it->setBackground(QColor(0xff, 0xcc, 0xcc));
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Обновление графиков
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::updateCharts(const CalculationResult& res)
{
    // Прореживание: не более 2000 точек на серию
    int step = std::max(1, (int)(res.rows.size() / 2000));

    // Вспомогательные функции ─────────────────────────────────────────────
    auto makeSeries = [](QColor color, qreal width = 1.8) {
        auto* s = new QLineSeries;
        s->setPen(QPen(color, width));
        s->setColor(color);
        return s;
    };

    auto applyAxes = [](QChart* chart, const QString& yLabel) {
        chart->createDefaultAxes();
        auto* axX = qobject_cast<QValueAxis*>(chart->axes(Qt::Horizontal).first());
        auto* axY = qobject_cast<QValueAxis*>(chart->axes(Qt::Vertical).first());
        if (axX) { axX->setTitleText("Время, с"); axX->setLabelFormat("%.1f"); }
        if (axY) { axY->setTitleText(yLabel);      axY->setLabelFormat("%.2f"); }
    };

    auto buildChart = [&](QChartView* view, const QString& title,
                          QLineSeries* series, QColor color, const QString& yLabel)
    {
        auto* chart = new QChart;
        chart->setTitle(title);
        chart->setAnimationOptions(QChart::NoAnimation);
        chart->legend()->hide();
        chart->setMargins(QMargins(4, 4, 4, 4));
        chart->addSeries(series);
        applyAxes(chart, yLabel);
        // Цвет области под осями
        chart->axes(Qt::Horizontal).first()->setLinePen(QPen(color.darker(150), 1));
        view->setChart(chart);
    };

    // Накапливаем данные по каждому моменту ─────────────────────────────────
    auto* sInertia  = makeSeries(QColor(0x16, 0xA0, 0x85));
    auto* sTension  = makeSeries(QColor(0x27, 0x6A, 0xB5));
    auto* sBend     = makeSeries(QColor(0x27, 0xAE, 0x60));
    auto* sFriction = makeSeries(QColor(0xE6, 0x7E, 0x22));
    auto* sDynamic  = makeSeries(QColor(0x8E, 0x44, 0xAD));
    auto* sTotal    = makeSeries(QColor(0xC0, 0x39, 0x2B), 2.2);
    auto* sDrum     = makeSeries(QColor(0x27, 0x6A, 0xB5));
    auto* sMotor    = makeSeries(QColor(0xC0, 0x39, 0x2B));
    sMotor->setPen(QPen(QColor(0xC0, 0x39, 0x2B), 1.5, Qt::DashLine));

    for (int i = 0; i < res.rows.size(); i += step) {
        const ResultRow& r = res.rows[i];
        double t = r.time;
        double mInertia = r.acceleration * r.coilInertia / 1000.0;

        sInertia->append(t, mInertia);
        sTension->append(t, r.momentTension);
        sBend->append(t,    r.momentBend);
        sFriction->append(t,r.momentFriction);
        sDynamic->append(t, r.momentDynamic);
        sTotal->append(t,   r.momentTotal);
        sDrum->append(t,    r.drumRpm);
        sMotor->append(t,   r.motorRpm);
    }

    // ── Сравнительный график: M = f(n) ─────────────────────────────────────
    // X ось: скорость вала двигателя, об/мин
    // Y ось: момент на валу двигателя, кН·м (как в Excel)
    //
    // Синяя  — характеристика двигателя: nomTq × OVL
    //           (Excel столбец E: 59.6 кН*м при n ≤ n_баз)
    // Красная — суммарный потребный момент, приведённый к валу двигателя:
    //           momentTotal / gearRatio  (Excel столбец P: ~29-30 кН*м)
    {
        auto* allChart = new QChart;
        allChart->setTitle("M = f(n): момент на валу двигателя, кН·м");
        allChart->setAnimationOptions(QChart::NoAnimation);
        allChart->legend()->setAlignment(Qt::AlignBottom);
        allChart->legend()->show();
        allChart->setMargins(QMargins(4, 4, 4, 4));

        // Синяя — момент двигателя с ОВЛ (Excel столбец E)
        auto* sMotorCmp = new QLineSeries;
        sMotorCmp->setName("Момент двигателя с ОВЛ (столбец E)");
        sMotorCmp->setPen(QPen(QColor(0x27, 0x6A, 0xB5), 2.2));

        // Зелёная — номинальный момент двигателя без ОВЛ (Excel столбец C)
        auto* sNomCmp = new QLineSeries;
        sNomCmp->setName("Номинальный момент двигателя (столбец C)");
        QPen nomPen(QColor(0x27, 0xAE, 0x60), 2.0);
        nomPen.setStyle(Qt::DashLine);
        sNomCmp->setPen(nomPen);

        // Красная — суммарный потребный момент на валу двигателя (Excel столбец P)
        auto* sTotalCmp = new QLineSeries;
        sTotalCmp->setName("Суммарный потребный момент (столбец P)");
        sTotalCmp->setPen(QPen(QColor(0xC0, 0x39, 0x2B), 2.2));

        double gr        = res.gearRatio > 0.0 ? res.gearRatio : 1.0;
        double baseSpd   = res.baseSpeed;
        double nomTq     = res.nominalTorque;
        double ovlFactor = 1.0 + res.overload / 100.0;

        // Суммарный потребный момент на валу двигателя = momentTotal / gearRatio (Excel столбец P)
        double yTotalMax = 0.0;
        for (int i = 0; i < res.rows.size(); i += step) {
            const ResultRow& r = res.rows[i];
            double mMotor = r.momentTotal / gr;
            sTotalCmp->append(r.motorRpm, mMotor);
            yTotalMax = std::max(yTotalMax, mMotor);
        }

        // Диапазон X: 0 до maxSpeed * 1.15
        double maxSpd    = res.maxSpeed > 0.0 ? res.maxSpeed : baseSpd;
        double xAxisMax  = res.maxSpeed * 1.15;

        // Характеристика двигателя с ОВЛ (Excel столбец E = nomTq × OVL) и
        // номинальная без ОВЛ (Excel столбец C = nomTq):
        // - плато до baseSpeed
        // - гипербола от baseSpeed до maxSpeed
        // - плато выше maxSpeed (clamp)
        double yMotorMax = nomTq * ovlFactor;
        for (double rpm = 0.0; rpm <= xAxisMax; rpm += 1.0) {
            double effRpm = std::min(rpm, maxSpd);
            double avail  = (effRpm <= baseSpd) ? nomTq : nomTq * baseSpd / effRpm;
            sMotorCmp->append(rpm, avail * ovlFactor);  // с ОВЛ
            sNomCmp->append(rpm, avail);                 // номинал без ОВЛ
        }

        allChart->addSeries(sMotorCmp);
        allChart->addSeries(sNomCmp);
        allChart->addSeries(sTotalCmp);
        allChart->createDefaultAxes();

        // Явные диапазоны осей: Y до 115% от максимального
        double yAxisMax = std::max(yMotorMax, yTotalMax) * 1.15;
        auto* axX = qobject_cast<QValueAxis*>(allChart->axes(Qt::Horizontal).first());
        auto* axY = qobject_cast<QValueAxis*>(allChart->axes(Qt::Vertical).first());
        if (axX) { axX->setTitleText("Скорость вала двигателя, об/мин"); axX->setLabelFormat("%.0f"); axX->setRange(0.0, xAxisMax); }
        if (axY) { axY->setTitleText("Момент на валу двигателя, кН·м");  axY->setLabelFormat("%.1f"); axY->setRange(0.0, yAxisMax); }

        chartViewAll->setChart(allChart);
        chartViewAll->setMinimumHeight(400);
    }

    // ── Индивидуальные чарты ──────────────────────────────────────────────
    buildChart(chartViewInertia,  "Момент инерции рулона",
               sInertia,  QColor(0x16, 0xA0, 0x85), "кН·м");
    buildChart(chartViewTension,  "Момент натяжения",
               sTension,  QColor(0x27, 0x6A, 0xB5), "кН·м");
    buildChart(chartViewBend,     "Момент изгиба",
               sBend,     QColor(0x27, 0xAE, 0x60), "кН·м");
    buildChart(chartViewFriction, "Момент трения",
               sFriction, QColor(0xE6, 0x7E, 0x22), "кН·м");
    buildChart(chartViewDynamic,  "Динамический момент",
               sDynamic,  QColor(0x8E, 0x44, 0xAD), "кН·м");
    buildChart(chartViewTotal,    "Суммарный момент",
               sTotal,    QColor(0xC0, 0x39, 0x2B), "кН·м");

    // ── График оборотов ────────────────────────────────────────────────────
    {
        auto* chart = new QChart;
        chart->setTitle("Обороты, об/мин");
        chart->setAnimationOptions(QChart::NoAnimation);
        chart->legend()->setAlignment(Qt::AlignRight);
        chart->legend()->show();
        chart->setMargins(QMargins(4, 4, 4, 4));
        sDrum->setName("Барабан");
        sMotor->setName("Двигатель");
        chart->addSeries(sDrum);
        chart->addSeries(sMotor);
        applyAxes(chart, "об/мин");
        auto* axY = qobject_cast<QValueAxis*>(chart->axes(Qt::Vertical).first());
        if (axY) axY->setLabelFormat("%.0f");
        chartViewRpm->setChart(chart);
    }
}
