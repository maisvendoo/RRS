//------------------------------------------------------------------------------
//
//      Timer for execute periodic actions synchronously with ODE solving
//      (c) maisvendoo, 09/05/2019
//
//------------------------------------------------------------------------------

#ifndef     TIMER_H
#define     TIMER_H

#include    <QObject>
#include    <random>

#include    "device-export.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
class DEVICE_EXPORT Timer : public QObject
{
    Q_OBJECT

public:

    Timer(double min_timeout = 0.1, bool first_process = true, QObject *parent = nullptr, double max_timeout = -1.0, bool update_on_cycle = false);

    ~Timer();

    /// Step (excecuted in integraion step).
    /// When timeout is reached, emit process() and return true
    bool step(double t, double dt);

    /// Start timer
    void start();

    /// Stop timer
    void stop();

    /// Reset timer
    void reset();

    /// Check is timer started
    bool isStarted() const;

    /// Set timeout
    void setTimeout(double min_timeout, double max_timeout = -1.0);

    /// Get time
    double getTime();

    /// Get timeout
    double getTimeout();

    double getMaxTimeout();

    double getMinTimeout();

    void firstProcess(bool first_process);

    void setUpdateOnCycle(bool update);

signals:

    /// Signal for actions exectute
    void process();

private:

    /// Time counter
    double  tau;

    /// Timer  timeout
    double  timeout;

    double  min_timeout;
    double  max_timeout;

    bool update_on_cycle;

    /// First timer action
    bool    first_process;

    bool    fprocess_prev;

    /// is started flag
    bool    is_started;
    
    std::mt19937 gen;
    
    void updateTimeout();
};

#endif // TIMER_H
