#include    "sa3.h"

#include    "physics.h"
#include    "core/get_module.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
CouplingSA3::CouplingSA3(QObject* parent) : Coupling(parent)
  , is_lockkeeper_working(false)
{
    name = QString("SA3");
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
CouplingSA3::~CouplingSA3()
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void CouplingSA3::setCouplingOperatingState(double state)
{
    // У са-3 только отрицательный сигнал, на расцепление
    output_signals[COUPL_OUTPUT_REF_STATE] = std::clamp(state, -1.0, 0.0);
    if (isCoupled() && (state < -0.95))
    {
        // Срабатывание замкодержателя на удержание расцепленного состояния
        is_lockkeeper_working = true;
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void CouplingSA3::couple()
{
    // Отмена расцепления
    output_signals[COUPL_OUTPUT_REF_STATE] = 0.0;
    is_lockkeeper_working = false;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void CouplingSA3::uncouple()
{
    // Срабатывание замкодержателя на удержание расцепленного состояния
    is_lockkeeper_working = true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void CouplingSA3::step(double t, double dt)
{
    (void) t;
    (void) dt;

    if (is_lockkeeper_working)
    {
        // Проверяем разведение сцепок
        if ((!is_linked) || (input_signals[COUPL_INPUT_DELTA] > Physics::ZERO))
        {
            // Сцепка снова готова к сцеплению
            output_signals[COUPL_OUTPUT_REF_STATE] = 0.0;
            is_lockkeeper_working = false;
        }
        else
        {
            output_signals[COUPL_OUTPUT_REF_STATE] = -1.0;
        }
    }

    if (input_signals[COUPL_INPUT_DELTA] < 0.2)
    {
        calcAngles();
    }
    else
    {
        resetAngles();
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void CouplingSA3::load_config(CfgReader& cfg)
{
    QString secName = "Device";

    cfg.getString(secName, "Name", name);
}

GET_MODULE(CouplingSA3)
