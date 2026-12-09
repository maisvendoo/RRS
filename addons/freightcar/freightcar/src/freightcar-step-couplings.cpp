#include    "freightcar.h"

#include "coupling.h"
#include "coupling-operating-rod.h"

//------------------------------------------------------------------------
//
//------------------------------------------------------------------------
void FreightCar::preStepCouplings(const double& t)
{
    (void) t;

    // Координата и скорость переднего сцепного устройства (по оси сцепления)
    coupling_fwd->setCoord(train_coord + dir * length / 2.0);
    coupling_fwd->setVelocity(dir * velocity);
    coupling_fwd->setVehiclePosition(profile_point_data.position,
                                     profile_point_data.right,
                                     profile_point_data.orth,
                                     profile_point_data.up);

    // Координата и скорость заднего сцепного устройства (по оси сцепления)
    coupling_bwd->setCoord(train_coord - dir * length / 2.0);
    coupling_bwd->setVelocity(dir * velocity);
    coupling_bwd->setVehiclePosition(profile_point_data.position,
                                     -profile_point_data.right,
                                     -profile_point_data.orth,
                                     profile_point_data.up);
}

//------------------------------------------------------------------------
//
//------------------------------------------------------------------------
void FreightCar::stepCouplings(const double& t, const double& dt)
{
    // Управление передним сцепным устройством
    oper_rod_fwd->setCouplingForce(coupling_fwd->getCurrentForce());
    oper_rod_fwd->step(t, dt);
    coupling_fwd->setCouplingOperatingState(oper_rod_fwd->getOperatingState());
    coupling_fwd->step(t, dt);
    // Добавляем усилие от переднего сцепного устройства на данном шаге
    F_fwd += coupling_fwd->getCurrentForce();

    // Управление задним сцепным устройством
    oper_rod_bwd->setCouplingForce(coupling_bwd->getCurrentForce());
    oper_rod_bwd->step(t, dt);
    coupling_bwd->setCouplingOperatingState(oper_rod_bwd->getOperatingState());
    coupling_bwd->step(t, dt);
    // Добавляем усилие от заднего сцепного устройства на данном шаге
    F_bwd += coupling_bwd->getCurrentForce();
}
