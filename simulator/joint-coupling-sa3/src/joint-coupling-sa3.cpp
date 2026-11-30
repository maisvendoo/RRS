#include    "joint-coupling-sa3.h"

#include    "CfgReader.h"
#include    "physics.h"

#include    "device.h"
#include    "core/get_module.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
JointCouplingSA3::JointCouplingSA3() : Joint()
{
    devices.resize(NUM_CONNECTORS);
/*
    reg = new Registrator();
    reg->setFileName(QString("JointSA3%1").arg(reinterpret_cast<quint64>(this),0,16));
    reg->init();
    reg->print("   t   ;    ds    ;    dv    ;   xt0    ;   ft0    ;    xc    ;    fc    ;    ff    ;   xck    ;   fck    ;   ffk    ;  summ f ");
*/
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
JointCouplingSA3::~JointCouplingSA3()
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void JointCouplingSA3::step(double t, double dt)
{
    Q_UNUSED(t)
    Q_UNUSED(dt)
//    msg = QString("%1").arg(t,7,'f',3);

    // Расчёт взаимного расположения и скорости
    const double x_fwd = devices[FWD]->getOutputSignal(COUPL_OUTPUT_COORD);
    const double x_bwd = devices[BWD]->getOutputSignal(COUPL_OUTPUT_COORD);
    const double ds = x_fwd - x_bwd;

    const double v_fwd = devices[FWD]->getOutputSignal(COUPL_OUTPUT_VELOCITY);
    const double v_bwd = devices[BWD]->getOutputSignal(COUPL_OUTPUT_VELOCITY);
    const double dv = v_fwd - v_bwd;

    // Сцепление при сближении
    if (ds < Physics::ZERO)
        is_connected = true;

    // Управление расцеплением
    if ( (- nf(devices[FWD]->getOutputSignal(COUPL_OUTPUT_REF_STATE))
          - nf(devices[BWD]->getOutputSignal(COUPL_OUTPUT_REF_STATE))
          + 1.0 ) <= Physics::ZERO )
    {
        is_connected = false;
    }

    // Усилия в сцепке
    double force = 0.0;
    // Зазор в сцепках
    double ds_delta = 0.0;
    // Смещение сцепок и поглощающих аппаратов
    double ds_shift = 0.0;

    if (is_connected)
    {
        devices[FWD]->setInputSignal(COUPL_INPUT_IS_CONNECTED, 1.0);
        devices[BWD]->setInputSignal(COUPL_INPUT_IS_CONNECTED, 1.0);

        // Расчёт усилия в сцепке
        force = calc_force(ds, dv);
        // Зазор в сцепках в данный момент, у СА-3 зазор внутрь от оси автосцепки
        ds_delta = std::clamp(ds, -delta, 0.0);
        // Смещение сцепок и поглощающих аппаратов в данный момент
        ds_shift = dead_zone(ds, -delta, 0.0);
    }
    else
    {
        devices[FWD]->setInputSignal(COUPL_INPUT_IS_CONNECTED, 0.0);
        devices[BWD]->setInputSignal(COUPL_INPUT_IS_CONNECTED, 0.0);

        // Расцепленные сцепки работают только на сжатие
        if (ds < 0.0)
        {
            // Расчёт усилия в сцепке
            force = calc_force(ds, dv);
            // Зазор в сцепках в данный момент, у СА-3 зазор внутрь от оси автосцепки
            ds_delta = max(ds, (-delta));
            // Смещение сцепок и поглощающих аппаратов в данный момент
            ds_shift = min((ds + delta), 0.0);
        }
        else
        {
            // Зазор в сцепках в данный момент
            ds_delta = ds;
        }
    }

    // Усилия в сцепках
    devices[FWD]->setInputSignal(COUPL_INPUT_FORCE, force);
    devices[BWD]->setInputSignal(COUPL_INPUT_FORCE, force);

    // Зазор в сцепках в данный момент
    devices[FWD]->setInputSignal(COUPL_INPUT_DELTA, ds_delta);
    devices[BWD]->setInputSignal(COUPL_INPUT_DELTA, ds_delta);

    // Смещение сцепок и поглощающих аппаратов в данный момент
    devices[FWD]->setInputSignal(COUPL_INPUT_SHIFT, ds_shift / 2.0);
    devices[BWD]->setInputSignal(COUPL_INPUT_SHIFT, ds_shift / 2.0);

    // Точка сцепления, куда стремятся повернуться сцепки
    ref_coord.x = (   devices[FWD]->getOutputSignal(COUPL_OUTPUT_ROOT_COORD_X)
                   + devices[BWD]->getOutputSignal(COUPL_OUTPUT_ROOT_COORD_X) )
                  / 2.0;
    ref_coord.y = (   devices[FWD]->getOutputSignal(COUPL_OUTPUT_ROOT_COORD_Y)
                   + devices[BWD]->getOutputSignal(COUPL_OUTPUT_ROOT_COORD_Y) )
                  / 2.0;
    ref_coord.z = (   devices[FWD]->getOutputSignal(COUPL_OUTPUT_ROOT_COORD_Z)
                   + devices[BWD]->getOutputSignal(COUPL_OUTPUT_ROOT_COORD_Z) )
                  / 2.0;

    devices[FWD]->setInputSignal(COUPL_INPUT_REF_COORD_X, ref_coord.x);
    devices[FWD]->setInputSignal(COUPL_INPUT_REF_COORD_Y, ref_coord.y);
    devices[FWD]->setInputSignal(COUPL_INPUT_REF_COORD_Z, ref_coord.z);
    devices[BWD]->setInputSignal(COUPL_INPUT_REF_COORD_X, ref_coord.x);
    devices[BWD]->setInputSignal(COUPL_INPUT_REF_COORD_Y, ref_coord.y);
    devices[BWD]->setInputSignal(COUPL_INPUT_REF_COORD_Z, ref_coord.z);
/*
    if ( (ds < -0.011) || (ds > 0.0) )
        reg->print(msg);
*/
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
double JointCouplingSA3::calc_force(double ds, double dv)
{
    // Вычитание зазора в сцепке, у СА-3 зазор внутрь от оси автосцепки
    double x = dead_zone(ds, -delta, 0.0);

    // Деформация до начала сжатия поглощающего аппарата
    const double x_t0 = std::clamp(x, -dx_t0, dx_t0);
    // Усилие от упругости конструкций до начала сжатия поглощающих аппаратов
    const double force_t0 = x_t0 * ck;
    // Вычитание деформаций до начала сжатия поглощающих аппаратов
    x = dead_zone(x, -dx_t0, dx_t0);

    // Сжатие поглощающих аппаратов
    const double x_c = std::clamp(x, -lambda * 2.0, lambda * 2.0);
    // Усилие упругих элементов в поглощающих аппаратах
    const double force_c = x_c * c;
    // Сила трения фрикционных элементов в поглощающих аппаратах
    const double force_f = Physics::fricForce(abs(x_c) * c * f, dv);
    // Вычитание сжатия поглощающих аппаратов
    x = dead_zone(x, -lambda * 2.0, lambda * 2.0);

    // Усилие от упругости конструкций
    const double force_ck = x * ck;
    // Потери на пластические деформации конструкций
    const double force_fk = Physics::fricForce(abs(x) * ck * fk, dv);
/*
    msg += QString("%1;%2;%3;%4;%5;%6;%7;%8;%9;%10;%11")
                   .arg(ds,10,'f',6)
                   .arg(dv,10,'f',6)
                   .arg(x_t0,10,'f',6)
                   .arg(force_t0,10,'f',3)
                   .arg(x_c,10,'f',6)
                   .arg(force_c,10,'f',3)
                   .arg(force_f,10,'f',3)
                   .arg(x,10,'f',6)
                   .arg(force_ck,10,'f',3)
                   .arg(force_fk,10,'f',3)
                   .arg(force_t0 + force_c + force_f + force_ck + force_fk,10,'f',3);
*/
    return force_t0 + force_c + force_f + force_ck + force_fk;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void JointCouplingSA3::load_config(CfgReader& cfg)
{
    QString secName = "Joint";
    cfg.getBool(secName, "initConnectionState", is_connected);

    cfg.getDouble(secName, "delta", delta);
    cfg.getDouble(secName, "c", c);
    cfg.getDouble(secName, "lambda", lambda);
    cfg.getDouble(secName, "fk", fk);
    cfg.getDouble(secName, "ck", ck);
    cfg.getDouble(secName, "T0", T0);
    if (ck > Physics::ZERO)
        dx_t0 = T0 / ck;
}

GET_MODULE(JointCouplingSA3)
