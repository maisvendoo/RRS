#pragma once
#ifndef UPDATE_CONTROL_TO_SERVER_HANDLER_H
#define UPDATE_CONTROL_TO_SERVER_HANDLER_H

#include <vsg/ui/KeyEvent.h>
#include <cstdint>
#include <set>

class TcpClient;

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
class UpdateControlToServerHandler final
{
public:
    explicit UpdateControlToServerHandler(TcpClient *tc);

    void changeCurrentVehicle(int current_idx, int controlled_idx, int cabine_idx);
    void setNeedDebugMsg(bool is_needed);
    void setSpeedFactor(int speed_factor);

private:

    TcpClient *_tcp_client = nullptr;

    std::uint16_t _current_idx = 0;
    std::uint16_t _controlled_idx = 0;
    std::uint16_t _controlled_cabine_idx = 0;
    bool _is_needed_debug_msg = false;
};

#endif // UPDATE_CONTROL_TO_SERVER_HANDLER_H
