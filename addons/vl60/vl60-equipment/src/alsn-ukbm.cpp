#include    <alsn-ukbm.h>
#include    <km-state.h>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
SafetyDevice::SafetyDevice(QObject *parent) : Device(parent)
{
    epk_state.reset();    
    connect(safety_timer, &Timer::process, this, &SafetyDevice::onSafetyTimer);
    connect(pss_timer, &Timer::process, this, &SafetyDevice::onPSSTimer);
    connect(RB_press_timer, &Timer::process, this, &SafetyDevice::onRBLocked);
    connect(RB_allow_timer, &Timer::process, this, &SafetyDevice::onRBAllow);
    connect(RBS_allow_timer, &Timer::process, this, &SafetyDevice::onRBSAllow);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
SafetyDevice::~SafetyDevice()
{
    
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::step(double t, double dt)
{
    safety_timer->step(t, dt);
    pss_timer->step(t, dt);
    RB_allow_timer->step(t, dt);
    RBS_allow_timer->step(t, dt);
    RB_press_timer->step(t, dt);
    Device::step(t, dt);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::preStep(state_vector_t &Y, double t)
{
    Q_UNUSED(Y)
    Q_UNUSED(t)

    // Ничего не делаем при выключенном ЭПК
    if (!key_epk)
    {
        // Выключаем лампы ЛС
        off_all_lamps();
        // Гасим лампу ПСС
        resetPSS();
        resetPropusk();
        is_red.reset();
        allow_RB = false;
        allow_RBS = false;
        RB_locked = false;
        RB_press_timer->stop();
        RB_allow_timer->stop();
        RBS_allow_timer->stop();
        return;
    }

    if (code_alsn < old_code_alsn)
    {
        setPSS();
    }

    // Включаем лампы на ЛС в соответствии с кодом АЛСН
    alsn_process(code_alsn);

    if (is_lamp_on(RED_LAMP))
    {
        if (safety_timer->getMaxTimeout() != 30)
            configureTimer(20.0, 30.0);
        safety_timer->start();
        is_red.set();
        setPSS();
        epk_state.reset();

        // Не даем возможности отбить свисток только при превышении 20 км/ч
        if (v_kmh > 21.0)
        {
            RB_locked = true;
            allow_RB = false;
            allow_RBS = false;
            RB_press_timer->stop();
            RB_allow_timer->stop();
            RBS_allow_timer->stop();
            return;
        }
    }

    if (is_lamp_on(WHITE_LAMP))
    {
        if (!is_lamp_on(RED_YELLOW_LAMP) && safety_timer->getMaxTimeout() != 90.0 && v_kmh > 10.0)
        {
            configureTimer(70.0, 90.0);
        }
        safety_timer->start();
    }

    if (is_lamp_on(RED_YELLOW_LAMP))
    {
        if (v_kmh > 61.0)
        {
            setPSS();
            epk_state.reset();
            RB_locked = true;
            allow_RB = false;
            allow_RBS = false;
            RB_press_timer->stop();
            RB_allow_timer->stop();
            RBS_allow_timer->stop();
            return;
        }

        if (safety_timer->getMaxTimeout() != 30.0 && v_kmh > 10.0)
        {
            configureTimer(20.0, 30.0);
        }
        safety_timer->start();
    }

    if (is_lamp_on(YELLOW_LAMP))
    {
        if (safety_timer->getMaxTimeout() != 30.0 && v_kmh > 10.0)
        {
            configureTimer(20.0, 30.0);
        }
        safety_timer->start();
    }

    if (is_lamp_on(GREEN_LAMP))
    {
        // if (safety_timer->getMaxTimeout() < 120)
        //     configureTimer(90.0, 120.0);
        if (v_kmh > 10.0)
            safety_timer->stop(); // вырубаем проверку бдительности только если зелёный и скорость выше мин. контроллируемой скоростемером
    }

    if (v_kmh <= 10.0 && revers_handle_pos != REVERS_ZERO)
    {
        if (safety_timer->getMaxTimeout() != 30.0)
        {
            configureTimer(20.0, 30.0);
        }
        safety_timer->start();
    }

    if (v_kmh > 10.0 && revers_handle_pos == REVERS_ZERO)
    {
        epk_state.reset();
    }

    if (v_kmh <= 10.0 && revers_handle_pos == REVERS_ZERO)
    {
        safety_timer->stop();
        resetPSS();

    }

    if (!state_RB && !state_RBS)
    {
        RB_press_timer->stop();
        RB_locked = false;
    }

    if (!state_RB)
    {
        RB_allow_timer->stop();
    }

    if (!state_RBS)
    {
        RBS_allow_timer->stop();
    }

    if (state_RB && !RB_locked)
    {
        RB_press_timer->start();
        RB_allow_timer->start();
    }

    if (allow_RB && !RB_press_timer->isStarted() && !RB_locked)
    {
        resetPSS();
        allow_RB = false;
        RB_press_timer->stop();
        RB_allow_timer->stop();
    }

    if (state_RBS && !RB_locked)
    {
        // Если отбиваем красный, то включаем белый
        // if (is_red.getState())
        // {
        //     is_red.reset();
        // }
        RB_press_timer->start();
        RBS_allow_timer->start();
    }

    if (allow_RBS && !RB_press_timer->isStarted() && !RB_locked)
    {
        epk_state.set();
        resetPSS();
        resetPropusk();
        allow_RBS = false;
        RB_press_timer->stop();
        RBS_allow_timer->stop();
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::ode_system(const state_vector_t &Y,
                              state_vector_t &dYdt, double t)
{
    Q_UNUSED(Y)
    Q_UNUSED(dYdt)
    Q_UNUSED(t)
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::load_config(CfgReader &cfg)
{
    Q_UNUSED(cfg)
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::alsn_process(int code_alsn)
{
    // Отрезаем сигнал с дешифратора АЛСН при маневровом режиме
    if (is_shinting_mode)
    {
        code_alsn = ALSN::NO_CODE;
    }

    switch (code_alsn)
    {
    case ALSN::NO_CODE:
        {
            if (old_code_alsn == ALSN::YELLOW)
            {
                lamp_on(RED_YELLOW_LAMP);
                lamp_on(WHITE_LAMP, false);
            }
            // if (is_lamp_on(RED_YELLOW_LAMP))
            // {
            //     lamp_on(RED_LAMP);
            //     is_red.set();
            // }
            else
            {
                if (!is_red.getState())
                    lamp_on(WHITE_LAMP);
            }

            break;
        }
    case ALSN::RED_YELLOW:
        {
            if (!is_lamp_on(RED_YELLOW_LAMP))
            {
                setPSS();
            }

            lamp_on(RED_YELLOW_LAMP);

            break;
        }

    case ALSN::YELLOW:
        {
            lamp_on(YELLOW_LAMP);

            break;
        }

    case ALSN::GREEN:
        {
            lamp_on(GREEN_LAMP);

            break;
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::off_all_lamps()
{
    // Очищаем состояние ламп
    std::fill(lamps.begin(), lamps.end(), false);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::lamp_on(size_t lamp_idx, bool all_off)
{
    if (all_off)
        off_all_lamps();
    lamps[lamp_idx] = true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::lamp_off(size_t lamp_idx)
{
    lamps[lamp_idx] = false;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool SafetyDevice::is_lamp_on(size_t lamp_idx)
{
    return lamps[lamp_idx];
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::setPSS()
{
    pss_lamp = 1.0f;

    if (!pss_timer->isStarted())
    {
        pss_timer->start();
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::resetPSS()
{
    pss_lamp = 0.0f;
    pss_timer->stop();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::setPropusk()
{
    propusk_lamp = 1.0f;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::resetPropusk()
{
    propusk_lamp = 0.0f;
}

void SafetyDevice::configureTimer(double min_timeout, double max_timeout)
{
    safety_timer->setTimeout(min_timeout, max_timeout);
    if (safety_timer->isStarted())
        safety_timer->reset();
    safety_timer->start();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::onSafetyTimer()
{
    setPSS();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::onPSSTimer()
{
    setPropusk();
    epk_state.reset();
}

//------------------------------------------------------------------------------
// Слишком длительное зажатие РБ/РБС -> система считает проверку невалидной
// и разрывает цепь питания ЭПК
//------------------------------------------------------------------------------
void SafetyDevice::onRBLocked()
{
    allow_RB = false;
    allow_RBS = false;
    epk_state.reset();
    RB_press_timer->stop();
    RB_locked = true;
    RB_allow_timer->stop();
    RBS_allow_timer->stop();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::onRBAllow()
{
    allow_RB = true;
    RB_allow_timer->stop();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::onRBSAllow()
{
    allow_RBS = true;
    RBS_allow_timer->stop();
}