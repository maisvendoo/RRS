#include    "passcar.h"
#include    "passcar-signals.h"

#include    "coupling.h"
#include    "coupling-operating-rod.h"
#include    "pneumo-anglecock.h"
#include    "pneumo-hose-epb.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void PassCar::signalsOutput(const simulator_time_t& t, const double& dt)
{
    (void) t;
    (void) dt;

    // Углы поворота колёсных пар для анимаций
    for(size_t i = 0; i < wheel_rotation_angle.size(); ++i)
    {
        analogSignal[WHEEL_1 + i] =
            static_cast<float>(wheel_rotation_angle[i] / 2.0 / Physics::PI);
    }

    // Наличие тормозных колодок
    analogSignal[IS_BRAKE_SHOWS] = static_cast<float>(brake_shoes_set.getState());

    // Три красных сигнальных огня хвостового вагона
    analogSignal[RED_LAMPS_END_OF_TRAIN_FWD] = static_cast<float>(red_lamps_end_of_train_fwd.getState());
    analogSignal[RED_LAMPS_END_OF_TRAIN_BWD] = static_cast<float>(red_lamps_end_of_train_bwd.getState());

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

    // Вращение оси подвагонного генератора
    analogSignal[GENERATOR_AXIS] = static_cast<float>(wheel_rotation_angle[2] * ip / 2.0 / Physics::PI);

    // Освещение в вагоне
    analogSignal[INTERIOR_LIGHT] = static_cast<float>(interior_light.getState());
}
