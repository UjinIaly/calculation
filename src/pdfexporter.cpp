#include "pdfexporter.h"

#include <QPrinter>
#include <QPainter>
#include <QPageLayout>
#include <QPageSize>
#include <QFont>
#include <QDateTime>
#include <QPixmap>
#include <QtCharts/QChartView>
#include <numeric>
#include <cmath>

// ─────────────────────────────────────────────────────────────────────────────
// Все координаты в ТОЧКАХ (1 pt = 1/72 дюйма).
// A4 landscape c полями 12 мм: рабочее поле ≈ 774 × 527 pt.
// ─────────────────────────────────────────────────────────────────────────────

// Константы вёрстки
namespace Layout {
    constexpr int margin   =  8;   // внутренний отступ контента от края поля, pt
    constexpr int rowH     = 17;   // высота строки параметра, pt
    constexpr int hdrH     = 22;   // высота заголовка таблицы, pt
    constexpr int tblRowH  = 13;   // высота строки таблицы данных, pt
    constexpr int titleH   = 42;   // высота блока с заголовком страницы, pt
    constexpr int gapH     = 10;   // вертикальный промежуток между секциями, pt
}

// ─────────────────────────────────────────────────────────────────────────────
// Вспомогательные функции рисования
// ─────────────────────────────────────────────────────────────────────────────
namespace {

// Устанавливает шрифт с заданными параметрами
// sizePt задаётся в типографских пунктах (= логических единицах при нашей системе координат).
// Используем setPixelSize, чтобы трансформация painter (setWindow/setViewport)
// не масштабировала шрифт дополнительно.
void setFont(QPainter& p, int sizePt, bool bold = false, bool italic = false)
{
    QFont f;
    f.setPixelSize(sizePt);   // 1 логическая единица = 1 pt → размер шрифта корректен
    f.setBold(bold);
    f.setItalic(italic);
    p.setFont(f);
}

// Заголовок страницы
void drawPageTitle(QPainter& p, int W, int y, const QString& text)
{
    setFont(p, 13, true);
    p.setPen(QColor(0x2a, 0x60, 0x99));
    p.drawText(QRect(0, y, W, Layout::titleH),
               Qt::AlignHCenter | Qt::AlignVCenter, text);
    p.setPen(QPen(QColor(0x2a, 0x60, 0x99), 1));
    p.drawLine(0, y + Layout::titleH - 2, W, y + Layout::titleH - 2);
}

// Заголовок секции (маленький)
void drawSectionTitle(QPainter& p, int x, int y, int w, const QString& text)
{
    setFont(p, 8, true);
    p.setPen(QColor(0x2a, 0x60, 0x99));
    p.fillRect(x, y, w, 16, QColor(0xE8, 0xF0, 0xF8));
    p.drawText(QRect(x + 4, y, w - 8, 16), Qt::AlignVCenter | Qt::AlignLeft, text);
}

// Строка параметра «Название  |  Значение»
// Возвращает новый y
int drawParamRow(QPainter& p, int x, int y, int w, const QString& label,
                 const QString& value, bool shaded)
{
    if (shaded) p.fillRect(x, y, w, Layout::rowH, QColor(0xF2, 0xF6, 0xFB));
    int split = (int)(w * 0.62);
    setFont(p, 8, false);
    p.setPen(Qt::black);
    p.drawText(QRect(x + 4, y, split - 8, Layout::rowH),
               Qt::AlignVCenter | Qt::AlignLeft, label);
    setFont(p, 8, true);
    p.drawText(QRect(x + split, y, w - split - 4, Layout::rowH),
               Qt::AlignVCenter | Qt::AlignRight, value);
    p.setPen(QPen(QColor(0xCC, 0xCC, 0xCC), 0.5));
    p.drawLine(x, y + Layout::rowH, x + w, y + Layout::rowH);
    return y + Layout::rowH;
}

// Заголовок таблицы данных
void drawTableHeader(QPainter& p, int x, int y, int totalW,
                     const QStringList& headers, const QVector<int>& widths)
{
    p.fillRect(x, y, totalW, Layout::hdrH, QColor(0x2a, 0x60, 0x99));
    setFont(p, 6, true);
    p.setPen(Qt::white);
    int cx = x;
    for (int c = 0; c < headers.size(); ++c) {
        p.drawText(QRect(cx + 1, y + 1, widths[c] - 2, Layout::hdrH - 2),
                   Qt::AlignCenter | Qt::AlignVCenter, headers[c]);
        cx += widths[c];
    }
}

// Строка таблицы данных
void drawTableRow(QPainter& p, int x, int y, int totalW,
                  const QStringList& cells, const QVector<int>& widths,
                  bool shaded, bool overflow)
{
    if (overflow)
        p.fillRect(x, y, totalW, Layout::tblRowH, QColor(0xFF, 0xCC, 0xCC));
    else if (shaded)
        p.fillRect(x, y, totalW, Layout::tblRowH, QColor(0xF5, 0xF5, 0xF5));

    setFont(p, 6, false);
    p.setPen(Qt::black);
    int cx = x;
    for (int c = 0; c < cells.size() && c < widths.size(); ++c) {
        p.drawText(QRect(cx + 1, y, widths[c] - 2, Layout::tblRowH),
                   Qt::AlignCenter | Qt::AlignVCenter, cells[c]);
        cx += widths[c];
    }
    p.setPen(QPen(QColor(0xCC, 0xCC, 0xCC), 0.5));
    p.drawLine(x, y + Layout::tblRowH, x + totalW, y + Layout::tblRowH);
}

} // namespace

