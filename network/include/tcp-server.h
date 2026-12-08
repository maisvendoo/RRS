#ifndef     TCP_SERVER_H
#define     TCP_SERVER_H

#include    <QTcpServer>
#include    <QMap>
#include    <QSet>
#include    <network-export.h>
#include    <network-data-types.h>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
class NETWORK_EXPORT TcpServer : public QObject
{
    Q_OBJECT

public:

    TcpServer(QObject *parent = nullptr);

    ~TcpServer();

    bool init(QString cfg_path);

    void setRouteInfo(QByteArray data)
    {
        this->route_info = data;
    }
    void setVehiclesInfo(QByteArray data)
    {
        this->vehicles_info = data;
    }
    void setStationsData(QByteArray data)
    {
        this->stations_data = data;
    }

    void updatePlayers(QByteArray players_data, double t);

    void updateVehiclesPos(QByteArray vehicles_pos, double t);

    void updateVehiclesState(QByteArray vehicles_state, double t);

    void updateVehicleControlled(QByteArray vehicles_state, int client_id, double t);

    void updateTrainsInfo(QByteArray trains_state);

    void updateTrainProfile(QByteArray profile_data, double t);

    /// Есть ли клиенты, запросившие обновление профилей поездов
    bool hasTrainProfileSubscribers() const
    {
        return !clients_for_train_profile_updates.empty();
    }

    /// Максимальные запрошенные дальности профиля назад/вперёд, м,
    /// по всем подписчикам
    void getTrainProfileExtents(double &backward_m, double &forward_m) const
    {
        backward_m = 4000.0;
        forward_m = 4000.0;
        for (auto client_socket : clients_for_train_profile_updates)
        {
            auto it = clients_data.find(client_socket);
            if (it == clients_data.end())
                continue;
            const client_data_t &client = it.value();
            if (client.profile_backward > backward_m)
                backward_m = client.profile_backward;
            if (client.profile_forward > forward_m)
                forward_m = client.profile_forward;
        }
    }

signals:

    void requestTopologyData(QByteArray &topology_data);

    void requestSignalsData(QByteArray &signals_data);

    void requestTopologyModules(QByteArray& modules_data);

    void sigSwitchCommand(QByteArray& switch_command);

    void sigSignalCommand(QByteArray& signal_command);

    void sigBuildRouteCommand(QByteArray& route_command);

    void sigTrainRouteCommand(QByteArray& route_command);

    void sigShuntingRouteCommand(QByteArray& route_command);

    void sigVehicleControl(QByteArray& control_data, int client_id);

    void sigResetVehicleControl(int client_id);

    void sigControlledChange(uint16_t controlled_vehicle, uint16_t current_vehicle, uint16_t cabine_idx, bool need_debug_msg, int client_id);

    void sigRenameTrain(int train_idx, QString new_name);

    void sigReverseTrain(int train_idx);

    void sigSetSimSpeed(int speed_factor);

    void sigSetVehicleControlCommand(int vehicle_idx,
                                     int cab_idx,
                                     uint16_t id,
                                     float value,
                                     std::vector<float> params,
                                     std::int8_t priority);

    void sigSetVehicleControlPriority(int vehicle_idx, std::int8_t priority);

    void sigRequestVehicleSignals(int vehicle_idx, QByteArray &response_data);

private:

    quint16 port = 1992;

    QTcpServer *server = nullptr;

    int clients_last_id = 0;

    QMap<QTcpSocket*, client_data_t> clients_data;

    QSet<QTcpSocket*> clients_for_players_info_updates;

    QSet<QTcpSocket*> clients_for_topology_updates;

    QSet<QTcpSocket*> clients_for_signals_updates;

    QSet<QTcpSocket*> clients_for_topology_modules_updates;

    QSet<QTcpSocket*> clients_for_trains_updates;

    QSet<QTcpSocket*> clients_for_vehicles_pos_updates;

    QSet<QTcpSocket*> clients_for_vehicles_updates;

    QSet<QTcpSocket*> clients_for_vehicle_controlled_updates;

    QSet<QTcpSocket*> clients_for_train_profile_updates;

    QByteArray recvBuff;

    QByteArray route_info;

    QByteArray vehicles_info;

    QByteArray stations_data;

    struct control_input_init_t
    {
        int vehicle_idx;
        int cab_idx;
        int signal_id;
        float value;

        bool match(int v, int c, int s) const
        {
            return vehicle_idx == v && cab_idx == c && signal_id == s;
        }
    };
    QVector<control_input_init_t> pending_input_inits;

    QByteArray vehicles_state;

    QByteArray trains_state;

    uint32_t wait_data_size = 0;

    bool is_first_data = true;

    bool is_log_control_commands = false;

    void process_client_request(client_data_t &client_data);

    void send_route_info(client_data_t &client_data);

    void send_topology_data(client_data_t &client_data);

    void send_topology_modules(client_data_t &client_data);

    //void send_topology_state(client_data_t &client_data);

    void send_signals_data(client_data_t &client_data);

    void send_stations_data(client_data_t &client_data);

    //void send_signals_state(client_data_t &client_data);

    void send_vehicles_info(client_data_t &client_data);

    void send_trains_info(client_data_t &client_data);

    void send_data(QTcpSocket *client_socket, network_data_t& net_data);

    void remove_client(QTcpSocket* socket);

public slots:

    void slotNewConnection();

    void slotClientDisconnected();

    void slotReceive();

    void slotSendSwitchState(QByteArray sw_state);

    void slotSendTrajBusyState(QByteArray busy_state);

    void slotSendTopologyModuleState(QByteArray module_state);

    void slotUpdateSignal(QByteArray signal_data);

    void slotInitClientInputSignal(int vehicle_idx, int cab_idx, int signal_id, float value);
};

#endif
