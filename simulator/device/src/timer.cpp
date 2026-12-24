#include    "timer.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
Timer::Timer(double min_timeout, bool first_process, QObject *parent, double max_timeout, bool update_on_cycle)
    : QObject(parent)
    , tau(0.0)
    , timeout(min_timeout)
    , min_timeout(min_timeout)
    , max_timeout(max_timeout)
    , update_on_cycle(update_on_cycle)
    , first_process(first_process)
    , fprocess_prev(first_process)
    , is_started(false)
{
    updateTimeout();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
Timer::~Timer()
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool Timer::step(double t, double dt)
{
    Q_UNUSED(t)

    if (is_started)
    {
        if ( first_process || (tau >= timeout) )
        {
            emit process();
            tau = 0;
            first_process = false;

            if (update_on_cycle)
                updateTimeout();

            return true;
        }

        tau += dt;
    }
    return false;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Timer::start()
{
    if (is_started)
        return;

    is_started = true;
    reset();
    updateTimeout();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Timer::stop()
{
    is_started = false;
    reset();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Timer::reset()
{
    first_process = fprocess_prev;
    tau = 0.0;
    updateTimeout();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool Timer::isStarted() const
{
    return is_started;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Timer::setTimeout(double min_timeout, double max_timeout)
{
    this->min_timeout = min_timeout;
    this->max_timeout = max_timeout;
    updateTimeout();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
double Timer::getTime()
{
    return tau;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
double Timer::getTimeout()
{
    return timeout - tau;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
double Timer::getMaxTimeout()
{
    return max_timeout;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
double Timer::getMinTimeout()
{
    return min_timeout;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Timer::firstProcess(bool first_process)
{
    this->first_process = this->fprocess_prev = first_process;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Timer::setUpdateOnCycle(bool update)
{
    this->update_on_cycle = update;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void Timer::updateTimeout()
{
    if (max_timeout > min_timeout)
    {
        static thread_local std::mt19937 gen(std::random_device{}());
        std::uniform_real_distribution<double> dist(min_timeout, max_timeout);
        timeout = dist(gen);
    }
    else
    {
        timeout = min_timeout;
    }
}