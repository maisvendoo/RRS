#ifndef     COUPLING_SA3_H
#define     COUPLING_SA3_H

#include    "coupling.h"

//------------------------------------------------------------------------------
// Автосцепка са-3
//------------------------------------------------------------------------------
class CouplingSA3 : public Coupling
{
public:

    CouplingSA3(QObject* parent = nullptr);

    ~CouplingSA3();

    /// Переопределение управления сцепкой
    virtual void setCouplingOperatingState(double state) override;

    /// Переопределение сцепления, для отмены срабатывания замкодержателя
    virtual void couple() override;

    /// Переопределение расцепления, для срабатывания замкодержателя
    virtual void uncouple() override;

    virtual void step(double t, double dt) override;

private:

    /// Признак сработавшего замкодержателя (замок расцеплен до разведения автосцепок)
    bool is_lockkeeper_working;

    void load_config(CfgReader& cfg) override;
};

#endif // COUPLING_SA3_H
