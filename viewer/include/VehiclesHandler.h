#pragma once
#ifndef VEHICLES_HANDLER_H
#define VEHICLES_HANDLER_H

#include <simulator-info-struct.h>
#include <simulator-update-struct.h>
#include <autopilot-timetable.h>
#include <VehicleExterior.h>

#include <vsg/core/ref_ptr.h>
#include <vsg/nodes/Group.h>

#include <QObject>
#include <QString>
#include <QMap>
#include <QMutex>

#include <array>
#include <atomic>
#include <vector>

struct settings_t;
class SoundManager;

class QByteArray;

namespace vsg
{
    class Options;
    class Viewer;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
class VehiclesHandler final : public QObject
{
    Q_OBJECT

public:
    VehiclesHandler(const settings_t& settings, SoundManager* sound_manager, QObject* parent = nullptr);

    /// Get scene group
    vsg::ref_ptr<vsg::Group> getExterior() const noexcept;

    /// Info about current vehicle exterior
    VehicleExterior* getCurrentVehicle();
    int getCurrentVehicleIndex() const noexcept;
    int getControlledVehicleIndex() const noexcept;
    int getCurrentTrainIndex() const noexcept;

    bool isUpdated() const noexcept;

    int getSpeedFactor() const noexcept;

    simulator_time_t* getDateTime();

    QString getDebugMessage() const noexcept;

    // Обновление положения ПЕ в каждом кадре,
    // возвращает true если поменялась ближайшая к камере
    bool step(double t, double dt);

    bool selectNextTrain() noexcept;
    bool selectPrevTrain() noexcept;
    bool selectNextVehicle() noexcept;
    bool selectPrevVehicle() noexcept;

    bool selectControlVehicle() noexcept;
    bool returnToControlledVehicle() noexcept;

    void setUpdateCurrentVehicleToNearest(bool need_update) noexcept;
    void setCameraPos(const vsg::dvec3 eye_pos) noexcept;

    bool load(
        QByteArray& data,
        const settings_t& settings,
        vsg::ref_ptr<vsg::Options> options
    );

    /// Получить данные о графике движения, если таковые имеются в текущей ПЕ
    autopilot_timetable_t getTimetable()
    {
        autopilot_timetable_t timetable;

        if (cur_vehicle >= 0
            && static_cast<size_t>(cur_vehicle) < state_front.vehicles.size()
            && !state_front.vehicles[cur_vehicle].timetableData.isEmpty())
        {
            timetable.deserialize(state_front.vehicles[cur_vehicle].timetableData);
        }

        return timetable;
    }

    const std::vector<simulator_train_update_t>& getTrainsInfo() const
    {
        return update_trains.trains;
    }

    const simulator_vehicles_info_t& getVehiclesInfo() const
    {
        return vehicles_info;
    }

    void setCurrentVehicle(int vehicle_idx);

    const std::vector<VehicleExterior>& getVehicles() const
    {
        return vehicles;
    }

    /// Получить профиль пути поезда по его индексу (train_id)
    bool getTrainProfile(int train_id, simulator_train_profile_update_t& out) const;


    VehicleExterior* getVehicle(int index);

    int getVehiclesCount() const
    {
        return static_cast<int>(vehicles.size());
    }

public slots:
    void slotGetTrainsData(QByteArray& data);
    void slotGetVehiclesPosData(QByteArray& data);
    void slotGetVehiclesStateData(QByteArray& data);
    void slotGetVehicleControlled(QByteArray& data);
    void slotGetTrainProfileData(QByteArray& data);
    void slotVehicleControlInputInit(QByteArray& data);

signals:
    void updated();

    void sigSendVehicleControlCommand(const QByteArray &data);

    void sigCurrentVehicleChanged(int newIndex, int oldIndex);

    void sigCurrentTrainChanged(int new_train_id, int old_train_id);

private:
    void updateDebugString();

    /// Advance interpolation read head when client_time catches up
    void advanceInterpolation(double client_time);

private:
    SoundManager* sound_manager;

    /// Position data SPSC ring buffer (network thread writes, render thread reads)
    /// Writer and reader always access different slots — no lock needed,
    /// only pos_write/pos_count are atomic so the reader sees new data.
    static constexpr size_t POS_BUF_SIZE = 8;
    std::array<simulator_update_pos_t, POS_BUF_SIZE> pos_buf;
    std::atomic<size_t> pos_write{0};  ///< Next write slot
    std::atomic<size_t> pos_count{0};  ///< Frames received (saturates at POS_BUF_SIZE)
    size_t pos_read = 0;               ///< Current interpolation target (render thread only)
    size_t pos_read_prev = 0;          ///< Previous frame for interpolation (render thread only)

    std::atomic<double> ref_time{0.0};
    std::atomic<double> time_difference{0.0};
    double settings_delay = 0.17;

    /// Data about trains, received from server
    simulator_trains_update_t update_trains;

    /// Path profiles of trains, received from server (key = train_id)
    mutable QMutex profiles_mutex;
    QMap<int, simulator_train_profile_update_t> train_profiles;

    /// Vehicle state double buffer
    simulator_vehicles_update_t state_front;
    simulator_vehicles_update_t state_back;
    std::atomic<bool> is_new_state{false};

    /// Data about vehicles, received from server
    simulator_vehicles_info_t vehicles_info;

    /// Debug strings for controlled and current vehicles
    simulator_vehicle_controlled_update_t vehicle_controlled;

    /// Updated status
    bool is_updated = false;

    /// When free cam selected, set current vehicle to nearest
    bool update_cur_vehicle_to_nearest = false;
    vsg::dvec3 cur_camera_eye_pos = {0.0, 0.0, 0.0};

    /// Vehicle number which is a referenced for camera
    int cur_vehicle = 0;

    /// Vehicle number which is contorolled by user
    int controlled_vehicle = 0;

    /// Debug message for current and controlled vehicles from server
    QString debug_message;

    /// Train exterior scene group
    vsg::ref_ptr<vsg::Group> vehicles_node = vsg::Group::create();

    struct pending_input_init_t
    {
        int vehicle_idx;
        int cab_idx;
        int signal_id;
        float value;
    };
    QVector<pending_input_init_t> pending_input_inits;

    /// Info about vehicles exterior
    std::vector<VehicleExterior> vehicles;

    int m_prevVehicleIndex = -1;

    int m_prevTrainId = -1;

    void notifyVehicleChanged();

    void notifyCurrentTrainChanged();
};

#endif // VEHICLES_HANDLER_H
