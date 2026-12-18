#ifndef     JOINT_COUPLING_SA3_H
#define     JOINT_COUPLING_SA3_H

#include    "device-joint.h"

#include    "coupling-data.h"
#include    "vec3.h"

enum
{
    NUM_CONNECTORS = 2,
    FWD = 0,
    BWD = 1
};

//------------------------------------------------------------------------------
// Соединение сцепок СА-3
//------------------------------------------------------------------------------
class JointCouplingSA3 : public Joint
{
public:

    /// Конструктор
    JointCouplingSA3();

    /// Деструктор
    ~JointCouplingSA3();

    /// Шаг симуляции
    void step(double t, double dt) override;

private:

    /// Состояние сцепок
    bool is_connected = false;

    /// Зазор в сцепном устройстве
    double delta = 0.011;

    /// Коэффициент трения поглощающего аппарата
    double f = 0.6;

    /// Упругость поглощающих аппаратов
    double c = 2.0e7;

    /// Максимальное сжатие поглощающих аппаратов
    double lambda = 0.09;

    /// Коэффициент потерь энергии на пластические деформации конструкций
    double fk = 0.5;

    /// Упругость конструкций после сжатия поглощающих аппаратов
    double ck = 5.0e8;

    /// Усилие до начала сжатия поглощающего аппарата
    double T0 = 5000.0;

    /// Деформация до начала сжатия поглощающего аппарата
    double dx_t0 = T0 / ck;

    /// Точка сцепления, куда стремятся повернуться сцепки
    dvec3 ref_coord = {0.0, 0.0, 0.0};

    /// Расчёт усилия в сцепке
    double calc_force(double ds, double dv);

    /// Загрузка параметров из конфига
    void load_config(CfgReader& cfg) override;
/*
    QString msg;
    Registrator *reg;
*/
};

#endif // JOINT_COUPLING_SA3_H
