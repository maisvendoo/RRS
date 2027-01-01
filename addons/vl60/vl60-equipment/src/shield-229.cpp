#include    "shield-229.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
Shield_229::Shield_229(QObject* parent) : Device(parent)
{
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Shield_229::setTumblerState(size_t tumbler_idx, bool state)
{
    state ? tumblers[tumbler_idx].set() : tumblers[tumbler_idx].reset();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool Shield_229::getTumblerState(size_t tumbler_index) const
{
    return tumblers[tumbler_index].getState();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
float Shield_229::getTumblerSoundSignal(size_t tumbler_idx, size_t idx)
{
    return tumblers[tumbler_idx].getSoundSignal(idx);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Shield_229::ode_system(const state_vector_t &Y,
                                   state_vector_t &dYdt,
                                   double t)
{
    (void) Y;
    (void) dYdt;
    (void) t;
}
