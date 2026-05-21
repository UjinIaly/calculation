#pragma once

#include <QVector>
#include <QString>

// ─── Входные параметры ──────────────────────────────────────────────────────

struct WinderParams {
    // Двигатель
    double motorPower;       // кВт
    int    numDrives;        // кол-во приводов
    double baseSpeed;        // об/мин — базовая скорость
    double maxSpeed;         // об/мин — макс. скорость
    double overload;         // % — перегрузка
    double gearRatio;        // передаточное отношение

    // Барабан
    double drumRadius;       // мм  — радиус барабана
    double drumWeight;       // кН  — вес барабана
    double shaftWeight;      // кН  — вес вала
    double drumInertia;      // кг*м² — момент инерции вращ. частей

    // Полоса
    double stripThickness;   // мм   — толщина
    double stripWidth;       // м    — ширина
    double stripSpeed;       // м/с  — скорость (вводится вручную)
    double tension;          // МПа  — натяжение
    double yieldStrength;    // МПа  — предел текучести
    double density;          // кг/м³ — плотность стали

    // Трение
    double frictionCoeff;    // коэффициент трения
    double frictionDiam;     // мм   — диаметр трения

    // Условие остановки
    double maxCoilRadius;    // мм   — макс. внешний радиус рулона
    double timeStep;         // с    — шаг по времени (по умолчанию 0.05)
};

// ─── Строка результатов ─────────────────────────────────────────────────────

struct ResultRow {
    double time;              // с
    double tension;           // МПа — натяжение
    double stripSpeed;        // м/с — скорость полосы
    double drumRpm;           // об/мин — обороты барабана
    double motorRpm;          // об/мин — обороты двигателя
    double acceleration;      // рад/с²
    double length;            // м   — пройденная длина
    double revolutions;       // кол-во оборотов (нарастающий итог)
    double coilRadius;        // мм  — радиус рулона
    double coilWeight;        // кН  — вес рулона
    double coilMass;          // кг  — масса рулона
    double coilInertia;       // кг*м² — момент инерции рулона
    double momentTension;     // кН*м — момент натяжения
    double momentBend;        // кН*м — момент изгиба
    double momentFriction;    // кН*м — момент трения
    double momentDynamic;     // кН*м — динамический момент
    double momentTotal;       // кН*м — суммарный момент
    double motorTorqueAvail;  // кН*м — доступный момент двигателя (без ОВЛ)
    double motorTorqueMax;    // кН*м — доступный момент двигателя (с ОВЛ)
};

// ─── Итоговые результаты ─────────────────────────────────────────────────────

struct CalculationResult {
    QVector<ResultRow> rows;

    double nominalTorque;       // кН*м — номинальный момент двигателя
    double maxRequiredTorque;   // кН*м — максимальный потребный момент
    double finalStripLength;    // м    — длина полосы в рулоне
    double finalCoilWeight;     // кН   — вес готового рулона
    double finalCoilRadius;     // мм   — конечный радиус рулона
    double totalTime;           // с    — общее время намотки
    double gearRatio;           // передаточное отношение (для пересчёта в chart)
    double baseSpeed;           // об/мин — базовая скорость двигателя
    double maxSpeed;            // об/мин — максимальная скорость двигателя
    double overload;            // %      — перегрузка двигателя
    bool   torqueOk;            // достаточен ли момент двигателя

    QString errorMessage;       // непустая строка при ошибке
};

// ─── Класс расчёта ───────────────────────────────────────────────────────────

class Calculator
{
public:
    static CalculationResult calculate(const WinderParams& p);

private:
    // Максимальный доступный момент на выходном валу (с учётом перегрузки)
    static double motorMaxTorque(double motorRpm, double nomTorque,
                                 double baseRpm, double overloadPct);
};
