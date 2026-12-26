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

int getLampsRank(uint8_t mask)
{
    if (mask & RED_LAMP)
        return 1; // Красный (самый строгий)
    if (mask & RED_YELLOW_LAMP)
        return 2; // КЖ (в т.ч. КЖ + Белый)
    if (mask & WHITE_LAMP)     
        return 3; // Белый
    if (mask & YELLOW_LAMP)
        return 4; // Жёлтый
    if (mask & GREEN_LAMP)
        return 5; // Зелёный
    return 0; // Лампы погашены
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
        lamps.reset(ALSNLamps::NONE_LAMP);
        // Гасим лампы ПСС и пропуска
        resetPSS();
        resetPropusk();
        is_red.reset();
        epk_state.reset();
        safety_timer->stop();
        allow_RB = false;
        allow_RBS = false;
        RB_locked = false;
        RB_press_timer->stop();
        RB_allow_timer->stop();
        RBS_allow_timer->stop();
        cur_mode = UKBMMode::WATCH_CHECK_SOUND;
        return;
    }

    // Включаем лампы на ЛС в соответствии с кодом АЛСН
    alsn_process();

    // Тумблер А1 - выкл, А2 - Н // некорректная комбинация тумблеров - разрыв цепи ЭПК
    if (!power_tumbler && mode_tumbler)
    {
        // УКБМ выключен -> выключаем его лампы
        resetPSS();
        resetPropusk();
        // останавливаем таймер безопасности и срываем ЭПК
        safety_timer->stop();
        epk_state.reset();
        cur_mode = UKBMMode::WATCH_CHECK_SOUND;
        return;
    }

    uint8_t cur_lamps = lamps.current();

    // если АЛСН обновил лампы на более запрещающий - проводим проверку бдительности
    if (lamps.hasChanged())
    {
        int prev_rank = getLampsRank(lamps.previous());
        int cur_rank  = getLampsRank(cur_lamps);

        // Если огонь сменился на более запрещающий (и это не включение после погашенных ламп)
        if (prev_rank > 0 && cur_rank < prev_rank)
        {
            cur_mode = UKBMMode::WATCH_CHECK_SOUND;
            epk_state.reset();
        }
    }

    // Тумблер А1 - вкл, А2 - Тест
    if (power_tumbler && !mode_tumbler)
    {
        configureTimer(test_mode_min, test_mode_max);
    }
    else if (!power_tumbler && !mode_tumbler)
    {
        configureTimer(off_mode_min, off_mode_max);
    }
    else
    {
        if (cur_lamps & RED_LAMP)
        {
            is_red.set();
            if (v_kmh > red_overspeed)
            {
                cur_mode = UKBMMode::WATCH_CHECK_SOUND;
                epk_state.reset();
                RB_locked = true;
                allow_RB = false;
                allow_RBS = false;
                RB_press_timer->stop();
                RB_allow_timer->stop();
                RBS_allow_timer->stop();
                return;
            }
        }
        else if (cur_lamps & RED_YELLOW_LAMP)
        {
            // начало движения на КЖ - проверяем бдительность кнопкой Сброса/Установки КЖ
            if (revers_handle_pos.hasChanged() && revers_handle_pos.previous() == REVERS_ZERO && epk_state.getState())
            {
                cur_mode = UKBMMode::WATCH_CHECK_BYR;
                epk_state.reset();
            }
            if (v_kmh > red_yellow_overspeed)
            {
                cur_mode = UKBMMode::WATCH_CHECK_SOUND;
                epk_state.reset();
                RB_locked = true;
                allow_RB = false;
                allow_RBS = false;
                RB_press_timer->stop();
                RB_allow_timer->stop();
                RBS_allow_timer->stop();
                return;
            }
        }

        // Скат -> сразу срыв ЭПК
        if (v_kmh > min_control_speed && revers_handle_pos.current() == REVERS_ZERO)
        {
            safety_timer->stop();
            epk_state.reset();
            // блокируем РБ(С)
            cur_mode = UKBMMode::NORMAL;
        }
        // Скорость ниже минимально контроллируемой и реверсивка в нейтралке = стоим, проверки не проводим
        else if (v_kmh <= min_control_speed && revers_handle_pos.current() == REVERS_ZERO)
        {
            safety_timer->stop();
        }
        // Скорость ниже минимально контроллируемой и реверсивка не в нейтралке = в движении,
        // включаем проверку бдительности на 20-30с
        else if (v_kmh <= min_control_speed && revers_handle_pos.current() != REVERS_ZERO)
        {
            configureTimer(low_speed_min, low_speed_max);
        }
        // горит лампа пропуск - ускоренная проверка бдительности
        else if (propusk_lamp.current() || (cur_lamps & YELLOW_LAMP) || (cur_lamps & RED_YELLOW_LAMP) || (cur_lamps & RED_LAMP))
        {
            configureTimer(restrictive_min, restrictive_max);
        }
        else if (cur_lamps & GREEN_LAMP)
        {
            if (enable_green_check)
                configureTimer(green_min, green_max);
            else
                safety_timer->stop();
        }
        else if (cur_lamps & WHITE_LAMP)
        {
            configureTimer(white_min, white_max);
        }
    }

    if (!state_RB && !state_RBS)
    {
        RB_press_timer->stop();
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

    if (state_RBS && !RB_locked)
    {
        RB_press_timer->start();
        RBS_allow_timer->start();
    }

    if (state_YR.hasChanged() && state_YR.current() && cur_mode != UKBMMode::WATCH_CHECK_BYR)
    {
        uint8_t new_lamps = lamps.current();
        if (state_RBS && (new_lamps & RED_LAMP))
        {
            new_lamps &= ~RED_LAMP;
            new_lamps |= WHITE_LAMP;
        }
        else if (new_lamps & WHITE_LAMP)
        {
            if (new_lamps & RED_YELLOW_LAMP)
                new_lamps &= ~RED_YELLOW_LAMP;
            else
                new_lamps |= RED_YELLOW_LAMP;
        }
        lamps.pushIfChanged(new_lamps);
    }

    switch (cur_mode)
    {
        case UKBMMode::NORMAL:
        {
            break;
        }
        case UKBMMode::WATCH_CHECK_PSS:
        {
            if (check_RB())
            {
                reset_RB();
                resetPropusk();
                cur_mode = UKBMMode::NORMAL;
            }
            else if (enable_rbs_for_pss && check_RBS())
            {
                reset_RBS();
                resetPropusk();
                cur_mode = UKBMMode::NORMAL;
            }
            break;
        }
        case UKBMMode::WATCH_CHECK_PROPUSK:
        {
            if (check_RB() && !(lamps.current() & RED_YELLOW_LAMP) && !propusk_lamp.hasChanged())
            {
                reset_RB();
                cur_mode = UKBMMode::NORMAL;
                epk_state.set();
            }
            else if (check_RBS())
            {
                reset_RBS();
                cur_mode = UKBMMode::NORMAL;
            }
            break;
        }
        case UKBMMode::WATCH_CHECK_SOUND:
        {
            if (!power_tumbler && check_RB())
            {
                reset_RB();
                cur_mode = UKBMMode::NORMAL;
            }
            else if (power_tumbler && check_RBS())
            {
                reset_RBS();
                resetPropusk();
                cur_mode = UKBMMode::NORMAL;
            }
            break;
        }
        case UKBMMode::WATCH_CHECK_BYR:
        {
            if (state_YR.current())
            {
                epk_state.set();
                cur_mode = UKBMMode::NORMAL;
            }
            else if (enable_rbs_for_byr && check_RBS())
            {
                reset_RBS();
                epk_state.set();
                cur_mode = UKBMMode::NORMAL;
            }
        }
    }

    if (!state_RB)
    {
        allow_RB = false;
    }

    if (!state_RBS)
    {
        allow_RBS = false;
    }
}

