#include    <range-handler.h>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
RangeHandler::RangeHandler(QObject *parent) : ControlHandler(parent)
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void RangeHandler::processKeyInput(const std::set<uint16_t> &pressed_keys)
{
    // Сброс, если задана подобная настройка
    if (resetKey != KEY_Undefined)
    {
        if (getKeyState(pressed_keys, resetKey) && isKeyModifier(pressed_keys, resetModkey))
        {
            value = posForReset;
            sendControlSignal();
            return;
        }
    }

    // Позиция по горячим клавишам
    if (!positionModkey.isEmpty() && !posKeys.empty())
    {
        for (int i = 0; i < posKeys.size(); ++i)
        {
            if (getKeyState(pressed_keys, posKeys[i].hotKey) && isKeyModifier(pressed_keys, positionModkey))
            {
                value = posKeys[i].value;
                sendControlSignal();
                break;
            }
        }
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void RangeHandler::processMouseInput(uint32_t button, bool is_pressed)
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool RangeHandler::load_config(CfgReader &cfg, QDomNode secNode)
{
    ControlHandler::load_config(cfg, secNode);

    QString resetKeyName = "";
    cfg.getString(secNode, "ResetKey", resetKeyName);
    resetKey = KeySymbolsRRSMap.value(resetKeyName, KEY_Undefined);

    cfg.getString(secNode, "ResetModkey", resetModkey);

    double reset_pos = 0.0;
    cfg.getDouble(secNode, "PositionForReset", reset_pos);
    posForReset = static_cast<float>(reset_pos);

    // Клавиша и модификатор для увеличения позиции
    QString keyInc;
    cfg.getString(secNode, "KeyNameInc", keyInc);
    keyNameInc = keyInc;
    keyCodeInc = KeySymbolsRRSMap.value(keyInc, KEY_Undefined);
    cfg.getString(secNode, "KeyModIncName", keyModIncName);

    // Клавиша и модификатор для уменьшения позиции
    QString keyDec;
    cfg.getString(secNode, "KeyNameDec", keyDec);
    keyNameDec = keyDec;
    keyCodeDec = KeySymbolsRRSMap.value(keyDec, KEY_Undefined);
    cfg.getString(secNode, "KeyModDecName", keyModDecName);

    cfg.getString(secNode, "IncButtonName", incButtonName);
    cfg.getString(secNode, "DecButtonName", decButtonName);

    cfg.getString(secNode, "IncAction", incAction);
    cfg.getString(secNode, "DecAction", decAction);

    cfg.getString(secNode, "PositionModkey", positionModkey);
    QString tmp = "";
    cfg.getString(secNode, "PositionKeys", tmp);
    QStringList pos_keys = tmp.split(',');

    for (auto &pos_key : pos_keys)
    {
        pos_key.remove(' ');
        pos_key.remove('(');
        pos_key.remove(')');

        auto tokens = pos_key.split(';');

        if (tokens.size() < 2)
        {
            continue;
        }

        position_t pos;
        pos.hotKey = KeySymbolsRRSMap.value(tokens[0], KEY_Undefined);
        bool ok = false;
        pos.value = tokens[1].toFloat(&ok);

        if (!ok)
        {
            continue;
        }

        posKeys.push_back(pos);
    }

    return true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
QString RangeHandler::getUsage() const
{
    QString inc = getButtonTooltip(getButtonCode(incButtonName));
    QString dec = getButtonTooltip(getButtonCode(decButtonName));

    return QString("Позиция: %1 — %3 | %2 — %4")
        .arg(inc)
        .arg(dec)
        .arg(incAction)
        .arg(decAction);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
QString RangeHandler::getHotkeysString() const
{
    if (keyNameInc.isEmpty() && keyNameDec.isEmpty())
    {
        return QString();
    }

    QString hot_keys = "Клавиши: ";

    if (!keyNameInc.isEmpty())
    {
        if (!keyModIncName.isEmpty())
        {
            hot_keys += keyModIncName + "+";
        }
        hot_keys += keyNameInc.mid(4);
    }

    if (!keyNameDec.isEmpty())
    {
        if (!keyNameInc.isEmpty())
        {
            hot_keys += " | ";
        }
        if (!keyModDecName.isEmpty())
        {
            hot_keys += keyModDecName + "+";
        }
        hot_keys += keyNameDec.mid(4);
    }

    return hot_keys;
}
