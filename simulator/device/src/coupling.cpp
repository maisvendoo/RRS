#include    "coupling.h"

#include    "CfgReader.h"

#include    "physics.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
Coupling::Coupling(QObject *parent) : Device(parent)
  , is_ref_state_command(false)
{
    name = QString("Coupling");

    input_signals.resize(COUPL_SIZE_OF_INPUTS);
    output_signals.resize(COUPL_SIZE_OF_OUTPUTS);

    std::fill(input_signals.begin(), input_signals.end(), 0.0);
    std::fill(output_signals.begin(), output_signals.end(), 0.0);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
Coupling::~Coupling()
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::couple()
{
    output_signals[COUPL_OUTPUT_REF_STATE] = 1.0;
    is_ref_state_command = true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::uncouple()
{
    output_signals[COUPL_OUTPUT_REF_STATE] = -1.0;
    is_ref_state_command = true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::setCouplingOperatingState(double state)
{
    if (state < -Physics::ZERO)
        uncouple();
    else if (state > Physics::ZERO)
        couple();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::setCoord(double value)
{
    output_signals[COUPL_OUTPUT_COORD] = value;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::setVelocity(double value)
{
    output_signals[COUPL_OUTPUT_VELOCITY] = value;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::setLength(double value)
{
    body_length = value;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::setCouplingAxisPosition(const dvec3 position)
{
    axis_pos = position;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::setVehiclePosition(const dvec3 position, const dvec3 vector_right, const dvec3 vector_orth, const dvec3 vector_up)
{
    v_right = vector_right;
    v_orth = vector_orth;
    v_up = vector_up;
    const dvec3 root_global_position =   position
                                       + v_right * axis_pos.x
                                       + v_orth * (axis_pos.y - body_length)
                                       + v_up * axis_pos.z;
    output_signals[COUPL_OUTPUT_ROOT_COORD_X] = root_global_position.x;
    output_signals[COUPL_OUTPUT_ROOT_COORD_Y] = root_global_position.y;
    output_signals[COUPL_OUTPUT_ROOT_COORD_Z] = root_global_position.z;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool Coupling::isCoupled() const
{
    return is_linked && (input_signals[COUPL_INPUT_IS_CONNECTED] == 1.0);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
double Coupling::getCurrentForce() const
{
    if (is_linked)
        return input_signals[COUPL_INPUT_FORCE];

    // Если нет соседней сцепки, нет тягового усилия
    return 0.0;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
double Coupling::getCurrentDelta() const
{
    if (is_linked)
        return input_signals[COUPL_INPUT_DELTA];

    // Если нет соседней сцепки, зазор не важен
    return 0.0;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
double Coupling::getCurrentShift() const
{
    if (is_linked)
        return input_signals[COUPL_INPUT_SHIFT];

    // Если нет соседней сцепки, нет смещения
    return 0.0;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
float Coupling::getSideAngle() const
{
    return std::clamp(side_angle, -max_side_angle, max_side_angle);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
float Coupling::getSideAngleState() const
{
    return getSideAngle() / max_side_angle + 1.0f;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
float Coupling::getShift() const
{
    return body_shift;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
dvec3 Coupling::getConnectionPoint() const
{
    return v_coupling;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::step(double t, double dt)
{
    // Проверяем, вызывались ли методы управления сцепкой на данном шаге
    if (is_ref_state_command)
    {
        // Сбрасываем флаг, чтобы обнулить управляющий сигнал на следующем шаге
        is_ref_state_command = false;
    }
    else
    {
        // Если не вызывались, обнуляем управляющий сигнал
        output_signals[COUPL_OUTPUT_REF_STATE] = 0.0f;
    }

    if (isCoupled())
    {
        calcAngles();
    }
    else
    {
        resetAngles();
    }

    Device::step(t, dt);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::calcAngles()
{
    if (!is_linked)
    {
        resetAngles();
        return;
    }

    // Если должны быть сцеплены с соседней, считаем углы к точке соединения
    // Вектор к точке соединения
    dvec3 v = { input_signals[COUPL_INPUT_REF_COORD_X] - output_signals[COUPL_OUTPUT_ROOT_COORD_X],
               input_signals[COUPL_INPUT_REF_COORD_Y] - output_signals[COUPL_OUTPUT_ROOT_COORD_Y],
               input_signals[COUPL_INPUT_REF_COORD_Z] - output_signals[COUPL_OUTPUT_ROOT_COORD_Z] };

    // Пересчитываем в локальные оси подвижной единицы
    v_coupling =  { v_right.x * v.x + v_right.y * v.y + v_right.z * v.z,
                  v_orth.x  * v.x + v_orth.y  * v.y + v_orth.z  * v.z,
                  v_up.x    * v.x + v_up.y    * v.y + v_up.z    * v.z };

    // Поворот сцепки
    const dvec3 v_unit = normalize(dvec3{v_coupling.x, v_coupling.y, 0.0});
    side_angle = (v_unit.y < 0) ? (Physics::PI + std::atan2(v_unit.x, v_unit.y)) : (std::atan2(v_unit.x, v_unit.y));

    // Продольное смещение кузова сцепки
    // Считаем проекцию перпендикулярно вектору up
    const double len2 = length2(v_coupling);
    const double dot_up = dot(v_coupling, v_up);
    const double proj = std::sqrt(std::max(0.0, len2 - dot_up * dot_up));
    // Смещение - разница проекции и длины сцепки, и не забываем показать зазор
    body_shift = proj - body_length - getCurrentDelta() / 2.0;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::resetAngles()
{
    v_coupling = {0.0, body_length, 0.0};
    side_angle = 0.0;
    body_shift = 0.0;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::ode_system(const state_vector_t& Y,
                           state_vector_t& dYdt,
                           double t)
{
    (void) Y;
    (void) dYdt;
    (void) t;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Coupling::load_config(CfgReader& cfg)
{
    QString secName = "Device";

    cfg.getString(secName, "Name", name);
}
