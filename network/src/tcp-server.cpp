#include    <tcp-server.h>

#include    <CfgReader.h>
#include    <Journal.h>
#include    <simspeed-command.h>

#include    <QByteArray>
#include    <QDataStream>
#include    <QIODevice>
#include    <QTcpSocket>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
TcpServer::TcpServer(QObject *parent) : QObject(parent)
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
TcpServer::~TcpServer()
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool TcpServer::init(QString cfg_path)
{
    Journal::instance()->info("Starting init TCP-server...");

    CfgReader cfg;

    if (!cfg.load(cfg_path))
    {
        Journal::instance()->error("Can't load server config file from " + cfg_path);
        return false;
    }

    QString secName = "Server";
    int tmp = 0;
    if (cfg.getInt(secName, "port", tmp))
    {
        port = static_cast<quint16>(tmp);
    }

    // Адрес прослушивания. По умолчанию 0.0.0.0 - все интерфейсы
    // (прежнее поведение). Для прослушивания только локальной машины
    // следует указать 127.0.0.1
    QString host = "0.0.0.0";
    cfg.getString(secName, "listen_host", host);

    // Логировать команды управления
    cfg.getBool(secName, "IsLogControlCommands", is_log_control_commands);

    server = new QTcpServer(this);

    connect(server, &QTcpServer::newConnection, this, &TcpServer::slotNewConnection);

    if (!server->isListening())
    {
        if (server->listen(QHostAddress(host), port))
        {
            Journal::instance()->info(QString("TCP-server listen at %1:%2").arg(host).arg(port));
        }
        else
        {
            Journal::instance()->error(QString("Failed start TCP-server at %1:%2").arg(host).arg(port));
        }
    }

    return true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::process_client_request(client_data_t &client_data)
{
    switch (client_data.received_data.stype)
    {

    case STYPE_REQUEST_PLAYERS_INFO:
    {
        QDataStream stream(&client_data.received_data.data, QIODevice::ReadOnly);

        stream >> client_data.players_update_interval;

        /*Journal::instance()->info(QString("Received players update request for #%1 with interval %2")
                                      .arg(client_data.id).arg(client_data.players_update_interval, 5, 'f', 3));*/
        clients_for_players_info_updates.insert(client_data.socket);
        break;
    }
    case STYPE_REQUEST_ROUTE_INFO:
    {
        client_data.received_data.data.clear();

        //Journal::instance()->info(QString("Received route info request for #%1").arg(client_data.id));
        send_route_info(client_data);
        break;
    }
    case STYPE_REQUEST_TOPOLOGY_DATA:
    {
        client_data.received_data.data.clear();

        //Journal::instance()->info(QString("Received topology data request for #%1").arg(client_data.id));
        send_topology_data(client_data);
        // Пока не разделяем структуру топологии
        // и информацию о её текущем состоянии,
        // считаем что копия топологии сразу готова обновляться
        clients_for_topology_updates.insert(client_data.socket);
        break;
    }
    case STYPE_REQUEST_TOPOLOGY_MODULES:
    {
        client_data.received_data.data.clear();

        //Journal::instance()->info(QString("Received topology modules request for #%1").arg(client_data.id));
        send_topology_modules(client_data);
        clients_for_topology_modules_updates.insert(client_data.socket);
        break;
    }
/*    case STYPE_REQUEST_TOPOLOGY_UPDATE:
    {
        client_data.received_data.data.clear();

        Journal::instance()->info(QString("Received topology update request for #%1").arg(client_data.id));
        //send_topology_state(client_data);
        clients_for_topology_updates.insert(client_data.socket);
        break;
    }*/
    case STYPE_REQUEST_SIGNALS_DATA:
    {
        client_data.received_data.data.clear();

        //Journal::instance()->info(QString("Received signals data request for #%1").arg(client_data.id));
        send_signals_data(client_data);
        // Пока не разделяем положение сигналов
        // и информацию об их текущем состоянии,
        // считаем что сигналы сразу готовы обновляться
        clients_for_signals_updates.insert(client_data.socket);
        break;
    }
    case STYPE_REQUEST_STATIONS_DATA:
    {
        client_data.received_data.data.clear();

        //Journal::instance()->info(QString("Received stations data request for #%1").arg(client_data.id));
        send_stations_data(client_data);
        break;
    }
/*    case STYPE_REQUEST_SIGNALS_UPDATE:
    {
        client_data.received_data.data.clear();

        Journal::instance()->info(QString("Received signals update request for #%1").arg(client_data.id));
        //send_signals_state(client_data);
        clients_for_signals_updates.insert(client_data.socket);
        break;
    }*/
    case STYPE_REQUEST_VEHICLES_INFO:
    {
        client_data.received_data.data.clear();

        //Journal::instance()->info(QString("Received vehicles info request for #%1").arg(client_data.id));
        send_vehicles_info(client_data);
        break;
    }
    case STYPE_REQUEST_TRAIN_PROFILE_UPDATE:
    {
        QDataStream stream(&client_data.received_data.data, QIODevice::ReadOnly);

        stream >> client_data.profile_update_interval;

        // Дальности профиля назад/вперёд (появились позже интервала)
        if (!stream.atEnd())
        {
            stream >> client_data.profile_backward;
            stream >> client_data.profile_forward;
        }

        // Запрошенный поезд (появился позже дальностей)
        client_data.profile_train_id = -1;
        if (!stream.atEnd())
        {
            stream >> client_data.profile_train_id;
        }

        // Подписываем только при запросе конкретного поезда
        if (client_data.profile_train_id >= 0)
        {
            clients_for_train_profile_updates.insert(client_data.socket);
        }
        else
        {
            clients_for_train_profile_updates.remove(client_data.socket);
        }
        break;
    }
    case STYPE_REQUEST_TRAINS_UPDATE:
    {
        client_data.received_data.data.clear();

        //Journal::instance()->info(QString("Received trains update request for #%1").arg(client_data.id));

        // Добавляем, чтобы потом из модели разослать всем кому нужно
        // при обновлении инфы
        clients_for_trains_updates.insert(client_data.socket);
        send_trains_info(client_data);

        break;
    }
    case STYPE_REQUEST_VEHICLES_POS_UPDATE:
    {
        QDataStream stream(&client_data.received_data.data, QIODevice::ReadOnly);

        stream >> client_data.pos_update_interval;

        /*Journal::instance()->info(QString("Received vehicles pos update request for #%1 with interval %2")
                                      .arg(client_data.id).arg(client_data.pos_update_interval, 5, 'f', 3));*/
        clients_for_vehicles_pos_updates.insert(client_data.socket);
        break;
    }
    case STYPE_REQUEST_VEHICLES_STATE_UPDATE:
    {
        QDataStream stream(&client_data.received_data.data, QIODevice::ReadOnly);

        stream >> client_data.state_update_interval;

        /*Journal::instance()->info(QString("Received vehicles state update request for #%1 with interval %2")
                                      .arg(client_data.id).arg(client_data.state_update_interval, 5, 'f', 3));*/
        clients_for_vehicles_updates.insert(client_data.socket);
        break;
    }
    case STYPE_REQUEST_VEHICLE_CONTROLLED_UPDATE:
    {
        QDataStream stream(&client_data.received_data.data, QIODevice::ReadOnly);

        stream >> client_data.controlled_update_interval;

        /*Journal::instance()->info(QString("Received vehicle controlled update request for #%1 with interval %2")
                                      .arg(client_data.id).arg(client_data.state_update_interval, 5, 'f', 3));*/
        clients_for_vehicle_controlled_updates.insert(client_data.socket);
        break;
    }
    case STYPE_COMMAND_SWITCH_CONTROL:
    {
        Journal::instance()->info(QString("Received change switch state command from #%1")
                                      .arg(client_data.id));
        emit sigSwitchCommand(client_data.received_data.data);
        break;
    }
    case STYPE_COMMAND_SIGNAL_CONTROL:
    {
        /*Journal::instance()->info(QString("Received signal command from #%1")
                                      .arg(client_data.id));*/
        emit sigSignalCommand(client_data.received_data.data);
        break;
    }
    case STYPE_COMMAND_BUILD_ROUTE:
    {
        /*Journal::instance()->info(QString("Received build route command from #%1")
                                      .arg(client_data.id));*/
        emit sigBuildRouteCommand(client_data.received_data.data);
        break;
    }
    case STYPE_COMMAND_TRAIN_ROUTE:
    {
        /*Journal::instance()->info(QString("Received train route command from #%1")
                                      .arg(client_data.id));*/
        emit sigTrainRouteCommand(client_data.received_data.data);
        break;
    }
    case STYPE_COMMAND_SHUNTING_ROUTE:
    {
        /*Journal::instance()->info(QString("Received shunting route command from #%1")
                                      .arg(client_data.id));*/
        emit sigShuntingRouteCommand(client_data.received_data.data);
        break;
    }
    case STYPE_COMMAND_CONTROLLED_CHANGE:
    {
        QDataStream stream(&client_data.received_data.data, QIODevice::ReadOnly);

        uint16_t controlled_vehicle = 0;
        stream >> controlled_vehicle;

        uint16_t current_vehicle = 0;
        stream >> current_vehicle;

        uint16_t cabine_idx = 0;
        stream >> cabine_idx;

        quint8 need_debug_raw = 0;
        stream >> need_debug_raw;

        emit sigControlledChange(controlled_vehicle, current_vehicle, cabine_idx, need_debug_raw != 0, client_data.id);
        break;
    }
    case STYPE_COMMAND_RENAME_TRAIN:
    {
        QDataStream stream(&client_data.received_data.data, QIODevice::ReadOnly);

        int train_idx = -1;
        QString new_name = "";

        stream >> train_idx;

        if (train_idx < 0)
        {
            //Journal::instance()->error("Rename train: Invalide train index");
            break;
        }

        stream >> new_name;

        if (new_name.isEmpty())
        {
            //Journal::instance()->error("Rename train: Empty new train name");
            break;
        }

        emit sigRenameTrain(train_idx, new_name);

        break;
    }
    case STYPE_COMMAND_REVERSE_TRAIN:
    {
        QDataStream stream(&client_data.received_data.data, QIODevice::ReadOnly);

        int train_idx = -1;
        stream >> train_idx;

        if (train_idx < 0)
        {
            //Journal::instance()->error("Reverse train: Invalide train index");
            break;
        }

        emit sigReverseTrain(train_idx);

        break;
    }
    case STYPE_COMMAND_SET_SIMULATION_SPEED:
    {
        simspeed_command_t sc;
        sc.deserialize(client_data.received_data.data);

        emit sigSetSimSpeed(sc.speed_factor);

        break;
    }

    case STYPE_SEND_VEHICLE_CONTROL_COMMAND:
    {
        QDataStream stream(&client_data.received_data.data, QIODevice::ReadOnly);

        int vehicle_idx = 0;
        stream >> vehicle_idx;

        int cab_idx = 0;
        stream >> cab_idx;

        uint16_t id = 0;
        stream >> id;

        float value = 0.0f;
        stream >> value;

        quint32 size;

        stream >> size;

        std::vector<float> params;

        if (size != 0)
        {
            for (quint32 i = 0; i < size; ++i)
            {
                float param;
                stream >> param;
                params.push_back(param);
            }
        }

        std::int8_t prioriry = 0;
        stream >> prioriry;

        emit sigSetVehicleControlCommand(vehicle_idx, cab_idx, id, value, params, prioriry);

        if (is_log_control_commands)
        {
            QString msg = QString("CLIENT CONTROL COMMAND: vehicle %1 | cabine %2 | ID %3 | value %4 | params size: %5 ")
                              .arg(vehicle_idx).arg(cab_idx).arg(id).arg(value, 7, 'f', 2).arg(size);

            for (quint32 i = 0; i < size; ++i)
            {
                msg += QString("| param%1 %2").arg(i).arg(params[i], 7, 'f', 2);
            }

            msg += QString("| priority %1 |").arg(prioriry);

            Journal::instance()->info(msg);
        }

        break;
    }

    case STYPE_GET_VEHICLE_SIGNALS:
    {
        QDataStream stream(&client_data.received_data.data, QIODevice::ReadOnly);

        int vehicle_idx = 0;
        stream >> vehicle_idx;

        qint8 compression_allowed = 1;
        if (!stream.atEnd())
            stream >> compression_allowed;

        QByteArray response_data;
        emit sigRequestVehicleSignals(vehicle_idx, response_data);

        network_data_t net_data;
        net_data.stype = STYPE_VEHICLE_SIGNALS;
        net_data.data = response_data;

        client_data.socket->write(net_data.serialize(compression_allowed == 0));
        client_data.socket->flush();
        break;
    }

    case STYPE_SET_VEHICLE_CONTROL_PRIORITY:
    {
        QDataStream stream(&client_data.received_data.data, QIODevice::ReadOnly);

        int vehicle_idx = 0;
        stream >> vehicle_idx;

        std::int8_t priority = 0;
        stream >> priority;

        emit sigSetVehicleControlPriority(vehicle_idx, priority);
        break;
    }

    case STYPE_EMPTY_DATA:
    default:

        break;
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::send_route_info(client_data_t &client_data)
{
    network_data_t net_data;
    net_data.stype = STYPE_ROUTE_INFO;
    net_data.data = route_info;

    client_data.socket->write(net_data.serialize());
    client_data.socket->flush();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::send_topology_data(client_data_t &client_data)
{
    QByteArray data;
    emit requestTopologyData(data);

    network_data_t net_data;
    net_data.stype = STYPE_TOPOLOGY_DATA;
    net_data.data = data;

    client_data.socket->write(net_data.serialize());
    client_data.socket->flush();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::send_topology_modules(client_data_t &client_data)
{
    QByteArray data;
    emit requestTopologyModules(data);

    network_data_t net_data;
    net_data.stype = STYPE_TOPOLOGY_MODULES;
    net_data.data = data;

    client_data.socket->write(net_data.serialize());
    client_data.socket->flush();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::send_signals_data(client_data_t &client_data)
{
    QByteArray data;
    emit requestSignalsData(data);

    network_data_t net_data;
    net_data.stype = STYPE_SIGNALS_DATA;
    net_data.data = data;

    client_data.socket->write(net_data.serialize());
    client_data.socket->flush();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::send_stations_data(client_data_t &client_data)
{
    network_data_t net_data;
    net_data.stype = STYPE_STATIONS_DATA;
    net_data.data = stations_data;

    client_data.socket->write(net_data.serialize());
    client_data.socket->flush();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::send_vehicles_info(client_data_t &client_data)
{
    network_data_t net_data;
    net_data.stype = STYPE_VEHICLES_INFO;
    net_data.data = vehicles_info;

    client_data.socket->write(net_data.serialize());
    client_data.socket->flush();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::send_trains_info(client_data_t &client_data)
{
    network_data_t net_data;
    net_data.stype = STYPE_TRAINS_UPDATE;
    net_data.data = trains_state;

    client_data.socket->write(net_data.serialize());
    client_data.socket->flush();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::send_data(QTcpSocket *client_socket, network_data_t& net_data)
{
    QPointer<QTcpSocket> safe_socket(client_socket);

    if (safe_socket.isNull())
        return;

    if (!clients_data.contains(client_socket))
        return;

    // Проверяем состояние сокета
    if (!safe_socket->isOpen() || !safe_socket->isValid() ||
        safe_socket->state() != QAbstractSocket::ConnectedState)
    {
        remove_client(client_socket);
        return;
    }

    // Отправляем данные без принудительного flush()
    qint64 bytesWritten = safe_socket->write(net_data.serialize());

    if (bytesWritten == -1)
    {
        Journal::instance()->warning(QString("Failed to write to socket: %1")
                                         .arg(safe_socket->errorString()));
        remove_client(client_socket);
        return;
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::remove_client(QTcpSocket* socket)
{
    if (!socket)
        return;

    // Проверяем, не удалён ли уже сокет
    if (!clients_data.contains(socket))
    {
        // Сокет уже удалён из списка - возможно, повторный вызов
        Journal::instance()->warning("Attempting to remove already removed socket");
        return;
    }

    client_data_t *client_data = &clients_data[socket];
    int client_id = client_data->id;

    // Удаляем из всех контейнеров
    clients_data.remove(socket);
    clients_for_players_info_updates.remove(socket);
    clients_for_topology_updates.remove(socket);
    clients_for_topology_modules_updates.remove(socket);
    clients_for_signals_updates.remove(socket);
    clients_for_vehicles_pos_updates.remove(socket);
    clients_for_vehicles_updates.remove(socket);
    clients_for_vehicle_controlled_updates.remove(socket);
    clients_for_trains_updates.remove(socket);
    clients_for_train_profile_updates.remove(socket);

    Journal::instance()->info(QString("Removed client #%1")
                                  .arg(client_id));

    // Закрываем сокет, если он ещё открыт
    if (socket->isOpen())
        socket->close();

    // Безопасно удаляем сокет
    socket->deleteLater();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::slotNewConnection()
{
    client_data_t client_data;

    client_data.socket = server->nextPendingConnection();

    client_data.id = clients_last_id;

    clients_data.insert(client_data.socket, client_data);

    ++clients_last_id;

    // Отправляем новому клиенту накопленные init-сигналы
    for (const auto& init : pending_input_inits)
    {
        network_data_t nd;
        nd.stype = STYPE_VEHICLE_CONTROL_INPUT_INIT;

        QDataStream s(&nd.data, QIODevice::WriteOnly);
        s << init.vehicle_idx << init.cab_idx << init.signal_id << init.value;

        client_data.socket->write(nd.serialize());
    }
    client_data.socket->flush();

    connect(client_data.socket, &QTcpSocket::disconnected,
            this, &TcpServer::slotClientDisconnected);

    connect(client_data.socket, &QTcpSocket::readyRead,
            this, &TcpServer::slotReceive);

    Journal::instance()->info(QString("Connected #%1 client %2:%3")
                                  .arg(client_data.id)
                                  .arg(client_data.socket->peerAddress().toString())
                                  .arg(client_data.socket->peerPort()));
/*
    topology_data.clear();
    emit setTopologyData(topology_data);

    if (topology_data.size() != 0)
    {
        Journal::instance()->info(QString("Updated topology data size: %1").arg(topology_data.size()));
    }
    else
    {
        Journal::instance()->error("Failed to update topology data");
    }

    signals_data.clear();
    emit setSignalsData(signals_data);

    if (signals_data.size() != 0)
    {
        Journal::instance()->info(QString("Updated signals data size %1").arg(signals_data.size()));
    }
    else
    {
        Journal::instance()->error("Failed to update signals data");
    }*/
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::slotClientDisconnected()
{
    QTcpSocket *socket = dynamic_cast<QTcpSocket *>(sender());

    if (!socket)
    {
        return;
    }

    remove_client(socket);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::slotReceive()
{
    QTcpSocket *socket = dynamic_cast<QTcpSocket *>(sender());

    if (!socket)
    {
        return;
    }

    // Проверяем, существует ли ещё сокет в списке
    if (!clients_data.contains(socket))
        return;

    client_data_t *client_data;

    client_data = &clients_data[socket];

    while (socket->bytesAvailable())
    {
        recvBuff.append(socket->readAll());
    }

    // Если прислали данных не меньше, чем стандартное начало пакета - будем читать
    while (recvBuff.size() >= (sizeof(wait_data_size) + sizeof(StructureType)))
    {
        // Если ждём новый пакет - читаем его ожидаемый размер
        if (is_first_data)
        {
            QDataStream stream(&recvBuff, QIODevice::ReadOnly);

            stream >> wait_data_size;

            is_first_data = false;
        }

        // Если прислали данных не меньше, чем ожидается - забираем их
        if (recvBuff.size() >= wait_data_size)
        {
            // Десериализуем принятые данные в структуру сетевого пакета
            client_data->received_data.deserialize(recvBuff);

            // Обработка принятого сетевого пакета
            process_client_request(*client_data);

            // Оставляем в буфере только непрочитанный хвост
            recvBuff = recvBuff.mid(wait_data_size);

            // Снова ждём новый пакет
            is_first_data = true;
        }
        else
        {
            // Данных пока прислали недостаточно - выходим, ждём следующих
            break;
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::slotSendSwitchState(QByteArray sw_state)
{
    if (clients_for_topology_updates.empty())
    {
        return;
    }

    network_data_t net_data;
    net_data.stype = STYPE_SWITCH_UPDATE;
    net_data.data = sw_state;

    for (auto client_socket : clients_for_topology_updates)
    {
        send_data(client_socket, net_data);
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::slotSendTrajBusyState(QByteArray busy_state)
{
    if (clients_for_topology_updates.empty())
    {
        return;
    }

    network_data_t net_data;
    net_data.stype = STYPE_TRAJ_BUSY_UPDATE;
    net_data.data = busy_state;

    for (auto client_socket : clients_for_topology_updates)
    {
        send_data(client_socket, net_data);
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::slotSendTopologyModuleState(QByteArray module_state)
{
    if (clients_for_topology_modules_updates.empty())
    {
        return;
    }

    network_data_t net_data;
    net_data.stype = STYPE_TOPOLOGY_MODULE_UPDATE;
    net_data.data = module_state;

    for (auto client_socket : clients_for_topology_modules_updates)
    {
        send_data(client_socket, net_data);
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::slotUpdateSignal(QByteArray signal_data)
{
    if (clients_for_signals_updates.empty())
    {
        return;
    }

    network_data_t net_data;
    net_data.stype = STYPE_SIGNAL_UPDATE;
    net_data.data = signal_data;

    for (auto client_socket : clients_for_signals_updates)
    {
        send_data(client_socket, net_data);
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::slotInitClientInputSignal(int vehicle_idx, int cab_idx, int signal_id, float value)
{
    // Сохраняем в кеш для будущих клиентов (замена по составному ключу)
    bool found = false;
    for (auto& init : pending_input_inits)
    {
        if (init.match(vehicle_idx, cab_idx, signal_id))
        {
            init.value = value;
            found = true;
            break;
        }
    }
    if (!found)
        pending_input_inits.push_back({vehicle_idx, cab_idx, signal_id, value});

    if (clients_for_vehicles_updates.empty())
        return;

    network_data_t net_data;
    net_data.stype = STYPE_VEHICLE_CONTROL_INPUT_INIT;

    QDataStream stream(&net_data.data, QIODevice::WriteOnly);
    stream << vehicle_idx;
    stream << cab_idx;
    stream << signal_id;
    stream << value;

    for (auto client_socket : clients_for_vehicles_updates)
        send_data(client_socket, net_data);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::updatePlayers(QByteArray players_data, double t)
{
    if (clients_for_players_info_updates.empty())
    {
        return;
    }

    network_data_t net_data;
    net_data.stype = STYPE_PLAYERS_UPDATE;
    net_data.data = players_data;

    for (auto client_socket : clients_for_players_info_updates)
    {
        double prev_t = clients_data[client_socket].players_update_prev_time;
        if ((t - prev_t) > clients_data[client_socket].players_update_interval)
        {
            clients_data[client_socket].players_update_prev_time = t;
            send_data(client_socket, net_data);
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::updateVehiclesPos(QByteArray vehicles_pos, double t)
{
    if (clients_for_vehicles_pos_updates.empty())
    {
        return;
    }

    network_data_t net_data;
    net_data.stype = STYPE_VEHICLES_POS_UPDATE;
    net_data.data = vehicles_pos;

    for (auto client_socket : clients_for_vehicles_pos_updates)
    {
        double prev_t = clients_data[client_socket].pos_update_prev_time;
        if ((t - prev_t) > clients_data[client_socket].pos_update_interval)
        {
            clients_data[client_socket].pos_update_prev_time = t;
            send_data(client_socket, net_data);
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::updateVehiclesState(QByteArray vehicles_state, double t)
{
    // Сохраняем эти данные для выдачи по запросу
    this->vehicles_state = vehicles_state;

    if (clients_for_vehicles_updates.empty())
    {
        return;
    }

    network_data_t net_data;
    net_data.stype = STYPE_VEHICLES_STATE_UPDATE;
    net_data.data = vehicles_state;

    for (auto client_socket : clients_for_vehicles_updates)
    {
        double prev_t = clients_data[client_socket].state_update_prev_time;
        if ((t - prev_t) > clients_data[client_socket].state_update_interval)
        {
            clients_data[client_socket].state_update_prev_time = t;
            send_data(client_socket, net_data);
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::updateVehicleControlled(QByteArray vehicles_state, int client_id, double t)
{
    if (clients_for_vehicle_controlled_updates.empty())
    {
        return;
    }

    network_data_t net_data;
    net_data.stype = STYPE_VEHICLE_CONTROLLED_UPDATE;
    net_data.data = vehicles_state;

    for (auto client_socket : clients_for_vehicle_controlled_updates)
    {
        if (clients_data[client_socket].id != client_id)
        {
            continue;
        }
        double prev_t = clients_data[client_socket].controlled_update_prev_time;
        if ((t - prev_t) > clients_data[client_socket].controlled_update_interval)
        {
            clients_data[client_socket].controlled_update_prev_time = t;
            send_data(client_socket, net_data);
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::getTrainProfileRequests(QMap<int, train_profile_extents_t> &requests) const
{
    requests.clear();

    for (auto client_socket : clients_for_train_profile_updates)
    {
        auto it = clients_data.find(client_socket);
        if (it == clients_data.end())
            continue;

        const client_data_t &client = it.value();
        if (client.profile_train_id < 0)
            continue;

        train_profile_extents_t &extents = requests[client.profile_train_id];
        if (client.profile_backward > extents.backward)
            extents.backward = client.profile_backward;
        if (client.profile_forward > extents.forward)
            extents.forward = client.profile_forward;
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::updateTrainProfile(int train_id, QByteArray profile_data, double t)
{
    Q_UNUSED(t);

    // Интервальная дельта и пересчёт обеспечиваются на стороне модели
    // (Model::tcpFeedBack), здесь профиль рассылается только клиентам,
    // запросившим этот поезд
    if (clients_for_train_profile_updates.empty())
    {
        return;
    }

    network_data_t net_data;
    net_data.stype = STYPE_TRAIN_PROFILE_UPDATE;
    net_data.data = profile_data;

    for (auto client_socket : clients_for_train_profile_updates)
    {
        auto it = clients_data.find(client_socket);
        if (it == clients_data.end())
            continue;
        if (it.value().profile_train_id != train_id)
            continue;

        send_data(client_socket, net_data);
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void TcpServer::updateTrainsInfo(QByteArray trains_state)
{
    // Сохраняем эти данные для выдачи по запросу
    this->trains_state = trains_state;

    if (clients_for_trains_updates.empty())
    {
        return;
    }

    network_data_t net_data;
    net_data.stype = STYPE_TRAINS_UPDATE;
    net_data.data = trains_state;

    for (auto client_socket : clients_for_trains_updates)
    {
        send_data(client_socket, net_data);
    }
}
