#ifndef     COUPLING_OPERATING_ROD_H
#define     COUPLING_OPERATING_ROD_H

#include    "device.h"

//------------------------------------------------------------------------------
// Расцепной рычаг для автосцепки
//------------------------------------------------------------------------------
class DEVICE_EXPORT OperatingRod : public Device
{
public:

    /// Конструктор
    OperatingRod(QObject* parent = nullptr);

    /// Деструктор
    virtual ~OperatingRod();

    /// Legacy
    void setKeySymbol(std::uint16_t key_symbol);

    void step(double t, double dt) override;

    /// Расцепить, затем автоматически сбросить (расцепление натянутых сцепок невозможно)
    void uncouple();

    /// Расцепить (в т.ч. игнорируя натяжение сцепки) и зафиксировать расцепленным
    void uncoupleFix();

    /// Сбросить и закрепить рычаг
    void reset();

    /// Установить состояние расцепного рычага через IOController.
    /// (0 - сбросить и закрепить, 1 - нейтраль,
    /// 2 - расцепить, при удержании зафиксировать, а также проигнорировать натяжение сцепок)
    void setExternalState(int command);

    /// Задать усилия в сцепке, Н
    void setCouplingForce(double force);

    /// Получить положение расцепного рычага:
    /// от 1.0 (нормальное), 0.0 (натянутая цепочка) до -1.0 (расцепляющее)
    double getOperatingState() const;

    /// Получить сигнал для анимации расцепного рычага:
    /// 0.0f - закреплён,
    /// 1.0f - нормальное,
    /// 2.0f - натянутая цепочка,
    /// 3.0f - расцепление,
    /// 4.0f - зафиксирован
    float getRodState() const;

    /// Признак поворота расцепного рычага до положения натянутой цепочки
    bool isStretched() const;

    /// Признак поворота расцепного рычага до расцепляющего положения
    bool isUncoupled() const;

    /// Признак фиксации расцепного рычага в расцепляющем положении
    bool isFixedUncoupled() const;

protected:

    /// Legacy
    std::uint16_t key_symbol_operate = KEY_Undefined;

    enum { ROD_STATE = 0 }; ///< y[0] - текущее состояние рычага

    enum State : std::uint8_t {
        PROTECTED = 0,  ///< Рычаг в нормальном положении, анимация закрепления от случайного поворота
        NORMAL,         ///< Рычаг в нормальном положении, снят с закрепления
        STRETCHED,      ///< Рычаг в положении натянутой цепочки
        UNCOUPLE,       ///< Рычаг в расцепляющем положении
        UNCOUPLE_FIXED  ///< Рычаг в зафиксирован в расцепляющем положении
    } state = PROTECTED;

    /// Управляющая команда сбросить и закрепить рычаг
    bool prev_command_reset = false;

    /// Управляющая команда расцепить, затем зафиксировать рычаг
    bool prev_command_uncouple = false;

    /// Игнорирование натянутых сцепок
    bool ignore_coupling_force = false;

    /// Усилие в сцепке
    double coupling_force = 0.0;

    /// Максимальное усилие в сцепке, при котором возможно управление сцепным устройством, Н
    double max_operating_force = Physics::ZERO;

    /// Время движения расцепного рычага между положениями, с
    double motion_time = 0.5;

    void ode_system(const state_vector_t& Y, state_vector_t& dYdt, double t) override;

    /// Загрузка параметров из конфигурационного файла
    void load_config(CfgReader& cfg) override;
};

#endif // COUPLING_OPERATING_ROD_H
