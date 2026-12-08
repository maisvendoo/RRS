#include "UpdateControlToServerHandler.h"
#include "tcp-client.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
UpdateControlToServerHandler::UpdateControlToServerHandler(TcpClient* tc)
    : _tcp_client(tc)
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void UpdateControlToServerHandler::changeCurrentVehicle(int current_idx, int controlled_idx, int cabine_idx)
{
    if ((current_idx < 0) || (controlled_idx < 0))
    {
        return;
    }

    _current_idx = current_idx;
    _controlled_idx = controlled_idx;
    _controlled_cabine_idx = cabine_idx;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void UpdateControlToServerHandler::setNeedDebugMsg(bool is_needed)
{
    _is_needed_debug_msg = is_needed;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void UpdateControlToServerHandler::setSpeedFactor(int speed_factor)
{
    _tcp_client->sendSimSpeedCommand(speed_factor);
}
