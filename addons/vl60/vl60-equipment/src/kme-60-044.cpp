#include    "kme-60-044.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
ControllerKME_60_044::ControllerKME_60_044(QObject *parent)
    : Device(parent)
{
    connect(&incMainPos, &Timer::process, this, &ControllerKME_60_044::incMain);

    connect(&decMainPos, &Timer::process, this, &ControllerKME_60_044::decMain);

    connect(&incReversPos, &Timer::process, this, &ControllerKME_60_044::incRevers);

    connect(&decReversPos, &Timer::process, this, &ControllerKME_60_044::decRevers);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
ControllerKME_60_044::~ControllerKME_60_044()
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::allowReversHandle(bool allow)
{
    is_reverse_handle_allowed = allow;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool ControllerKME_60_044::isReversHandleAllowed() const
{
    return is_reverse_handle_allowed;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::insertReversHandle(bool insert)
{
    insert = insert && is_reverse_handle_allowed;

    if (insert)
    {
        // Вставляем реверсивную рукоятку
        is_revers_handle.set();
        return;
    }

    // Извлечение реверсивной рукоятки только в нулевом положении
    if (revers_pos == REVERS_ZERO)
    {
        is_revers_handle.reset();
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool ControllerKME_60_044::isReversHandle() const
{
    return is_revers_handle.getState();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::setReversHandlePos(int pos)
{
    // При извлечённой реверсивной рукоятке реверсивный вал всегда в нуле
    if (!is_revers_handle.getState())
    {
        revers_pos = REVERS_ZERO;
        return;
    }

    if ((pos < REVERS_BACKWARD) || (pos > REVERS_OP3))
        return;

    // При ненулевом положении главной рукоятки реверс не переключается через 0
    if (main_pos != POS_ZERO)
    {
        if (revers_pos == REVERS_BACKWARD)
            return;

        if ((revers_pos >= REVERS_FORWARD) && (pos < REVERS_FORWARD))
            return;
    }

    if (revers_pos == pos)
        return;

    revers_pos = pos;
    sounds[REVERS_CHANGE_POS_SOUND].play();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
float ControllerKME_60_044::getReversHandlePos() const
{
    return revers_handle_pos;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::setMainHandlePos(int pos)
{
    if ((pos < POS_BV) || (pos > POS_AP))
        return;

    // Блокировка поворота главной рукоятки при нулевом положении реверсивной
    if (revers_pos == REVERS_ZERO)
        pos = POS_ZERO;

    if (main_pos == pos)
        return;

    main_pos = pos;
    sounds[MAIN_CHANGE_POS_SOUND].play();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
float ControllerKME_60_044::getMainHandlePos() const
{
    return main_handle_pos;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
QString ControllerKME_60_044::getMainHandlePosName() const
{
    return positions_names[main_pos];
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
km_state_t ControllerKME_60_044::getState() const
{
    return state;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
sound_state_t ControllerKME_60_044::getSoundState(size_t idx) const
{
    if (idx < NUM_SOUNDS)
    {
        return sounds[idx];
    }

    return is_revers_handle.getSoundState(idx - NUM_SOUNDS);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
float ControllerKME_60_044::getSoundSignal(size_t idx) const
{
    if (idx < NUM_SOUNDS)
    {
        return sounds[idx].createSoundSignal();
    }

    return is_revers_handle.getSoundSignal(idx - NUM_SOUNDS);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::preStep(state_vector_t &Y, double t)
{
    Q_UNUSED(Y)
    Q_UNUSED(t)

    std::fill(state.pos_state.begin(), state.pos_state.end(), false);
    state.pos_state[static_cast<size_t>(main_pos)] = true;

    state.revers_ref_state = std::clamp(revers_pos - 1, -1, 1);

    state.field_loosen_pos = pf(revers_pos - 2);

    /*if (main_pos < POS_ZERO)
        main_handle_pos = static_cast<float>(main_pos - 2) / 2.0f;
    else
        main_handle_pos = static_cast<float>(main_pos - 2) / 5.0f;*/

    /*if (revers_pos < 0)
        revers_handle_pos = static_cast<float>(revers_pos - 2);
    else
        revers_handle_pos = static_cast<float>(revers_pos - 1) / 4.0f;*/
    main_handle_pos = main_pos;
    revers_handle_pos = revers_pos;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::ode_system(const state_vector_t &Y,
                                      state_vector_t &dYdt,
                                      double t)
{
    Q_UNUSED(Y)
    Q_UNUSED(dYdt)
    Q_UNUSED(t)
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::load_config(CfgReader &cfg)
{
    Q_UNUSED(cfg)
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::soundMainChangePos()
{
    sounds[MAIN_CHANGE_POS_SOUND].play();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::soundReversChangePos()
{
    sounds[REVERS_CHANGE_POS_SOUND].play();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::incMain()
{
    setMainHandlePos(main_pos + 1);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::decMain()
{
    setMainHandlePos(main_pos - 1);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::incRevers()
{
    setReversHandlePos(revers_pos + 1);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void ControllerKME_60_044::decRevers()
{
    setReversHandlePos(revers_pos - 1);
}
