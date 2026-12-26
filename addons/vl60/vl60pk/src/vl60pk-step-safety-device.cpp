#include    "vl60pk.h"

#include    "ALSN-coil.h"
#include    "ALSN-decoder.h"
#include    "alsn-ukbm.h"
#include    "automatic-train-stop.h"
#include    "reservoir.h"
#include    "sl2m.h"
#include    "kme-60-044.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void VL60pk::stepSafetyDevices(const double& t, const double& dt)
{
    // Приёмные катушки АЛСН
    coil_ALSN_fwd->step(t, dt);
    coil_ALSN_bwd->step(t, dt);

    // Дешифратор АЛСН
    alsn_decoder[CAB1]->setCoilSignal(coil_ALSN_fwd->getCode());
    alsn_decoder[CAB1]->step(t, dt);

    alsn_decoder[CAB2]->setCoilSignal(coil_ALSN_bwd->getCode());
    alsn_decoder[CAB2]->step(t, dt);

    // Скоростемер
    speed_meter[CAB1]->setOmega(wheel_omega[TED1]);
    speed_meter[CAB1]->step(t, dt);

    speed_meter[CAB2]->setOmega(wheel_omega[TED6]);
    speed_meter[CAB2]->step(t, dt);

    for (size_t cab_idx : {CAB1, CAB2})
    {
        // УКБМ
        safety_device[cab_idx]->setAlsnCode(alsn_decoder[cab_idx]->getCode());
        safety_device[cab_idx]->setRBstate(rb[cab_idx][RB_1].getState());
        safety_device[cab_idx]->setRBSstate(rb[cab_idx][RBS].getState());
        safety_device[cab_idx]->setKeyEPK(epk[cab_idx]->isKeyOn());
        safety_device[cab_idx]->setVelocity(speed_meter[cab_idx]->getVelocity());
        safety_device[cab_idx]->setShuntingModeState(tumbler_shunting_mode[cab_idx].getState());
        safety_device[cab_idx]->setReversHandlePos(controller[cab_idx]->getReversHandlePos());
        safety_device[cab_idx]->setButtonYR(alsn_ukbm[cab_idx][BYR].getState());
        safety_device[cab_idx]->setPowerTumbler(alsn_ukbm[cab_idx][POWER].getState());
        safety_device[cab_idx]->setModeTumbler(alsn_ukbm[cab_idx][MODE].getState());
        safety_device[cab_idx]->step(t, dt);

        // Электропневматический клапан автостопа
        epk[cab_idx]->setFLpressure(main_reservoir->getPressure());
        epk[cab_idx]->setBPpressure(brakepipe->getPressure());
        epk[cab_idx]->setPowered(safety_device[cab_idx]->getEPKstate());
        epk[cab_idx]->step(t, dt);
    }
}
