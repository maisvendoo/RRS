#include    <vl60pk.h>
#include    <vl60-controls.h>

#include    <alsn-ukbm.h>
#include    <ekg-8g.h>
#include    <kme-60-044.h>
#include    <dc-motor.h>
#include    <automatic-train-stop.h>
#include    <speedmap.h>
#include    <brake-mech.h>
#include    <brake-crane.h>
#include    <loco-crane.h>
#include    <ALSN-coil.h>
#include    <ALSN-decoder.h>
#include    <epb-2line-control.h>
#include    <relay.h>
#include    <sanding-system.h>
#include    <train-horn.h>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void VL60pk::stepAutopilot(double t, double dt)
{
    double v_lim = 0;
    double v_lim_next = 0;
    double limit_dist = 0;
    double signal_dist = 0;
    ALSN alsn_code = ALSN::NO_CODE;

    int cab_idx = 0;

    if (controller[CAB1]->isReversHandle())
    {
        v_lim = speedmap_fwd->getCurrentLimit();
        v_lim_next = speedmap_fwd->getNextLimit();
        limit_dist = speedmap_fwd->getNextLimitDistance();
        alsn_code = coil_ALSN_fwd->getCode();
        signal_dist = coil_ALSN_fwd->getNextSignalDistance();        

        cab_idx = CAB1;
    }

    if (controller[CAB2]->isReversHandle())
    {
        v_lim = speedmap_bwd->getCurrentLimit();
        v_lim_next = speedmap_bwd->getNextLimit();
        limit_dist = speedmap_bwd->getNextLimitDistance();
        alsn_code = coil_ALSN_bwd->getCode();
        signal_dist = coil_ALSN_bwd->getNextSignalDistance();

        cab_idx = CAB2;
    }

    if (autopilot[cab_idx] == nullptr)
    {
        return;
    }

    // Включение и выключение автоведения
    autopilot_switcher[cab_idx].getState() ? autopilot[cab_idx]->on() : autopilot[cab_idx]->off();

    // Сигнал контроля бдительности от цепей ламп ПСС
    auto_feedback[cab_idx]->is_vigilance_control = static_cast<bool>(safety_device[cab_idx]->getStatePSS() || !safety_device[cab_idx]->getEPKstate());
    // Текущая позиция ЭКГ
    auto_feedback[cab_idx]->cur_pos = main_controller->getPosition();
    auto_feedback[cab_idx]->km_pos = controller[cab_idx]->getMainPos();
    auto_feedback[cab_idx]->I_motor = motor[0]->getIa();
    auto_feedback[cab_idx]->v_cur = qAbs(velocity * Physics::kmh);
    auto_feedback[cab_idx]->v_tau = qAbs(wheel_omega[0] * wheel_diameter[0] / 2.0 * Physics::kmh);
    auto_feedback[cab_idx]->v_lim = v_lim;
    auto_feedback[cab_idx]->v_lim_next = v_lim_next;
    auto_feedback[cab_idx]->limit_dist = limit_dist;
    auto_feedback[cab_idx]->alsn_code = alsn_code;
    auto_feedback[cab_idx]->signal_dist = signal_dist;
    auto_feedback[cab_idx]->pBC = brake_mech[TROLLEY_FWD]->getBCpressure();
    auto_feedback[cab_idx]->pEQ = brake_crane[cab_idx]->getERpressure();
    auto_feedback[cab_idx]->p_charge = charge_press;
    auto_feedback[cab_idx]->is_EPB_on = epb_control->stateReleaseLamp();

    auto_feedback[cab_idx]->is_LC_ON = true;

    for (auto lc : linear_contactor)
    {
        auto_feedback[cab_idx]->is_LC_ON =
            auto_feedback[cab_idx]->is_LC_ON && lc->getContactState(LC_SELF);
    }

    // Принимаем сигналы обратной связи от оборудования
    autopilot[cab_idx]->setFeedback(auto_feedback[cab_idx]);

    // Выполняем шаг управления
    autopilot[cab_idx]->step(t, dt);

    // Получаем управляющие воздействия
    auto_control[cab_idx] = dynamic_cast<vl60_control_t *>(autopilot[cab_idx]->getControl());

    // Действия по управлению, только если автоведение активно
    if (autopilot[cab_idx]->isActive())
    {
        // Проверка бдительности
        auto_control[cab_idx]->press_RB ? rb[cab_idx][RB_1].set() : rb[cab_idx][RB_1].reset();
        auto_control[cab_idx]->press_RB ? rb[cab_idx][RBS].set() : rb[cab_idx][RBS].reset();

        // Управление КМ
        controller[cab_idx]->setMainHandlePos(auto_control[cab_idx]->km_pos_ref);

        // Управление КрМ
        brake_crane[cab_idx]->setHandlePosition(auto_control[cab_idx]->krm_pos);

        // Управление КВТ
        loco_crane[cab_idx]->setHandlePosition(auto_control[cab_idx]->kvt_pos);

        // Управление прожектором
        if (auto_control[cab_idx]->spotlight_ON)
        {
            spotlight_low_tumbler[cab_idx].set();
            spotlight_high_tumbler[cab_idx].set();
        }
        else
        {
            spotlight_low_tumbler[cab_idx].reset();
            spotlight_high_tumbler[cab_idx].reset();
        }
        initClientInputSignal(cab_idx, CTRL_TUMBLER_SPOT_LOW,
            spotlight_low_tumbler[cab_idx].getState() ? 1.0f : 0.0f);
        initClientInputSignal(cab_idx, CTRL_TUMBLER_SPOT_HIGH,
            spotlight_high_tumbler[cab_idx].getState() ? 1.0f : 0.0f);

        sand_system->setSandDeliveryOn(auto_control[cab_idx]->sand_ON);

        horn[cab_idx]->lockManualControl(true);
        horn[cab_idx]->setSvistokOn(auto_control[cab_idx]->whistle);
        horn[cab_idx]->setTifonOn(auto_control[cab_idx]->typhoid);
    }
    else
    {
        horn[cab_idx]->lockManualControl(false);
    }
}