bool SafetyDevice::check_RB()
{
    return allow_RB && !RB_press_timer->isStarted() && !RB_locked;
}

bool SafetyDevice::check_RBS()
{
    return allow_RBS && !RB_press_timer->isStarted() && !RB_locked;
}

void SafetyDevice::reset_RB()
{
    resetPSS();
    allow_RB = false;
    RB_press_timer->stop();
    RB_allow_timer->stop();
    if (!power_tumbler)
        epk_state.set();
}

void SafetyDevice::reset_RBS()
{
    epk_state.set();
    resetPSS();
    allow_RBS = false;
    RB_press_timer->stop();
    RBS_allow_timer->stop();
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
    QString secName = "Device";

    cfg.getBool(secName, "EnableGreenCheck", enable_green_check);

    cfg.getBool(secName, "EnableRBSforBYR", enable_rbs_for_byr);
    cfg.getBool(secName, "EnableRBSforPSS", enable_rbs_for_pss);

    cfg.getDouble(secName, "PSSTimerMin", pss_timer_min);
    cfg.getDouble(secName, "PSSTimerMax", pss_timer_max);
    pss_timer->setTimeout(pss_timer_min, pss_timer_max);

    cfg.getDouble(secName, "RBAllowTimeout", rb_allow_timeout);
    RB_allow_timer->setTimeout(rb_allow_timeout);

    cfg.getDouble(secName, "RBSAllowTimeout", rbs_allow_timeout);
    RBS_allow_timer->setTimeout(rbs_allow_timeout);

    cfg.getDouble(secName, "RBPressTimeout", rb_press_timeout);
    RB_press_timer->setTimeout(rb_press_timeout);

    cfg.getDouble(secName, "MinControlSpeed", min_control_speed);
    cfg.getDouble(secName, "RedOverspeed", red_overspeed);
    cfg.getDouble(secName, "RedYellowOverspeed", red_yellow_overspeed);

    cfg.getDouble(secName, "TestModeMin", test_mode_min);
    cfg.getDouble(secName, "TestModeMax", test_mode_max);
    cfg.getDouble(secName, "OffModeMin", off_mode_min);
    cfg.getDouble(secName, "OffModeMax", off_mode_max);
    cfg.getDouble(secName, "LowSpeedMin", low_speed_min);
    cfg.getDouble(secName, "LowSpeedMax", low_speed_max);
    cfg.getDouble(secName, "RestrictiveMin", restrictive_min);
    cfg.getDouble(secName, "RestrictiveMax", restrictive_max);
    cfg.getDouble(secName, "GreenMin", green_min);
    cfg.getDouble(secName, "GreenMax", green_max);
    cfg.getDouble(secName, "WhiteMin", white_min);
    cfg.getDouble(secName, "WhiteMax", white_max);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::alsn_process()
{
    // отсекаем основную логику если в режиме маневрирования
    if (is_shinting_mode)
    {
        is_red.reset();
        lamps.reset(ALSNLamps::WHITE_LAMP);
        return;
    }
    code_alsn.pushIfChanged(raw_code_alsn);

    uint8_t new_lamps = ALSNLamps::NONE_LAMP;
    switch (code_alsn.current())
    {
        case ALSN::NO_CODE:
        {
            if (code_alsn.previous() == ALSN::RED_YELLOW || is_red.getState())
            {
                if (code_alsn.hasChanged())
                    new_lamps = ALSNLamps::RED_LAMP;
                else
                {
                    if (lamps.current() & WHITE_LAMP)
                    {
                        if (lamps.current() & RED_YELLOW_LAMP)
                        {
                            new_lamps = RED_YELLOW_LAMP | WHITE_LAMP;
                        }
                        else
                        {
                            new_lamps = WHITE_LAMP;
                        }
                    }
                    else
                    {
                        new_lamps = RED_LAMP;
                    }
                }
                is_red.set();
            }
            else if (code_alsn.previous() == ALSN::YELLOW)
            {
                if (code_alsn.hasChanged())
                    new_lamps = ALSNLamps::RED_YELLOW_LAMP | ALSNLamps::WHITE_LAMP;
                else
                {
                    if (lamps.current() & RED_YELLOW_LAMP)
                    {
                        new_lamps = RED_YELLOW_LAMP | WHITE_LAMP;
                    }
                    else
                    {
                        new_lamps = WHITE_LAMP;
                    }
                }
            }
            else
            {
                new_lamps = ALSNLamps::WHITE_LAMP;
            }
            break;
        }
        case ALSN::RED_YELLOW:
        {
            is_red.reset();
            new_lamps = ALSNLamps::RED_YELLOW_LAMP;
            break;
        }
        case ALSN::YELLOW:
        {
            is_red.reset();
            new_lamps = ALSNLamps::YELLOW_LAMP;
            break;
        }
        case ALSN::GREEN:
        {
            is_red.reset();
            new_lamps = ALSNLamps::GREEN_LAMP;
            break;
        }
    }
    lamps.pushIfChanged(new_lamps);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::setPSS()
{
    cur_mode = UKBMMode::WATCH_CHECK_PSS;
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
    propusk_lamp.pushIfChanged(1.0f);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::resetPropusk()
{
    propusk_lamp.pushIfChanged(0.0f);
}

void SafetyDevice::configureTimer(double min_timeout, double max_timeout)
{
    if (max_timeout == safety_timer->getMaxTimeout() && min_timeout == safety_timer->getMinTimeout())
    {
        safety_timer->start();
        return;
    }
    safety_timer->setTimeout(min_timeout, max_timeout);
    safety_timer->reset();
    safety_timer->start();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::onSafetyTimer()
{
    if (power_tumbler)
    {
        setPSS();
    }
    else
    {
        cur_mode = UKBMMode::WATCH_CHECK_SOUND;
        epk_state.reset();
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void SafetyDevice::onPSSTimer()
{
    cur_mode = UKBMMode::WATCH_CHECK_PROPUSK;
    resetPSS();
    setPropusk();
    epk_state.reset();
}

//------------------------------------------------------------------------------
// Слишком длительное зажатие РБ/РБС -> система считает проверку невалидной
// и разрывает цепь питания ЭПК
//------------------------------------------------------------------------------
void SafetyDevice::onRBLocked()
{
    cur_mode = UKBMMode::WATCH_CHECK_SOUND;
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