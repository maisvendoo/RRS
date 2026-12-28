#include    <io-controller.h>
#include    <io-controller-keymap.h>
#include    <CfgReader.h>
#include    <filesystem.h>

#include    <toggle-handler.h>
#include    <button-handler.h>
#include    <switcher-handler.h>
#include    <axis-handler.h>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
IOController::IOController(QObject *parent) : QObject(parent)
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::setPressedKey(uint16_t keyBase)
{
    if (KeySymbolsRRS.count(normalizeKey(keyBase)))
    {
        auto result = _pressed_keys.insert(keyBase);
        if (result.second)
        {
            processKeyBoardInput();
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::resetKeys()
{
    _pressed_keys.clear();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::setReleasedKey(uint16_t keyBase)
{
    _pressed_keys.erase(normalizeKey(keyBase));
    processKeyBoardInput();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::step(float t, float dt)
{
    for (auto &ctrl_handlers : control_handlers)
    {
        for (const auto &[id, name, handler] : ctrl_handlers.getAll())
        {
            handler->step(t, dt);
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::step(float t, float dt, const std::vector<float> *server_signals)
{
    if (server_signals == nullptr)
    {
        return;
    }

    for (auto &ctrl_handlers : control_handlers)
    {
        for (const auto &[id, name, handler] : ctrl_handlers.getAll())
        {
            handler->setFeedbackSignals(server_signals);
            handler->step(t, dt);
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::getHotkeysString(const QString &keyName, ControlHandler *ctrl_handler)
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
uint16_t IOController::normalizeKey(uint16_t keyBase)
{
    if (keyBase >= 'A' && keyBase <= 'Z')
    {
        return static_cast<uint16_t>(keyBase - 'A' + 'a');
    }

    return keyBase;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
ControlHandler *IOController::create_handler(QString type, QDomNode secNode, CfgReader &cfg)
{
    ControlHandler *ctrl_handler = nullptr;

    if (type == "Toggle")
    {
        ctrl_handler = new ToggleHandler();
    }

    if (type == "Button")
    {
        ctrl_handler = new ButtonHandler();
    }

    if (type == "Switcher")
    {
        ctrl_handler = new SwitcherHandler();
    }

    if (type == "Axis")
    {
        ctrl_handler = new AxisHandler();
    }

    if (ctrl_handler != nullptr)
    {
        ctrl_handler->load_config(cfg, secNode);
    }

    return ctrl_handler;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool IOController::load_config(CfgReader &cfg)
{
    cfg.getInt("Common", "CabinesNum", cabs_num);

    for (int i = 0; i < cabs_num + 1; ++i)
    {
        DualKeyHash<uint16_t, QString, ControlHandler *> ctrl_handlers;
        control_handlers.push_back(ctrl_handlers);
    }

    auto secNode = cfg.getFirstSection("Control");

    while (!secNode.isNull())
    {
        QString type = "";
        cfg.getString(secNode, "Type", type);

        double value = 0.0;

        double value1 = 0.0;

        double value2 = 0.0;


        QString object_name_cab1 = "";
        cfg.getString(secNode, "ObjectNameCab1", object_name_cab1);

        QString object_name_cab2 = "";
        cfg.getString(secNode, "ObjectNameCab2", object_name_cab2);

        QString object_name = "";
        cfg.getString(secNode, "ObjectName", object_name);

        QString animation_name_cab1 = "";
        cfg.getString(secNode, "AnimationNameCab1", animation_name_cab1);

        QString animation_name_cab2 = "";
        cfg.getString(secNode, "AnimationNameCab2", animation_name_cab2);

        QString animation_name = "";
        cfg.getString(secNode, "AnimationName", animation_name);

        if (cfg.getDouble(secNode, "value", value))
        {
            auto &ctrl_handlers = *(control_handlers.end() - 1);
            ControlHandler *ctrl_handler = create_handler(type, secNode, cfg);
            ctrl_handler->cabine_idx = control_handlers.size() - 1;

            if (!object_name.isEmpty())
            {
                ctrl_handler->contolledObjectName = object_name;
            }
            else
            {
                ctrl_handler->contolledObjectName = QString("Empty_Mesh_ID%1").arg(ctrl_handler->id);
            }

            if (!animation_name.isEmpty())
            {
                ctrl_handler->animatedObjectName = animation_name;
            }
            else
            {
                ctrl_handler->animatedObjectName = ctrl_handler->contolledObjectName;
            }

            ctrl_handler->value = value;
            ctrl_handler->setAnimationSignalsMap(&animation_signals_map);
            ctrl_handlers.insert(ctrl_handler->id, ctrl_handler->contolledObjectName, ctrl_handler);

            connect(ctrl_handler, &ControlHandler::sigSendControlCommand,
                    this, &IOController::sigSendVehicleControlCommand);
        }

        if (cfg.getDouble(secNode, "value1", value1) && cabs_num > 0)
        {
            ControlHandler *ctrl_handler = create_handler(type, secNode, cfg);
            ctrl_handler->cabine_idx = 0;

            if (!object_name_cab1.isEmpty())
            {
                ctrl_handler->contolledObjectName = object_name_cab1;
            }
            else
            {
                ctrl_handler->contolledObjectName = QString("Cab1_Empty_Mesh_ID%1").arg(ctrl_handler->id);
            }

            if (!animation_name_cab1.isEmpty())
            {
                ctrl_handler->animatedObjectName = animation_name_cab1;
            }
            else
            {
                ctrl_handler->animatedObjectName = ctrl_handler->contolledObjectName;
            }

            ctrl_handler->value = value1;
            ctrl_handler->setAnimationSignalsMap(&animation_signals_map);
            control_handlers[0].insert(ctrl_handler->id, ctrl_handler->contolledObjectName, ctrl_handler);

            connect(ctrl_handler, &ControlHandler::sigSendControlCommand,
                    this, &IOController::sigSendVehicleControlCommand);
        }

        if (cfg.getDouble(secNode, "value2", value2) && cabs_num > 1)
        {
            ControlHandler *ctrl_handler = create_handler(type, secNode, cfg);
            ctrl_handler->cabine_idx = 1;

            if (!object_name_cab2.isEmpty())
            {
                ctrl_handler->contolledObjectName = object_name_cab2;
            }
            else
            {
                ctrl_handler->contolledObjectName = QString("Cab2_Empty_Mesh_ID%1").arg(ctrl_handler->id);
            }

            if (!animation_name_cab2.isEmpty())
            {
                ctrl_handler->animatedObjectName = animation_name_cab2;
            }
            else
            {
                ctrl_handler->animatedObjectName = ctrl_handler->contolledObjectName;
            }

            ctrl_handler->value = value2;
            ctrl_handler->setAnimationSignalsMap(&animation_signals_map);
            control_handlers[1].insert(ctrl_handler->id, ctrl_handler->contolledObjectName, ctrl_handler);

            connect(ctrl_handler, &ControlHandler::sigSendControlCommand,
                    this, &IOController::sigSendVehicleControlCommand);
        }

        secNode = cfg.getNextSection();
    }    

    return true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::create_animations_map(const QStringList &anim_dirs)
{
    FileSystem &fs = FileSystem::getInstance();
    auto data_dir = fs.getDataDir();
    QString anim_path = QString::fromStdString(data_dir) +
                        QDir::separator() + "animations";

    // Просматриваем все каталоги анимаций, заданные в конфиге ПЕ
    for (const auto &anim_dir : anim_dirs)
    {
        QString full_anim_path = anim_path + QDir::separator() + anim_dir;

        QDir dir(full_anim_path);
        QStringList files = dir.entryList(QStringList() << "*.xml",
                                          QDir::Files | QDir::NoDotAndDotDot);

        // Все xml-конкретного каталога
        for (const auto &file_name : files)
        {
            if (file_name.isEmpty())
            {
                continue;
            }

            QFileInfo fileInfo(file_name);

            // Ключ - имя анимации, оно же имя файла, оно же имя узла к которому
            // привязано мышиное управления
            QString animation_name = fileInfo.baseName();

            QDomDocument doc;

            QFile file(full_anim_path + QDir::separator() + file_name);

            if (!file.open(QIODevice::ReadOnly))
            {
                continue;
            }

            doc.setContent(&file);

            file.close();

            // Выдираем из файл SignalID
            auto signalIds = doc.elementsByTagName("SignalID");

            if (signalIds.size() > 0)
            {
                bool ok = false;
                int sid = signalIds.at(0).toElement().text().toInt(&ok);

                if (ok)
                {
                    // Сохраняем пару имя - идентификатор
                    animation_signals_map[animation_name] = static_cast<uint16_t>(sid);
                }
            }
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::initClientInputSignal(int cab_idx, int signal_id, float value)
{
    if (control_handlers.empty())
        return;

    int idx = (cab_idx >= 0 && cab_idx < static_cast<int>(control_handlers.size()) - 1)
                  ? cab_idx
                  : static_cast<int>(control_handlers.size()) - 1;

    for (const auto &[id, name, handler] : control_handlers[idx].getAll())
    {
        if (id == static_cast<uint16_t>(signal_id))
        {
            handler->value = value;
            return;
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::setVehicleIndex(int vehicle_idx)
{
    this->vehicle_idx = vehicle_idx;

    for (int cab_idx = 0; cab_idx < control_handlers.size(); ++cab_idx)
    {
        for (auto &[key1, key2, value] : control_handlers[cab_idx].getAll())
        {
            value->controlled_vehicle_idx = vehicle_idx;
            value->cabine_idx = cab_idx;

            control_handlers[cab_idx].updateByKey1(key1, value);
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool IOController::findControlHandler(const std::string &node_name, ControlHandler *&handler) const
{
    if (node_name.empty())
    {
        return false;
    }

    const QString node = QString::fromStdString(node_name);

    for (size_t i = 0; i < control_handlers.size(); ++i)
    {
        if (control_handlers[i].size() == 0)
        {
            continue;
        }

        for (const auto &[key1, key2, value] : control_handlers[i].getAll())
        {
            if (key2.isEmpty())
            {
                continue;
            }

            // Имена объекта могут быть заданы через запятую (несколько
            // 3D-нод для одного контрола). Разделяем и проверяем каждое.
            const QStringList names = key2.split(',');

            for (const auto &name : names)
            {
                const QString trimmed = name.trimmed();

                if (trimmed.isEmpty())
                {
                    continue;
                }

                if ((node == trimmed) || node.endsWith(trimmed))
                {
                    handler = value;
                    return true;
                }
            }
        }
    }

    return false;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::processKeyboardInput(std::set<uint16_t> &pressed_keys)
{
    (void) pressed_keys;

    /* Место для написания собственного бреда в модулях-наследниках */
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::keyboardInputProcess(std::set<uint16_t> &pressed_keys)
{
    // Нормируем индекс активной кабины к допустимому диапазону.
    // Для вагонов (CabinesNum=0) в control_handlers есть только общая кабина,
    // поэтому выход за границы предотвращается (см. initClientInputSignal).
    int cab_idx = cabine_idx;
    if (control_handlers.empty())
    {
        return;
    }
    if (cab_idx >= static_cast<int>(control_handlers.size()) - 1)
    {
        cab_idx = static_cast<int>(control_handlers.size()) - 1;
    }

    for (const auto &[id, name, handler] : control_handlers[cab_idx].getAll())
    {
        handler->processKeyInput(pressed_keys);
    }

    for (const auto &[id, name, handler] : (*(control_handlers.end()-1)).getAll())
    {
        handler->processKeyInput(pressed_keys);
    }

    processKeyboardInput(pressed_keys);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void IOController::processKeyBoardInput()
{
    std::set<uint16_t> pressed_keys;

    if (!_pressed_keys.empty())
    {
        // Если массив нажатых клавиш содержит только Shift, Ctrl, Alt
        // отправляем пустое управление
        constexpr KeySymbol modifier_keys[] = {KEY_Shift_L,
                                               KEY_Shift_R,
                                               KEY_Control_L,
                                               KEY_Control_R,
                                               KEY_Alt_L,
                                               KEY_Alt_R};
        std::size_t modifiers_size = 0;
        for (std::uint16_t key : modifier_keys)
        {
            if (_pressed_keys.count(key))
            {
                ++modifiers_size;
            }
        }

        if (_pressed_keys.size() == modifiers_size)
        {
            keyboardInputProcess(pressed_keys);
            return;
        }

        for (auto key : _pressed_keys)
        {
            // F-клавиши не отправляем без модификаторов Shift, Ctrl или Alt
            if ((key >= KEY_F1) && (key <= KEY_F12) && (modifiers_size == 0))
            {
                continue;
            }

            pressed_keys.insert(key);
        }
    }

    keyboardInputProcess(pressed_keys);
}
