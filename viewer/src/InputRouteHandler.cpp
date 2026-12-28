#include    <InputRouteHandler.h>

#include    <VehiclesHandler.h>
#include    <Logger.h>

#include    <key-symbols.h>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
InputRouteHandler::InputRouteHandler()
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void InputRouteHandler::apply(vsg::KeyPressEvent &keyPress)
{
    // Отсекаем искуственные повторы зажатия
    // (repeatCount <= 1 - это от человека)
    if (keyPress.repeatCount > 1)
    {
        keyPress.handled = false;
        return;
    }
    if (!m_hasFocus || !m_activeIOController)
    {
        keyPress.handled = false;
        return;
    }

    const uint16_t keyBase = keyPress.keyBase;

    if (!isControlKey(keyBase))
    {
        //keyPress.handled = false;
        return;
    }

    processKeyForController(keyBase, true);
    //keyPress.handled = true;    
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void InputRouteHandler::apply(vsg::KeyReleaseEvent &keyRelease)
{
    // Игноируем отпускания клавиш от автоповтора
    // (актуально на X11, repeatCount <= 1 - человек)
    if (keyRelease.repeatCount > 1)
    {
        keyRelease.handled = false;
        return;
    }

    if (!m_hasFocus || !m_activeIOController)
    {
        keyRelease.handled = false;
        return;
    }

    const uint16_t keyBase = keyRelease.keyBase;

    if (!isControlKey(keyBase))
    {
        //keyRelease.handled = false;
        return;
    }

    processKeyForController(keyBase, false);
    //keyRelease.handled = true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void InputRouteHandler::setKeyboard(vsg::ref_ptr<vsg::Keyboard> keyboard)
{
    m_keyboard = keyboard;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void InputRouteHandler::setActiveController(IOController *io_controller)
{
    if (m_activeIOController == io_controller)
    {
        return;
    }

    if (m_activeIOController)
    {
        // Сбрасываем состояние старого контроллера
    }

    m_activeIOController = io_controller;
    m_pressedKeys.clear();

    if (io_controller)
    {
        LOG_INFO("InputRouteHandler: IOController activated");
    }
    else
    {
        LOG_INFO("InputRouteHandler: IOController deactivated");
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void InputRouteHandler::clearActiveController()
{
    setActiveController(nullptr);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool InputRouteHandler::isControlKey(uint16_t key)
{
    return true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void InputRouteHandler::processKeyForController(uint16_t keyBase, bool pressed)
{
    if (!m_activeIOController)
    {
        return;
    }    

    if (pressed)
    {
        m_activeIOController->setPressedKey(keyBase);
        //LOG_INFO("InputRouteHandler: Control key pressed 0x%04X", keyBase);
    }
    else
    {
        m_activeIOController->setReleasedKey(keyBase);
        //LOG_INFO("InputRouteHandler: Control key released 0x%04X", keyBase);
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void InputRouteHandler::apply(vsg::FocusInEvent &focusIn)
{
    (void) focusIn;

    m_hasFocus = true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void InputRouteHandler::apply(vsg::FocusOutEvent &focusOut)
{
    (void) focusOut;

    m_hasFocus = false;
    resetControllerState();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void InputRouteHandler::resetControllerState()
{
    if (!m_activeIOController)
    {
        return;
    }

    m_activeIOController->resetKeys();
    m_pressedKeys.clear();
}
