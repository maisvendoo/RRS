#include    "vl60pk.h"

#include    "vl60-signals.h"

#include    "alsn-ukbm.h"
#include    "automatic-train-stop.h"
#include    "brake-crane.h"
#include    "brake-mech.h"
#include    "coupling.h"
#include    "coupling-operating-rod.h"
#include    "dc-motor.h"
#include    "ekg-8g.h"
#include    "epb-2line-control.h"
#include    "epb-converter.h"
#include    "kme-60-044.h"
#include    "loco-crane.h"
#include    "motor-fan-ac.h"
#include    "oscillator.h"
#include    "pantograph.h"
#include    "phase-splitter.h"
#include    "pneumo-anglecock.h"
#include    "pneumo-brake-lock.h"
#include    "pneumo-hose-epb.h"
#include    "protective-device.h"
#include    "reservoir.h"
#include    "sl2m.h"
#include    "sanding-system.h"
#include    "train-horn.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void VL60pk::signalsOutput(const simulator_time_t& t, const double& dt)
{
    (void) t;
    (void) dt;

    analogSignal[SERIAL_NUMBER] = 1543.0f;

    // Вращение колёсных пар
    analogSignal[WHEELSET_1] = static_cast<float>(wheel_rotation_angle[0] / 2.0 / Physics::PI);
    analogSignal[WHEELSET_2] = static_cast<float>(wheel_rotation_angle[1] / 2.0 / Physics::PI);
    analogSignal[WHEELSET_3] = static_cast<float>(wheel_rotation_angle[2] / 2.0 / Physics::PI);
    analogSignal[WHEELSET_4] = static_cast<float>(wheel_rotation_angle[3] / 2.0 / Physics::PI);
    analogSignal[WHEELSET_5] = static_cast<float>(wheel_rotation_angle[4] / 2.0 / Physics::PI);
    analogSignal[WHEELSET_6] = static_cast<float>(wheel_rotation_angle[5] / 2.0 / Physics::PI);

    // Состояние главного выключателя
    analogSignal[MAIN_SWITCH_POS] = static_cast<float>(main_switch->getKnifePos());

    // Состояние токоприемников
    analogSignal[PANT1_POS] = static_cast<float>(pantographs[0]->getHeight());
    analogSignal[PANT2_POS] = static_cast<float>(pantographs[1]->getHeight());

    // Поворот часовой и минутной стрелки на скоростемерах
    analogSignal[TIME_3SL2M_HOUR] = static_cast<float>(t.time.hour()) + static_cast<float>(t.time.minute()) / 60.0f;
    analogSignal[TIME_3SL2M_MINUTE] = static_cast<float>(t.time.minute()) + static_cast<float>(t.time.sec()) / 60.0f;

    // Кабины
    for (auto cab_idx : {CAB1, CAB2})
    {
        std::uint16_t d = (SPOTLIGHT_BWD - SPOTLIGHT_FWD) * cab_idx;

        // Освещение
        bool is_power = (U_bat > 0.9 * 50.0);
        if (is_power)
        {
            // Прожектор
            if (spotlight_low_tumbler[cab_idx].getState())
            {
                std::uint8_t intensity = 1 + spotlight_high_tumbler[cab_idx].getState();
                analogSignal[SPOTLIGHT_FWD + d] = static_cast<float>(intensity) / 2.0f;
            }
            else
            {
                analogSignal[SPOTLIGHT_FWD + d] = 0.0f;
            }

            // Левый буферный
            if (P_bufferlight_L_tumbler[cab_idx].getState())
            {
                analogSignal[BUFFERLIGHT_FWD_L_WHITE + d] = static_cast<float>(P_buffercolor_L_toogle[cab_idx].getState());
                analogSignal[BUFFERLIGHT_FWD_L_RED + d] = static_cast<float>(!P_buffercolor_L_toogle[cab_idx].getState());
            }
            else
            {
                analogSignal[BUFFERLIGHT_FWD_L_WHITE + d] = 0.0f;
                analogSignal[BUFFERLIGHT_FWD_L_RED + d] = 0.0f;
            }

            // Правый буферный
            if (P_bufferlight_R_tumbler[cab_idx].getState())
            {
                analogSignal[BUFFERLIGHT_FWD_R_WHITE + d] = static_cast<float>(P_buffercolor_R_toogle[cab_idx].getState());
                analogSignal[BUFFERLIGHT_FWD_R_RED + d] = static_cast<float>(!P_buffercolor_R_toogle[cab_idx].getState());
            }
            else
            {
                analogSignal[BUFFERLIGHT_FWD_R_WHITE + d] = 0.0f;
                analogSignal[BUFFERLIGHT_FWD_R_RED + d] = 0.0f;
            }

            // Освещение кабины
            if (P_cab_light_low_tumbler[cab_idx].getState())
            {
                std::uint8_t intensity = 1 + P_cab_light_high_tumbler[cab_idx].getState();
                analogSignal[CAB1_LIGHT_CABINE + d] = static_cast<float>(intensity) / 2.0f;
            }
            else
            {
                analogSignal[CAB1_LIGHT_CABINE + d] = 0.0f;
            }

            // Подсветка приборов
            analogSignal[CAB1_LIGHT_DEVICES + d] = static_cast<float>(P_light_devices_tumbler[cab_idx].getState());

            // Локомотивный светофор
            analogSignal[CAB1_LS_WHITE + d] = safety_device[cab_idx]->getWhiteLamp();
            analogSignal[CAB1_LS_RED + d] = safety_device[cab_idx]->getRedLamp();
            analogSignal[CAB1_LS_REDYELLOW + d] = safety_device[cab_idx]->getRedYellowLamp();
            analogSignal[CAB1_LS_YELLOW + d] = safety_device[cab_idx]->getYellowLamp();
            analogSignal[CAB1_LS_GREEN + d] = safety_device[cab_idx]->getGreenLamp();
            // Приборы безопасности
            analogSignal[CAB1_SIGLIGHT_PSS + d] = safety_device[cab_idx]->getStatePSS();
            analogSignal[CAB1_SIGLIGHT_PROPUSK + d] = safety_device[cab_idx]->getStatePropusk();

            // Сигнальные лампы
            analogSignal[CAB1_SIGLIGHT_TR + d] = static_cast<float>(!motor_fans[MV3]->isReady() || !motor_fans[MV4]->isReady());
            analogSignal[CAB1_SIGLIGHT_TD + d] = isLineContactorsOff();
            analogSignal[CAB1_SIGLIGHT_0HP + d] = static_cast<float>(main_controller->isLongMotionPos());
            analogSignal[CAB1_SIGLIGHT_VU1 + d] = static_cast<float>(!motor_fans[MV1]->isReady() || !motor_fans[MV2]->isReady());
            analogSignal[CAB1_SIGLIGHT_VU2 + d] = static_cast<float>(!motor_fans[MV5]->isReady() || !motor_fans[MV6]->isReady());

            if (brake_lock[cab_idx]->isStateOn())
            {
                analogSignal[CAB1_SIGLIGHT_EPB_CONTROL + d] = static_cast<float>(epb_control->stateReleaseLamp());
                analogSignal[CAB1_SIGLIGHT_EPB_HOLD + d] = static_cast<float>(epb_control->stateHoldLamp());
                analogSignal[CAB1_SIGLIGHT_EPB_BRAKE + d] = static_cast<float>(epb_control->stateBrakeLamp());
            }
            else
            {
                analogSignal[CAB1_SIGLIGHT_EPB_CONTROL + d] = 0.0f;
                analogSignal[CAB1_SIGLIGHT_EPB_HOLD + d] = 0.0f;
                analogSignal[CAB1_SIGLIGHT_EPB_BRAKE + d] = 0.0f;
            }
            analogSignal[CAB1_EPB_AMPERMETER + d] = static_cast<float>(abs(epb_converter->getOutputCurrent()) / 10.0);

            analogSignal[CAB1_SIGLIGHT_FR + d] = phase_spliter->isNotReady();
            analogSignal[CAB1_SIGLIGHT_GU + d] = phase_spliter->isNotReady();
            analogSignal[CAB1_SIGLIGHT_RB + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_GV + d] = main_switch->getLampState();
            analogSignal[CAB1_SIGLIGHT_RZ_RKZ + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_RP + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_RPO + d] = 0.0f;
        }
        else
        {
            analogSignal[SPOTLIGHT_FWD + d] = 0.0f;
            analogSignal[BUFFERLIGHT_FWD_L_WHITE + d] = 0.0f;
            analogSignal[BUFFERLIGHT_FWD_L_RED + d] = 0.0f;
            analogSignal[BUFFERLIGHT_FWD_R_WHITE + d] = 0.0f;
            analogSignal[BUFFERLIGHT_FWD_R_RED + d] = 0.0f;
            analogSignal[CAB1_LIGHT_CABINE + d] = 0.0f;
            analogSignal[CAB1_LIGHT_DEVICES + d] = 0.0f;

            analogSignal[CAB1_LS_WHITE + d] = 0.0f;
            analogSignal[CAB1_LS_RED + d] = 0.0f;
            analogSignal[CAB1_LS_REDYELLOW + d] = 0.0f;
            analogSignal[CAB1_LS_YELLOW + d] = 0.0f;
            analogSignal[CAB1_LS_GREEN + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_PSS + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_PROPUSK + d] = 0.0f;

            analogSignal[CAB1_SIGLIGHT_TR + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_TD + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_0HP + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_VU1 + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_VU2 + d] = 0.0f;

            analogSignal[CAB1_SIGLIGHT_EPB_CONTROL + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_EPB_HOLD + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_EPB_BRAKE + d] = 0.0f;
            analogSignal[CAB1_EPB_AMPERMETER + d] = 0.0f;

            analogSignal[CAB1_SIGLIGHT_FR + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_GU + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_RB + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_GV + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_RZ_RKZ + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_RP + d] = 0.0f;
            analogSignal[CAB1_SIGLIGHT_RPO + d] = 0.0f;
        }

        // Скоростемер
        analogSignal[CAB1_3SL2M_SPEED + d] = speed_meter[cab_idx]->getArrowPos();
        analogSignal[CAB1_3SL2M_SHAFT + d] = speed_meter[cab_idx]->getShaftPos();

        // Циферблаты
        analogSignal[CAB1_P_AUX_PRESSURE + d] = 0.0f;
        analogSignal[CAB1_P_BATTERY_VOLTMETER + d] = static_cast<float>(U_bat / 150.0);
        analogSignal[CAB1_INPUT_VOLTAGE + d] = static_cast<float>(main_switch->getU_out() / 30000.0);
        analogSignal[CAB1_ENGINE_VOLTAGE + d] = static_cast<float>(gauge_KV_motors->getOutput() / 3000.0);
        if (cab_idx == CAB1)
        {
            analogSignal[CAB1_ENGINE_CURRENT_FWD] = static_cast<float>(motor[TED1]->getIa() / 1500.0);
            analogSignal[CAB1_ENGINE_CURRENT_BWD] = static_cast<float>(motor[TED4]->getIa() / 1500.0);
        }
        else
        {
            analogSignal[CAB1_ENGINE_CURRENT_FWD + d] = static_cast<float>(motor[TED6]->getIa() / 1500.0);
            analogSignal[CAB1_ENGINE_CURRENT_BWD + d] = static_cast<float>(motor[TED3]->getIa() / 1500.0);
        }
        analogSignal[CAB1_SELSIN_EKG_POS + d] = main_controller->getSelsinPosition();
        analogSignal[CAB1_PRESSURE_BC + d] = static_cast<float>(brake_mech[TROLLEY_BWD]->getBCpressure() / 1.0);
        analogSignal[CAB1_PRESSURE_FL + d] = static_cast<float>(main_reservoir->getPressure() / 1.6);
        analogSignal[CAB1_PRESSURE_BP + d] = static_cast<float>(brakepipe->getPressure() / 1.0);
        analogSignal[CAB1_PRESSURE_ER + d] = static_cast<float>(brake_crane[cab_idx]->getERpressure() / 1.0);

        // Контроллер машиниста
        analogSignal[CAB1_KM_IS_REVERS_HANDLE + d] = static_cast<float>(controller[cab_idx]->isReversHandle());
        analogSignal[CAB1_KM_REVERS_HANDLE_POS + d] = controller[cab_idx]->getReversHandlePos();
        analogSignal[CAB1_KM_MAIN_HANDLE_POS + d] = controller[cab_idx]->getMainHandlePos();

        // Рукоятка УБТ, комбинированный кран, поездной кран, локомотивный кран
        analogSignal[CAB1_UBT_IS_KEY_HANDLE + d] = static_cast<float>(brake_lock[cab_idx]->isLockHandle());
        analogSignal[CAB1_UBT_KEY_HANDLE_POS + d] = static_cast<float>(brake_lock[cab_idx]->getLockHandlePosition());
        analogSignal[CAB1_UBT_COMBINE_CRANE_POS + d] = static_cast<float>(brake_lock[cab_idx]->getCombineCraneHandlePosition());
        analogSignal[CAB1_BRAKE_CRANE_HANDLE_POS + d] = static_cast<float>(brake_crane[cab_idx]->getHandlePosition());
        analogSignal[CAB1_LOCO_CRANE_HANDLE_POS + d] = static_cast<float>(loco_crane[cab_idx]->getHandlePosition());

        // ЭПК
        analogSignal[CAB1_AUTOSTOP_IS_KEY + d] = static_cast<float>(epk[cab_idx]->isKey());
        analogSignal[CAB1_AUTOSTOP_KEY_POS + d] = static_cast<float>(epk[cab_idx]->isKeyOn());

        // Дальний ряд тумблеров пульта машиниста
        analogSignal[CAB1_TUMBLER_SPOTLIGHT_HIGH + d] = static_cast<float>(spotlight_high_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_SPOTLIGHT_LOW + d] = static_cast<float>(spotlight_low_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_RADIO + d] = static_cast<float>(radio_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_CONTROL_LINES + d] = static_cast<float>(cu_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_PANT1 + d] = static_cast<float>(pant1_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_PANT2 + d] = static_cast<float>(pant2_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_PANTS + d] = static_cast<float>(pants_tumbler[cab_idx].getState());
        analogSignal[CAB1_RETURN_MAIN_SWITCH + d] = static_cast<float>(gv_return_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_MAIN_SWITCH + d] = static_cast<float>(gv_tumbler[cab_idx].getState());

        // Тумблер ЭПТ
        analogSignal[CAB1_TUMBLER_EPB + d] = static_cast<float>(epb_switch[cab_idx].getState());

        // Ближний ряд тумблеров пульта машиниста
        analogSignal[CAB1_TUMBLER_AUTOSAND + d] = static_cast<float>(autosand_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_FAN6 + d] = static_cast<float>(mv_tumblers[cab_idx][MV6].getState());
        analogSignal[CAB1_TUMBLER_FAN5 + d] = static_cast<float>(mv_tumblers[cab_idx][MV5].getState());
        analogSignal[CAB1_TUMBLER_FAN4 + d] = static_cast<float>(mv_tumblers[cab_idx][MV4].getState());
        analogSignal[CAB1_TUMBLER_FAN3 + d] = static_cast<float>(mv_tumblers[cab_idx][MV3].getState());
        analogSignal[CAB1_TUMBLER_FAN2 + d] = static_cast<float>(mv_tumblers[cab_idx][MV2].getState());
        analogSignal[CAB1_TUMBLER_FAN1 + d] = static_cast<float>(mv_tumblers[cab_idx][MV1].getState());
        analogSignal[CAB1_TUMBLER_COMPRESSOR + d] = static_cast<float>(mk_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_PHASESPLITTER + d] = static_cast<float>(fr_tumbler[cab_idx].getState());

        // Ряд тумблеров на приборной панели помощника машиниста
        analogSignal[CAB1_TUMBLER_P_TIFON + d] = static_cast<float>(P_tifon_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_P_WHISTLE + d] = static_cast<float>(P_whistle_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_P_CAB_HEAT + d] = static_cast<float>(P_cab_heat_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_P_CAB_LIGHT_LOW + d] = static_cast<float>(P_cab_light_low_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_P_CAB_LIGHT_HIGH + d] = static_cast<float>(P_cab_light_high_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_P_RESERVE1 + d] = static_cast<float>(P_reserv1_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_P_SHASSIS_LIGHT + d] = static_cast<float>(P_light_chassis_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_P_DEVICES_LIGHT + d] = static_cast<float>(P_light_devices_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_P_BUFFERLIGHT_L + d] = static_cast<float>(P_bufferlight_L_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_P_BUFFERLIGHT_R + d] = static_cast<float>(P_bufferlight_R_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_P_RESERVE2 + d] = static_cast<float>(P_reserv2_tumbler[cab_idx].getState());
        analogSignal[CAB1_TUMBLER_P_ALSN_CHECK + d] = static_cast<float>(P_ALSN_check_tumbler[cab_idx].getState());
        analogSignal[CAB1_TOOGLE_P_BUFFERCOLOR_L + d] = static_cast<float>(P_buffercolor_L_toogle[cab_idx].getState());
        analogSignal[CAB1_TOOGLE_P_BUFFERCOLOR_R + d] = static_cast<float>(P_buffercolor_R_toogle[cab_idx].getState());

        analogSignal[CAB1_RBS + d] = static_cast<float>(rb[cab_idx][RBS].getState());
        analogSignal[CAB1_RB_1 + d] = static_cast<float>(rb[cab_idx][RB_1].getState());
        analogSignal[CAB1_RBP + d] = static_cast<float>(rb[cab_idx][RBP].getState());
        analogSignal[CAB1_TIFON + d] = static_cast<float>(horn[cab_idx]->isTifon());
        analogSignal[CAB1_WHISTLE + d] = static_cast<float>(horn[cab_idx]->isSvistok());
        analogSignal[CAB1_SAND + d] = static_cast<float>(sand_system->isSandDelivery());
        analogSignal[CAB1_BYR + d] = static_cast<float>(alsn_ukbm[cab_idx][BYR].getState());
        analogSignal[CAB1_TUMBLER_POWER + d] = static_cast<float>(alsn_ukbm[cab_idx][POWER].getState());
        analogSignal[CAB1_TUMBLER_MODE + d] = static_cast<float>(alsn_ukbm[cab_idx][MODE].getState());
    }

    // Углы переднего рукава питательной магистрали
    analogSignal[HOSE_FL_FWD_ANGLE_SIDE] = hose_fl_fwd->getSideAngle() + 1.0;
    analogSignal[HOSE_FL_FWD_ANGLE_DOWN] = hose_fl_fwd->getDownAngle() + 1.0;
    analogSignal[HOSE_FL_FWD_ANGLE_HEAD_UP] = hose_fl_fwd->getHeadUpAngle() + 1.0;
    // Рукоятка переднего концевого крана питательной магистрали
    analogSignal[ANGLECOCK_FL_FWD_STATE] = anglecock_fl_fwd->getHandlePosition();

    // Углы заднего рукава питательной магистрали
    analogSignal[HOSE_FL_BWD_ANGLE_SIDE] = hose_fl_bwd->getSideAngle() + 1.0;
    analogSignal[HOSE_FL_BWD_ANGLE_DOWN] = hose_fl_bwd->getDownAngle() + 1.0;
    analogSignal[HOSE_FL_BWD_ANGLE_HEAD_UP] = hose_fl_bwd->getHeadUpAngle() + 1.0;
    // Рукоятка заднего концевого крана питательной магистрали
    analogSignal[ANGLECOCK_FL_BWD_STATE] = anglecock_fl_bwd->getHandlePosition();


    // Углы переднего рукава тормозной магистрали
    analogSignal[HOSE_BP_FWD_ANGLE_SIDE] = hose_bp_fwd->getSideAngle() + 1.0;
    analogSignal[HOSE_BP_FWD_ANGLE_DOWN] = hose_bp_fwd->getDownAngle() + 1.0;
    analogSignal[HOSE_BP_FWD_ANGLE_HEAD_UP] = hose_bp_fwd->getHeadUpAngle() + 1.0;
    // Рукоятка переднего концевого крана тормозной магистрали
    analogSignal[ANGLECOCK_BP_FWD_STATE] = anglecock_bp_fwd->getHandlePosition();

    // Углы заднего рукава тормозной магистрали
    analogSignal[HOSE_BP_BWD_ANGLE_SIDE] = hose_bp_bwd->getSideAngle() + 1.0;
    analogSignal[HOSE_BP_BWD_ANGLE_DOWN] = hose_bp_bwd->getDownAngle() + 1.0;
    analogSignal[HOSE_BP_BWD_ANGLE_HEAD_UP] = hose_bp_bwd->getHeadUpAngle() + 1.0;
    // Рукоятка заднего концевого крана тормозной магистрали
    analogSignal[ANGLECOCK_BP_BWD_STATE] = anglecock_bp_bwd->getHandlePosition();

    // Изгиб рукава вбок и фиксация на кронштейне
    analogSignal[HOSE_BP_FWD_HOLDER_STATE] = static_cast<float>(hose_bp_fwd->isFixed());
    analogSignal[HOSE_BP_FWD_SLOPE_STATE] = static_cast<float>(hose_bp_fwd->getSlopeState());

    analogSignal[HOSE_BP_BWD_HOLDER_STATE] = static_cast<float>(hose_bp_bwd->isFixed());
    analogSignal[HOSE_BP_BWD_SLOPE_STATE] = static_cast<float>(hose_bp_bwd->getSlopeState());


    // По-хорошему специфику автосцепки СА-3 (замок, замкодержатель) надо считать
    // в модуле sa3, но её не достать через абстрактный интерфейс Coupling
    // Не придумал как лучше сделать, посчитаем прямо здесь.

    // Передняя автосцепка
    // Замок и замкодержатель нормально выступают на ~4 см, и поворачиваются внутрь
    // от упора об соседнюю автосцепку, считаем упор по зазору из расчётов продольной динамики
    // (с учётом возможного зазора на ещё -1 см внутрь) и приводим к значениям 0.0f .. 1.0f
    float push;
    push = coupling_fwd->isLinked() ? std::clamp(0.04 - coupling_fwd->getCurrentDelta(), 0.0, 0.05) * 20.0f : 0.0f;
    // Анимация расцепного рычага, от 0.0f до 4.0f, см. описание в модуле рычага
    analogSignal[COUPLING_FWD_OPERATING_ROD] = oper_rod_fwd->getRodState();
    // Состояние замка автосцепки находим в управляющем сигнале к модулю соединения,
    // только со знаком минус, и учитываем поворот об соседнюю автосцепку до сцепления
    analogSignal[COUPLING_FWD_LOCK_STATE] = std::max(-static_cast<float>(coupling_fwd->getOutputSignal(COUPL_OUTPUT_REF_STATE)),
                                                     coupling_fwd->isCoupled() ? 0.0f : push);
    // Состояние замкодержателя
    analogSignal[COUPLING_FWD_LOCKKEEPER] = push;
    // Поворот автосцепки к соседней, 0.0f .. 2.0f, д.е. от максимального угла
    analogSignal[COUPLING_FWD_ROTATE_STATE] = coupling_fwd->getSideAngleState();
    // Смещение автосцепки к соседней, м
    analogSignal[COUPLING_FWD_SHIFT] = coupling_fwd->getShift();

    // Задняя автосцепка, аналогично передней
    push = coupling_bwd->isLinked() ? std::clamp(0.04 - coupling_bwd->getCurrentDelta(), 0.0, 0.05) * 20.0f : 0.0f;
    analogSignal[COUPLING_BWD_OPERATING_ROD] = oper_rod_bwd->getRodState();
    analogSignal[COUPLING_BWD_LOCK_STATE] = std::max(-static_cast<float>(coupling_bwd->getOutputSignal(COUPL_OUTPUT_REF_STATE)),
                                                     coupling_bwd->isCoupled() ? 0.0f : push);
    analogSignal[COUPLING_BWD_LOCKKEEPER] = push;
    analogSignal[COUPLING_BWD_ROTATE_STATE] = coupling_bwd->getSideAngleState();
    analogSignal[COUPLING_BWD_SHIFT] = coupling_bwd->getShift();
}