// ─────────────────────────────────────────────────────────────────────────────
// Главный метод экспорта
// ─────────────────────────────────────────────────────────────────────────────
bool PdfExporter::exportPdf(const QString& filePath,
                             const WinderParams& prm,
                             const CalculationResult& res,
                             QChartView* chartAll,
                             const QList<QChartView*>& momentCharts,
                             QChartView* chartRpm)
{
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(filePath);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageOrientation(QPageLayout::Landscape);
    printer.setPageMargins(QMarginsF(12, 12, 12, 12), QPageLayout::Millimeter);

    QPainter painter;
    if (!painter.begin(&printer)) return false;

    // Логическая система координат — ТОЧКИ (pt), независимо от DPI принтера.
    // paintRect возвращает прямоугольник со смещением (= отступы полей).
    // Нам нужны только РАЗМЕРЫ: логическое окно всегда начинается с (0,0).
    QRectF paintRectF = printer.pageLayout().paintRect(QPageLayout::Point);
    const int W = qRound(paintRectF.width());
    const int H = qRound(paintRectF.height());

    // Устанавливаем логическое окно с origin (0,0):
    //   logical (0,0)   → device (0,0) = левый-верхний угол печатной области
    //   logical (W,H)   → device (devW,devH) = правый-нижний угол
    // setPixelSize(N) при этой трансформации даёт шрифт ровно N логических единиц,
    // т.е. N типографских пунктов в итоговом PDF.
    auto setupWindow = [&]() {
        painter.setWindow(QRect(0, 0, W, H));
        painter.setViewport(QRect(0, 0, painter.device()->width(),
                                          painter.device()->height()));
    };
    setupWindow();

    auto newPage = [&]() {
        printer.newPage();
        setupWindow();
    };

    auto fmt  = [](double v, int d = 1) { return QString::number(v, 'f', d); };
    auto fmti = [](int v)               { return QString::number(v); };

    // ════════════════════════════════════════════════════════════════════════
    // Страница 1 — Входные параметры и итоги
    // ════════════════════════════════════════════════════════════════════════
    {
        int y = Layout::margin;
        drawPageTitle(painter, W, y, "Расчёт моталки");
        y += Layout::titleH + 2;

        // Дата
        setFont(painter, 8, false, true);
        painter.setPen(Qt::darkGray);
        painter.drawText(QRect(0, y, W, 14), Qt::AlignHCenter,
                         "Дата: " + QDateTime::currentDateTime()
                                            .toString("dd.MM.yyyy  HH:mm"));
        y += 18;

        // Два столбца параметров
        const int gap   = 10;
        const int colW  = (W - gap) / 2;

        struct Param { QString label, value; };

        QList<Param> left = {
            {"Мощность двигателя",        fmt(prm.motorPower, 0) + " кВт"},
            {"Количество приводов",       fmti(prm.numDrives)},
            {"Базовая скорость",          fmt(prm.baseSpeed, 0) + " об/мин"},
            {"Макс. скорость",            fmt(prm.maxSpeed, 0) + " об/мин"},
            {"Перегрузка",                fmt(prm.overload, 1) + " %"},
            {"Передаточное отношение",    fmt(prm.gearRatio, 2)},
            {"Номинальный момент",        fmt(res.nominalTorque, 1) + " кН·м"},
            {"Радиус барабана",           fmt(prm.drumRadius, 0) + " мм"},
            {"Вес барабана",              fmt(prm.drumWeight, 1) + " кН"},
            {"Вес вала",                  fmt(prm.shaftWeight, 1) + " кН"},
            {"Момент инерции барабана",   fmt(prm.drumInertia, 0) + " кг·м²"},
        };
        QList<Param> right = {
            {"Толщина полосы",            fmt(prm.stripThickness, 1) + " мм"},
            {"Ширина полосы",             fmt(prm.stripWidth, 2) + " м"},
            {"Скорость полосы",           fmt(prm.stripSpeed, 2) + " м/с"},
            {"Натяжение",                 fmt(prm.tension, 1) + " МПа"},
            {"Предел текучести (σт)",     fmt(prm.yieldStrength, 0) + " МПа"},
            {"Плотность стали",           fmt(prm.density, 0) + " кг/м³"},
            {"Коэффициент трения",        fmt(prm.frictionCoeff, 4)},
            {"Диаметр трения",            fmt(prm.frictionDiam, 0) + " мм"},
            {"Макс. радиус рулона",       fmt(prm.maxCoilRadius, 0) + " мм"},
            {"Шаг по времени",            fmt(prm.timeStep, 3) + " с"},
        };

        // Заголовки колонок
        drawSectionTitle(painter, 0,         y, colW, "Двигатель и барабан");
        drawSectionTitle(painter, colW + gap, y, colW, "Полоса и условия");
        y += 18;

        int yL = y, yR = y;
        for (int i = 0; i < left.size();  ++i)
            yL = drawParamRow(painter, 0, yL, colW, left[i].label, left[i].value, i%2==0);
        for (int i = 0; i < right.size(); ++i)
            yR = drawParamRow(painter, colW + gap, yR, colW, right[i].label, right[i].value, i%2==0);

        y = std::max(yL, yR) + Layout::gapH;

        // Итоги расчёта
        drawSectionTitle(painter, 0, y, W, "Результаты расчёта");
        y += 18;

        double motorOvlTorq = res.rows.isEmpty() ? 0.0 : res.rows.first().motorTorqueMax;
        QString statusText  = res.torqueOk ? "✓ Момент достаточен" : "✗ Момент НЕДОСТАТОЧЕН";
        QColor  statusColor = res.torqueOk ? QColor(0xD4, 0xED, 0xDA) : QColor(0xF8, 0xD7, 0xDA);

        QList<Param> sumList = {
            {"Длина полосы в рулоне",          fmt(res.finalStripLength, 1) + " м"},
            {"Конечный радиус рулона",         fmt(res.finalCoilRadius, 0) + " мм"},
            {"Вес готового рулона",            fmt(res.finalCoilWeight, 2) + " кН"},
            {"Время намотки",                  fmt(res.totalTime, 1) + " с"},
            {"Макс. момент на барабане",       fmt(res.maxRequiredTorque, 2) + " кН·м"},
            {"Макс. момент на двигателе",      fmt(res.maxRequiredTorque/prm.gearRatio, 2) + " кН·м"},
            {"Момент двиг. с перегрузкой",     fmt(motorOvlTorq, 2) + " кН·м"},
            {"Статус",                         statusText},
        };

        const int sumCols = 4;
        const int sumColW = W / sumCols;
        const int sumRowH = Layout::rowH + 4;

        for (int i = 0; i < sumList.size(); ++i) {
            int cx = (i % sumCols) * sumColW;
            int cy = y + (i / sumCols) * (sumRowH + 2);

            bool isStatus = (i == sumList.size() - 1);
            QColor bg = isStatus ? statusColor
                                 : (i % 2 == 0 ? QColor(0xF2, 0xF6, 0xFB) : Qt::white);
            painter.fillRect(cx, cy, sumColW - 3, sumRowH, bg);

            // Рамка
            painter.setPen(QPen(QColor(0xCC, 0xCC, 0xCC), 0.5));
            painter.drawRect(cx, cy, sumColW - 3, sumRowH);

            // Подпись (мелко)
            setFont(painter, 7, false, true);
            painter.setPen(Qt::darkGray);
            painter.drawText(QRect(cx + 4, cy + 2, sumColW - 8, sumRowH / 2 - 2),
                             Qt::AlignBottom | Qt::AlignLeft, sumList[i].label);

            // Значение
            setFont(painter, 9, true);
            painter.setPen(isStatus && !res.torqueOk ? Qt::darkRed : Qt::black);
            painter.drawText(QRect(cx + 4, cy + sumRowH / 2, sumColW - 8, sumRowH / 2),
                             Qt::AlignVCenter | Qt::AlignLeft, sumList[i].value);
        }
    }

    // ════════════════════════════════════════════════════════════════════════
    // Страница 2 — Совмещённый график всех моментов
    // ════════════════════════════════════════════════════════════════════════
    newPage();
    if (chartAll) {
        drawPageTitle(painter, W, Layout::margin,
                      "M = f(n): момент двигателя и суммарный момент [кН·м]");
        int chartY = Layout::margin + Layout::titleH + 4;
        QPixmap pm = chartAll->grab();
        painter.drawPixmap(QRect(0, chartY, W, H - chartY - Layout::margin), pm);
    }

    // ════════════════════════════════════════════════════════════════════════
    // Страница 3 — Индивидуальные графики (2×3)
    // ════════════════════════════════════════════════════════════════════════
    newPage();
    {
        drawPageTitle(painter, W, Layout::margin, "Графики моментов [кН·м]");
        int gridY  = Layout::margin + Layout::titleH + 4;
        int gridH  = H - gridY - Layout::margin;
        int cellW  = W / 3;
        int cellH  = gridH / 2;

        for (int idx = 0; idx < momentCharts.size() && idx < 6; ++idx) {
            if (!momentCharts[idx]) continue;
            QRect cell((idx % 3) * cellW,
                       gridY + (idx / 3) * cellH,
                       cellW - 2, cellH - 2);
            painter.drawPixmap(cell, momentCharts[idx]->grab());
        }
    }

    // ════════════════════════════════════════════════════════════════════════
    // Страница 4 — Обороты
    // ════════════════════════════════════════════════════════════════════════
    newPage();
    if (chartRpm) {
        drawPageTitle(painter, W, Layout::margin,
                      "Обороты барабана и двигателя [об/мин]");
        int chartY = Layout::margin + Layout::titleH + 4;
        QPixmap pm = chartRpm->grab();
        painter.drawPixmap(QRect(0, chartY, W, H - chartY - Layout::margin), pm);
    }

    // ════════════════════════════════════════════════════════════════════════
    // Страницы 5+ — Таблица результатов
    // ════════════════════════════════════════════════════════════════════════
    newPage();
    {
        const QStringList headers = {
            "t\nс", "v\nм/с", "n бар.\nоб/мин", "n дв.\nоб/мин",
            "L\nм", "R рул.\nмм", "G рул.\nкН", "J рул.\nкг·м²",
            "Mнат.\nкН·м", "Mизг.\nкН·м", "Mтр.\nкН·м",
            "Mдин.\nкН·м", "Mсум.\nкН·м",
            "Mдв.тр.\nкН·м", "Mдв.доп.\nкН·м"
        };

        const int N   = headers.size();
        const int cw  = W / N;
        QVector<int> colWidths(N, cw);
        const int totalW = cw * N;

        int printEvery = std::max(1, (int)(res.rows.size() / 500));

        drawPageTitle(painter, W, Layout::margin, "Таблица результатов расчёта");
        int y = Layout::margin + Layout::titleH + 4;

        drawTableHeader(painter, 0, y, totalW, headers, colWidths);
        y += Layout::hdrH;

        int rowIdx = 0;
        for (int i = 0; i < res.rows.size(); i += printEvery) {
            if (y + Layout::tblRowH > H - Layout::margin) {
                newPage();
                y = Layout::margin;
                drawTableHeader(painter, 0, y, totalW, headers, colWidths);
                y += Layout::hdrH;
                rowIdx = 0;
            }

            const ResultRow& r = res.rows[i];
            double reqMotor = (prm.gearRatio > 0) ? r.momentTotal / prm.gearRatio : 0.0;
            bool overflow   = (reqMotor > r.motorTorqueMax);

            auto f1 = [](double v) { return QString::number(v, 'f', 1); };
            auto f2 = [](double v) { return QString::number(v, 'f', 2); };
            auto f3 = [](double v) { return QString::number(v, 'f', 3); };

            QStringList cells = {
                f2(r.time),       f3(r.stripSpeed), f1(r.drumRpm),  f1(r.motorRpm),
                f2(r.length),     f1(r.coilRadius), f3(r.coilWeight), f1(r.coilInertia),
                f2(r.momentTension), f2(r.momentBend), f3(r.momentFriction),
                f3(r.momentDynamic), f2(r.momentTotal),
                f2(reqMotor),     f2(r.motorTorqueMax)
            };

            drawTableRow(painter, 0, y, totalW, cells, colWidths,
                         rowIdx % 2 == 1 && !overflow, overflow);
            y += Layout::tblRowH;
            ++rowIdx;
        }

        // Сноска
        y += 4;
        setFont(painter, 7, false, true);
        painter.setPen(Qt::darkGray);
        painter.drawText(QRect(0, y, W, 14),
                         QString("Показана каждая %1-я строка. Всего строк в расчёте: %2.")
                         .arg(printEvery).arg(res.rows.size()));
    }

    painter.end();
    return true;
}
