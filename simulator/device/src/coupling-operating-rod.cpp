#include    "coupling-operating-rod.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
OperatingRod::OperatingRod(QObject* parent) : Device(parent)
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
OperatingRod::~OperatingRod()
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void OperatingRod::setKeySymbol(std::uint16_t key_symbol)
{
    key_symbol_operate = key_symbol;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void OperatingRod::step(double t, double dt)
{
    Device::step(t, dt);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void OperatingRod::uncouple()
{
    if (state < UNCOUPLE)
        state = UNCOUPLE;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void OperatingRod::uncoupleFix()
{
    state = UNCOUPLE_FIXED;
    ignore_coupling_force = true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void OperatingRod::reset()
{
    state = PROTECTED;
    ignore_coupling_force = false;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void OperatingRod::setExternalState(int command)
{
    // Воспроизводим логику для прямого управления с клавиатуры
    // Legacy
    if (pressed_keys && !pressed_keys->empty())
    {
        if ((getKeyState(*pressed_keys, key_symbol_operate) && isModifier(*pressed_keys, MODIFIER_Control)))
        {
            command = 0;
        }
        else
        {
            if ((getKeyState(*pressed_keys, key_symbol_operate) && isModifier(*pressed_keys, MODIFIER_Shift)))
            {
                command = 2;
            }
        }
    }


    command = std::clamp(command, 0, 2);

    // Выполняем команду: сбросить и закрепить рычаг
    if (command == 0)
    {
        prev_command_uncouple = false;

        if (!prev_command_reset)
        {
            // Команда сбросить рычаг от пользователя
            prev_command_reset = true;
            reset();
        }
        return;
    }

    prev_command_reset = false;

    // Выполняем команду: расцепить
    if (command == 2)
    {
        if (!prev_command_uncouple)
        {
            // Команда расцепить от пользователя
            prev_command_uncouple = true;

            if (getY(ROD_STATE) > static_cast<double>(STRETCHED))
            {
                // Уже точно расцепляем - фиксируем
                uncoupleFix();
            }
            else
            {
                // Расцепляем
                uncouple();
            }
            return;
        }
        if (isUncoupled())
        {
            // Удержание команды, когда уже расцепили - фиксируем
            uncoupleFix();
            return;
        }
        if (isStretched())
        {
            // Удержание команды, когда уже натянули цепочку - игнорируем натяжение сцепок
            ignore_coupling_force = true;
        }
        return;
    }

    prev_command_uncouple = false;

    if (isFixedUncoupled())
    {
        return;
    }

    if (isUncoupled())
    {
        // Сбрасываем рычаг после расцепления, если не зафиксировали
        reset();
        return;
    }

    if (isStretched() && (coupling_force > max_operating_force) && !ignore_coupling_force)
    {
        // Сбрасываем рычаг после натягивания цепочки, если расцепление невозможно
        reset();
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void OperatingRod::setCouplingForce(double force)
{
    coupling_force = force;
}

//----------------------------------------------------------------------------
//
//----------------------------------------------------------------------------
double OperatingRod::getOperatingState() const
{
    // Преобразуем диапазон от натягивания цепочки до полного поворота рычага на расцепление
    // в команды для сцепки, от 0.0 - нейтральное управление до -1.0 - команда расцепить
    return std::clamp(static_cast<double>(STRETCHED) - getY(ROD_STATE), -1.0, 0.0);
}

//----------------------------------------------------------------------------
//
//----------------------------------------------------------------------------
float OperatingRod::getRodState() const
{
    return static_cast<float>(getY(ROD_STATE));
}

//----------------------------------------------------------------------------
//
//----------------------------------------------------------------------------
bool OperatingRod::isStretched() const
{
    return ( (getY(ROD_STATE) - static_cast<double>(STRETCHED)) > -Physics::ZERO );
}

//----------------------------------------------------------------------------
//
//----------------------------------------------------------------------------
bool OperatingRod::isUncoupled() const
{
    return ( (getY(ROD_STATE) - static_cast<double>(UNCOUPLE)) > -Physics::ZERO );
}

//----------------------------------------------------------------------------
//
//----------------------------------------------------------------------------
bool OperatingRod::isFixedUncoupled() const
{
    return ( (getY(ROD_STATE) - static_cast<double>(UNCOUPLE)) > Physics::ZERO );
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void OperatingRod::ode_system(const state_vector_t& Y,
                           state_vector_t& dYdt,
                           double t)
{
    (void) t;

    double delta;
    if ((state == UNCOUPLE) && (coupling_force > max_operating_force) && !ignore_coupling_force)
    {
        // Сильное натяжение сцепок, можем натянуть цепочку, но расцепление невозможно
        delta = std::max(static_cast<double>(STRETCHED), getY(ROD_STATE)) - Y[ROD_STATE];
    }
    else
    {
        // Поворот рычага к целевому положению
        delta = static_cast<double>(state) - Y[ROD_STATE];
    }

    // Скорость поворота
    if (abs(delta) > 0.25)
    {
        dYdt[ROD_STATE] = sign(delta) / motion_time;
    }
    else
    {
        dYdt[ROD_STATE] = 4.0 * delta / motion_time;
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void OperatingRod::load_config(CfgReader& cfg)
{
    QString secName = "Device";

    cfg.getDouble(secName, "MaxOperatingForce", max_operating_force);

    double tmp = 0.0;
    cfg.getDouble(secName, "MotionTime", tmp);
    if (tmp > 0.0)
        motion_time = tmp;
}
