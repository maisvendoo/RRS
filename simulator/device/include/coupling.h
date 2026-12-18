#ifndef     COUPLING_H
#define     COUPLING_H

#include    "device.h"
#include    "vec3.h"

#include    "coupling-data.h"

//------------------------------------------------------------------------------
// Сцепное устройство
//------------------------------------------------------------------------------
class DEVICE_EXPORT Coupling : public Device
{
public:

    /// Конструктор
    Coupling(QObject *parent = nullptr);

    /// Деструктор
    ~Coupling();

    /// Соединить сцепки
    virtual void couple();

    /// Разъединить сцепки
    virtual void uncouple();

    /// Управление сцепкой, по умолчанию: > 0 - сцепить, < 0 - расцепить
    virtual void setCouplingOperatingState(double state);

    /// Задать координату положения оси сцепки на треке пути, м
    void setCoord(double value);

    /// Задать скорость движения сцепки на треке пути, м/с
    void setVelocity(double value);

    /// Задать длину корпуса сцепки (от точки крепления до оси сцепления), м
    void setLength(double value);

    /// Задать точку оси сцепления (обычно вправо 0.0, вперёд length/2, вверх 1.05),
    /// в локальных координатах подвижной единицы (считая что сцепка спереди), м
    void setCouplingAxisPosition(const dvec3 position);

    /// Задать положение подвижной единицы и векторы (вправо, вперёд, вверх)
    /// её локальных координат в мировом пространстве (для сцепки сзади следует
    /// задать векторы влево и назад, т.е. right и orth со знаком минус), м
    void setVehiclePosition(const dvec3 position,
                            const dvec3 vector_right,
                            const dvec3 vector_orth,
                            const dvec3 vector_up);

    /// Состояние сцепки
    bool isCoupled() const;

    /// Получить тяговое усилие на сцепке в данный момент, Н
    virtual double getCurrentForce() const;

    /// Получить зазор в сцепках в данный момент, м
    virtual double getCurrentDelta() const;

    /// Получить смещение сцепки и поглощающего аппарата в данный момент, м
    virtual double getCurrentShift() const;

    /// Получить отклонение сцепки в сторону соседней, для анимации:
    /// <0 - влево, 0 - по центру, >0 - вправо, радиан
    virtual float getSideAngle() const;

    /// Получить отклонение сцепки в сторону соседней, для анимации:
    /// от 0.0f - максимально влево, 1.0f - по центру, до 2.0f - максимально вправо
    virtual float getSideAngleState() const;

    /// Получить продольное смещение сцепки к соседней, для анимации, м
    virtual float getShift() const;

    dvec3 getConnectionPoint() const;

    virtual void step(double t, double dt) override;

protected:

    /// Флаг вызова команд управления сцепкой
    bool is_ref_state_command;

    /// Длина корпуса сцепки (от точки крепления до оси сцепления), м
    double body_length = 0.832;

    /// Вектор от точки крепления сцепки к точке соединения с соседней
    dvec3 v_coupling = {0.0, 0.0, 0.0};

    /// Вектор поперечной оси подвижной единицы
    dvec3 v_right = {1.0, 0.0, 0.0};

    /// Вектор продольной оси подвижной единицы
    dvec3 v_orth = {0.0, 1.0, 0.0};

    /// Вектор вертикальной оси подвижной единицы
    dvec3 v_up = {0.0, 0.0, 1.0};

    /// Точка оси сцепления (обычно вправо 0.0, вперёд length/2, вверх 1.05),
    /// в локальных координатах подвижной единицы (считая что сцепка спереди), м
    dvec3 axis_pos = {0.0, 0.0, 1.05};

    /// Отклонение сцепки в сторону соседней, для анимации, радиан
    float side_angle = 0.0f;

    /// Продольное смещение сцепки к соседней, для анимации, м
    float body_shift = 0.0f;

    /// Максимальный угол отклонения сцепки, радиан
    float max_side_angle = 10.0f / 180.0f * Physics::PI;

    /// Расчёт углов к соседней сцепке, для анимации
    void calcAngles();

    /// Сброс углов для анимации
    void resetAngles();

    virtual void ode_system(const state_vector_t& Y,
                            state_vector_t& dYdt,
                            double t) override;

    /// Загрузка параметров из конфигурационного файла
    virtual void load_config(CfgReader& cfg) override;

};

#endif // COUPLING_H
