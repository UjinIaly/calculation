#pragma once

#include <QString>
#include <QList>
#include <QtCharts/QChartView>
#include "calculator.h"
#include "materials.h"

class PdfExporter
{
public:
    // Экспортирует расчёт в PDF-файл.
    // momentCharts — список из 6 чартов (инерция, натяжение, изгиб, трение, дин., суммарный)
    // chartRpm     — график оборотов
    bool exportPdf(const QString& filePath,
                   const WinderParams& params,
                   const CalculationResult& result,
                   QChartView* chartAll,
                   const QList<QChartView*>& momentCharts,
                   QChartView* chartRpm);
};
