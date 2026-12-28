#include    <MouseControlHandler.h>

#include    <VehiclesHandler.h>
#include    <Logger.h>

#include    <vsg/utils/LineSegmentIntersector.h>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
MouseControlHandler::MouseControlHandler(vsg::ref_ptr<vsg::Camera> camera,
                                         vsg::ref_ptr<vsg::Keyboard> keyboard,
                                         VehiclesHandler *vehicles_handler)
    : _camera(camera)
    , _keyboard(keyboard)
    , _vehicles_handler(vehicles_handler)
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void MouseControlHandler::apply(vsg::FrameEvent &frameEvent)
{
    (void) frameEvent;

    if (!is_Alt_pressed && getControlTooltip().is_active)
    {
        getControlTooltip().is_active = false;
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void MouseControlHandler::apply(vsg::MoveEvent &moveEvent)
{
    _pointer_x = moveEvent.x;
    _pointer_y = moveEvent.y;
    _pointer_valid = true;

    if (is_Alt_pressed)
    {
        updateTooltip();
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void MouseControlHandler::apply(vsg::ButtonPressEvent &buttonPress)
{
    if (buttonPress.handled)
    {
        return;
    }

    ControlHandler *handler = nullptr;

    // Определяем что мы попали в какой-то орган управления,
    // возвращаем I/O-контроллер его обрабатываниющий и описатель сигнала
    if (pickControl(static_cast<int>(buttonPress.x),
                    static_cast<int>(buttonPress.y),                    
                    handler))
    {
        if (handler == nullptr)
        {
            return;
        }

        // Если сигнал или контроллер невалидны - уходим
        if (handler->id == 0)
        {
            return;
        }

        // Запомнили активный обработчик
        active_handler = handler;
        // Передаем в данные обработчику нажатия кнопки мыши
        handler->processMouseInput(buttonPress.button, true);

        // Помечаем нажатие как обработанное
        buttonPress.handled = false;
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void MouseControlHandler::apply(vsg::ButtonReleaseEvent &buttonRelease)
{
    if (buttonRelease.handled)
    {
        return;
    }

    // Обработка отпускания на обработчике, ранее вызванном нажатием
    if (active_handler != nullptr)
    {
        active_handler->processMouseInput(buttonRelease.button, false);
        buttonRelease.handled = false;
        active_handler = nullptr;
        return;
    }

    ControlHandler *handler = nullptr;

    if (pickControl(static_cast<int>(buttonRelease.x),
                    static_cast<int>(buttonRelease.y),                    
                    handler))
    {
        if (handler == nullptr)
        {
            return;
        }

        // Если сигнал или контроллер невалидны - уходим
        if (handler->id == 0)
        {
            return;
        }

        handler->processMouseInput(buttonRelease.button, false);

        buttonRelease.handled = false;
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void MouseControlHandler::apply(vsg::KeyPressEvent &keyPress)
{
    if (_keyboard)
    {
        keyPress.accept(*_keyboard);
    }

    if (keyPress.keyModified == vsg::KEY_Alt_L || keyPress.keyModified == vsg::KEY_Alt_R)
    {
        is_Alt_pressed = true;
        updateTooltip();
    }

    //LOG_INFO("Alt state: %d", is_Alt_pressed);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void MouseControlHandler::apply(vsg::KeyReleaseEvent &keyRelease)
{
    if (_keyboard)
    {
        keyRelease.accept(*_keyboard);
    }

    if (keyRelease.keyModified == vsg::KEY_Alt_L || keyRelease.keyModified == vsg::KEY_Alt_R)
    {
        is_Alt_pressed = false;
    }

    //LOG_INFO("Alt state: %d", is_Alt_pressed);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void MouseControlHandler::apply(vsg::FocusOutEvent &focusOut)
{
    (void) focusOut;

    is_Alt_pressed = false;
    getControlTooltip().is_active = false;
    active_handler = nullptr;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool MouseControlHandler::pickControl(int x, int y, ControlHandler *&handler)
{
    static const int offsets[5][2] = {
        {0, 0}, {9, 0}, {-9, 0}, {0, -9}, {0, 9}
    };

    vsg::ref_ptr<vsg::LineSegmentIntersector> intersector;

    ControlHandler *best_handler = nullptr;
    float          best_ratio = 2.0f;      // ratio лежит в [0..1]; 2.0 = «ещё не выбран»
    std::string    best_node = "";

    for (auto vehicle : _vehicles_handler->getVehicles())
    {
        for (auto &off : offsets)
        {
            intersector = vsg::LineSegmentIntersector::create(*_camera, x + off[0], y + off[1]);
            vehicle.transform->accept(*intersector);

            for (const auto &hit : intersector->intersections)
            {
                if (hit->ratio >= best_ratio)
                {
                    break;
                }

                for (auto node_it = hit->nodePath.rbegin(); node_it != hit->nodePath.rend(); ++node_it)
                {
                    std::string node_name = "";
                    (*node_it)->getValue("name", node_name);

                    if (node_name.empty())
                    {
                        (*node_it)->getValue("Name", node_name);
                    }

                    if (node_name.empty())
                    {
                        continue;
                    }

                    if (vehicle.io_controller == nullptr)
                    {
                        continue;
                    }

                    ControlHandler *found = nullptr;

                    if (!vehicle.io_controller->findControlHandler(node_name, found))
                    {
                        continue;
                    }

                    if (found == nullptr || found->id == 0)
                    {
                        continue;
                    }

                    LOG_INFO("CAND: node=%s ratio=%f id=%d", node_name.c_str(), hit->ratio, found->id);

                    if (hit->ratio < best_ratio)
                    {
                        best_ratio = hit->ratio;
                        best_handler = found;
                        best_node = node_name;

                        LOG_INFO("PICK: %s ratio=%f", best_node.c_str(), best_ratio);
                    }

                    break;

                }
            }
        }
    }

    if (best_handler == nullptr)
    {
        return false;
    }

    if (_last_hit_object != best_node)
    {
        _last_hit_object = best_node;
        //LOG_INFO("Clicked: %s", best_node.c_str());
    }

    handler = best_handler;

    return true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void MouseControlHandler::updateTooltip()
{
    ControlTooltip &tip = getControlTooltip();

    ControlHandler *handler = nullptr;

    tip.is_active = pickControl(static_cast<int>(_pointer_x), static_cast<int>(_pointer_y), handler);

    if (!tip.is_active)
    {
        return;
    }

    if (handler == nullptr)
    {
        return;
    }

    tip.x = _pointer_x;
    tip.y = _pointer_y;

    tip.title = handler->name;
    tip.description = handler->description;
    tip.usage = handler->getUsage();
    tip.hot_keys = handler->getHotkeysString();
    tip.state = QString("Статус: %1").arg(handler->getState());
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
ControlTooltip &getControlTooltip()
{
    static ControlTooltip tooltip;
    return tooltip;
}
