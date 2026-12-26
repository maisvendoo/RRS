#ifndef     ALSN_UKBM_H
#define     ALSN_UKBM_H

#include    <device.h>
#include    <ALSN-struct.h>

#include    "physics.h"
#include    "timer.h"
#include    "trigger.h"
#include    "tracker.h"

enum ALSNLamps : uint8_t
{
    NONE_LAMP = 0,
    RED_LAMP = 1 << 0,
    RED_YELLOW_LAMP = 1 << 1,
    YELLOW_LAMP = 1 << 2,
    GREEN_LAMP = 1 << 3,
    WHITE_LAMP = 1 << 4,
};

enum UKBMMode
{
    NORMAL = 0,
    WATCH_CHECK_PSS = 1, // Базовая проверка бдительности путём зажигания ПСС
    WATCH_CHECK_PROPUSK = 2, // Проверка бдительности после пропуска ПСС и появления свиста ЭПК
    WATCH_CHECK_SOUND = 3, // Проверка бдительности сразу свистом ЭПК
    WATCH_CHECK_BYR = 4, // Проверка бдительности нажатием кнопки
};

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
class SafetyDevice : public Device
{
public:

    SafetyDevice(QObject *parent = nullptr);

    ~SafetyDevice();

    void step(double t, double dt) override;

    /// Прием кода АЛСН
    void setAlsnCode(int code_alsn)
    {
        raw_code_alsn = code_alsn;
    }

    /// Прием состояния РБ
    void setRBstate(bool state) { state_RB = state; }

    /// Прием состояния РБС
    void setRBSstate(bool state) { state_RBS = state; }

    void setReversHandlePos(float pos) { revers_handle_pos.pushIfChanged(pos); }

    /// Прием сигнала от переключателя маневрового режима
    void setShuntingModeState(bool is_shunting_mode)
    {
        this->is_shinting_mode = is_shunting_mode;
    }

    /// Прием скорости от скоростемера
    void setVelocity(double v) { v_kmh = v * Physics::kmh; }

    void setKeyEPK(bool key_epk) { this->key_epk = key_epk; }

    void setPowerTumbler(bool state) { power_tumbler = state; }

    void setModeTumbler(bool state) { mode_tumbler = state; }
    
    void setButtonYR(bool state) { state_YR.pushIfChanged(state); }

    /// Выдача состояния цепи удерживающей катушки ЭПК
    bool getEPKstate() { return epk_state.getState(); }

    float getGreenLamp() const { return static_cast<float>((lamps.current() & GREEN_LAMP) != 0); }

    float getYellowLamp() const { return static_cast<float>((lamps.current() & YELLOW_LAMP) != 0); }

    float getRedYellowLamp() const { return static_cast<float>((lamps.current() & RED_YELLOW_LAMP) != 0); }

    float getRedLamp() const { return static_cast<float>((lamps.current() & RED_LAMP) != 0); }

    float getWhiteLamp() const { return static_cast<float>((lamps.current() & WHITE_LAMP) != 0); }

    float getStatePSS() const { return pss_lamp; }
    float getStatePropusk() const { return propusk_lamp.current(); }

private:

    int raw_code_alsn = 0;
    Tracker<int> code_alsn{0};

    bool state_RB = false;

    bool state_RBS = false;

    Tracker<bool> state_YR{false};
    
    bool allow_RB = false;
    bool allow_RBS = false;
    bool RB_locked = false;

    /// Тумблер А1 - вкл/выкл
    bool power_tumbler = true;
    /// Тумблер А2 - Н/Тест
    bool mode_tumbler = true;

    int cur_mode = NORMAL;

    Tracker<float> revers_handle_pos{0.0f};

    // Документы говорят надо держать 1-2с, так что взял ~среднее среднего значение для минимума
    Timer *RB_allow_timer = new Timer(1.2, false, this);
    Timer *RBS_allow_timer = new Timer(1.2, false, this);

    Timer *RB_press_timer = new Timer(7.0, false, this);

    // На ВЛ60 у нас установлен тут скоростемер 3СЛ2М со шкалой до 150км/ч, мин. контроллируемая скорость - 10км/ч
    double v_kmh = 0.0;

    bool key_epk = false;

    Trigger is_red;

    Tracker<uint8_t> lamps;

    Trigger epk_state;

    Timer *safety_timer = new Timer(20.0, false, this, 30.0, true);

    /// состяоние ламп ПСС
    float pss_lamp = 0.0f;

    /// таймер ПСС
    Timer *pss_timer = new Timer(6.0, false, this, 8.0, true);

    /// состояние лампы пропуск
    Tracker<float> propusk_lamp{0.0f};

    /// Признак маневрового режима
    bool is_shinting_mode = false;

    /// Включена ли периодическая проверка бдительности на зелёный огонь
    bool enable_green_check = false;

    /// Возможность отбивать проверку КЖ через РБС
    bool enable_rbs_for_byr = false;

    /// Возможность отбивать ПСС через РБС
    bool enable_rbs_for_pss = false;

    // Параметры таймеров и проверок (читаются из конфига)
    double pss_timer_min = 6.0;
    double pss_timer_max = 8.0;
    double rb_allow_timeout = 1.2;
    double rbs_allow_timeout = 1.2;
    double rb_press_timeout = 7.0;

    double min_control_speed = 10.0;
    double red_overspeed = 21.0;
    double red_yellow_overspeed = 61.0;

    double test_mode_min = 5.0;
    double test_mode_max = 8.0;
    double off_mode_min = 20.0;
    double off_mode_max = 30.0;
    double low_speed_min = 20.0;
    double low_speed_max = 30.0;
    double restrictive_min = 20.0;
    double restrictive_max = 30.0;
    double green_min = 90.0;
    double green_max = 120.0;
    double white_min = 70.0;
    double white_max = 90.0;

    void preStep(state_vector_t &Y, double t) override;

    void ode_system(const state_vector_t &Y, state_vector_t &dYdt, double t) override;

    void load_config(CfgReader &cfg) override;

    void alsn_process();

    void setPSS();

    void resetPSS();

    void setPropusk();

    void resetPropusk();

    void configureTimer(double min_timeout, double max_timout);
    
    bool check_RB();
    bool check_RBS();

    void reset_RB();
    void reset_RBS();

private slots:

    void onSafetyTimer();

    void onPSSTimer();

    void onRBLocked();

    void onRBAllow();

    void onRBSAllow();
};

#endif // ALSN_UKBM_H
