#include "calculator.h"

#include <cmath>
#include <algorithm>

static constexpr double PI = 3.14159265358979323846;

// ────────────────────────────────────────────────────────────────────────────
// Максимальный момент двигателя (с перегрузкой) при заданных оборотах
// ────────────────────────────────────────────────────────────────────────────
double Calculator::motorMaxTorque(double motorRpm, double nomTorque,
                                  double baseRpm, double overloadPct)
{
    double avail = (motorRpm <= baseRpm)
                   ? nomTorque
                   : nomTorque * baseRpm / motorRpm;
    return avail * (1.0 + overloadPct / 100.0);
}

// ────────────────────────────────────────────────────────────────────────────
// Основной расчёт
// Логика воспроизводит формулы из Excel (лист "Барабан ММК 12")
// ────────────────────────────────────────────────────────────────────────────
CalculationResult Calculator::calculate(const WinderParams& p)
{
    CalculationResult result;

    // --- Валидация ---
    if (p.drumRadius     <= 0 || p.maxCoilRadius <= p.drumRadius ||
        p.stripThickness <= 0 || p.stripWidth    <= 0 ||
        p.stripSpeed     <= 0 || p.timeStep      <= 0)
    {
        result.errorMessage = "Ошибка: некорректные входные параметры.";
        return result;
    }

    // --- Номинальный момент двигателя, кН*м  (формула Excel: ROUND(P/(n*2π/60)*drives, 1)) ---
    double nomTorque = std::round(
        p.motorPower * 1000.0
        / (p.baseSpeed * 2.0 * PI / 60.0)
        * p.numDrives
        / 1000.0 * 10.0) / 10.0;
    result.nominalTorque = nomTorque;

    const double dt  = p.timeStep;
    const double h   = p.stripThickness;  // мм
    const double b   = p.stripWidth;      // м
    const double v   = p.stripSpeed;      // м/с
    const double R0  = p.drumRadius;      // мм

    // --- Прогон 1: геометрия и кинематика ---
    // Накапливаем время, длину, радиус рулона, обороты барабана и двигателя

    // Оценка кол-ва шагов
    int estN = static_cast<int>(
        (p.maxCoilRadius * p.maxCoilRadius - R0 * R0)
        * PI / (h * 1000.0 * v * dt)) + 50;

    QVector<double> tv, Lv, Rv, nd_v, nm_v;
    tv.reserve(estN);
    Lv.reserve(estN);
    Rv.reserve(estN);
    nd_v.reserve(estN);
    nm_v.reserve(estN);

    double L  = 0.0;
    double t  = 0.0;
    double Rc = R0;

    while (Rc < p.maxCoilRadius) {
        double n_drum  = v * 1000.0 * 60.0 / (2.0 * PI * Rc);  // об/мин
        double n_motor = n_drum * p.gearRatio;

        tv.append(t);
        Lv.append(L);
        Rv.append(Rc);
        nd_v.append(n_drum);
        nm_v.append(n_motor);

        t  += dt;
        L  += v * dt;
        Rc  = std::sqrt(R0 * R0 + L * h * 1000.0 / PI);
    }

    const int N = tv.size();
    if (N < 6) {
        result.errorMessage = "Слишком мало шагов. Увеличьте максимальный радиус или уменьшите шаг.";
        return result;
    }

    // --- Прогон 2: ускорения и моменты ---
    result.rows.resize(N);

    double maxRequired = 0.0;

    for (int i = 0; i < N; i++) {
        ResultRow& row = result.rows[i];

        row.time       = tv[i];
        row.tension    = p.tension;
        row.stripSpeed = v;
        row.drumRpm    = nd_v[i];
        row.motorRpm   = nm_v[i];
        row.length     = Lv[i];
        row.coilRadius = Rv[i];

        // Накопленные обороты барабана (трапеции)
        row.revolutions = (i == 0) ? 0.0
            : result.rows[i-1].revolutions + (nd_v[i] + nd_v[i-1]) / 2.0 * dt / 60.0;

        // Масса рулона
        double G_coil = 9.8 * Lv[i] * (h / 1000.0) * b * p.density / 1000.0;  // кН
        double M_coil = G_coil / 9.8 * 1000.0;                                  // кг
        double J_coil = 0.5 * M_coil * (R0 * R0 + Rv[i] * Rv[i]) / 1.0e6;     // кг*м²

        row.coilWeight  = G_coil;
        row.coilMass    = M_coil;
        row.coilInertia = J_coil;

        // Момент натяжения:  R_коил * b * σ * h / 1000
        row.momentTension = Rv[i] * b * p.tension * h / 1000.0;

        // Момент изгиба: h²·b·σт/4000 * (−0.000167·2·R + 0.933333)
        row.momentBend = h * h * b * p.yieldStrength / 4000.0
                         * (-0.000167 * Rv[i] * 2.0 + 0.933333);

        // Момент трения: μ·(Gб+Gв+Gр)·d_tr/2/1000
        row.momentFriction = p.frictionCoeff
                             * (p.drumWeight + p.shaftWeight + G_coil)
                             * p.frictionDiam / 2.0 / 1000.0;

        // Ускорение по формуле Excel:
        //   V[i] = (n_drum[i+3] - n_drum[i-1]) / (4·dt) / 60 * π,  для i ≥ 1
        //   V[0] = 0
        double accel = 0.0;
        if (i >= 1) {
            int iA = std::max(0,   i - 1);
            int iB = std::min(N-1, i + 3);
            double span = tv[iB] - tv[iA];
            if (span > 0.0)
                accel = (nd_v[iB] - nd_v[iA]) / span / 60.0 * PI;
        }
        row.acceleration   = accel;
        row.momentDynamic  = accel * (J_coil + p.drumInertia) / 1000.0;

        // Суммарный момент
        row.momentTotal = row.momentDynamic
                        + row.momentFriction
                        + row.momentBend
                        + row.momentTension;

        // Момент двигателя (на выходном валу, т.е. / gearRatio для справки)
        row.motorTorqueMax   = motorMaxTorque(nm_v[i], nomTorque,
                                              p.baseSpeed, p.overload);
        row.motorTorqueAvail = row.motorTorqueMax / (1.0 + p.overload / 100.0);

        if (row.momentTotal > maxRequired)
            maxRequired = row.momentTotal;
    }

    // Проверка: достаточно ли момента (сравниваем с максимальным доступным)
    // momentTotal — момент на барабане; делим на передаточное отношение для сравнения с двигателем
    double maxRequiredOnMotor = maxRequired / p.gearRatio;
    double maxMotorAvail      = result.rows[0].motorTorqueMax; // макс. в начале (мин. обороты)

    result.maxRequiredTorque = maxRequired;
    result.finalStripLength  = Lv.last();
    result.finalCoilWeight   = result.rows.last().coilWeight;
    result.finalCoilRadius   = result.rows.last().coilRadius;
    result.totalTime         = tv.last();
    result.gearRatio         = p.gearRatio;
    result.baseSpeed         = p.baseSpeed;
    result.maxSpeed          = p.maxSpeed;
    result.overload          = p.overload;
    result.torqueOk          = (maxRequiredOnMotor <= maxMotorAvail);

    return result;
}
