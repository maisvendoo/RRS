#ifndef     CONTROL_HANDLER_H
#define     CONTROL_HANDLER_H

#include    <QObject>

#include    <set>

#include    <control-priority.h>
#include    <dual-key-hash.h>
#include    <io-controller-keymap.h>
#include    <io-controller-export.h>

#include    <CfgReader.h>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
enum
{
    CTRL_LEFT_MOUSE_BUTTON = 1,
    CTRL_MIDDLE_MOUSE_BUTTON = 2,
    CTRL_RIGHT_MOUSE_BUTTON = 3,
};

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
class IO_CONTROLLER_EXPORT ControlHandler : public QObject
{
    Q_OBJECT

public:

    /// Приоритет
    ControlPriority client_priority = CTRL_PRIORITY_FULL;
    /// Индекс управляемой ПЕ
    int controlled_vehicle_idx = -1;
    /// Индекс активной кабины управляемой ПЕ
    int cabine_idx = -1;
    /// Идентификатор сигнала управления в массиве сигналов ПЕ
    uint16_t id = 0;
    /// Значение управляющего сигнала
    float value = 0.0f;

    /// Код назначенной клавиши
    uint16_t keyCode = 0;
    /// Строковое имя назначенной клавиши (например "KEY_G")
    QString keyName = "";
    /// Имя модификатора включения
    QString keyModOnName = "";
    /// Имя модификатора выключения
    QString keyModOffName = "";
    /// Имя кликабельного объекта в 3D-модели
    QString contolledObjectName = "";
    /// Имя анимированного объекта в 3D-модели
    QString animatedObjectName = "";
    /// Имя контрола
    QString name = "";
    /// Тип контрола
    QString type = "";
    /// Описание контрола
    QString description = "";
    /// Использование контрола
    QString usage = "";
    /// Описание горячей клавиши
    QString hot_keys = "";

    explicit ControlHandler(QObject *parent = nullptr) : QObject(parent)
    {

    }

    virtual ~ControlHandler() = default;

    void setFeedbackSignals(const std::vector<float> *feedback_signals)
    {
        this->feedback_signals = feedback_signals;
    }

    void setAnimationSignalsMap(const QMap<QString, uint16_t> *animation_signals_map)
    {
        this->animation_signals_map = animation_signals_map;
    }    

    /// Загрузка конфигурации из IOControllerConfig
    virtual bool load_config(CfgReader &cfg, QDomNode secNode);

    /// Обработка клавиатурного ввода
    virtual void processKeyInput(const std::set<uint16_t>& pressed_keys) = 0;

    /// Обработка мышиного ввода
    virtual void processMouseInput(uint32_t button, bool is_pressed) = 0;

    /// Шаг контрола
    virtual void step(float t, float dt) {};

    /// Получить текущее значение сигнала на сервере по имени 3D-объекта
    float getSignalValue() const;

    /// Строка описания использования контрола
    virtual QString getUsage() const
    {
        return QString();
    }

    /// Строка статуса контрола
    virtual QString getState() const
    {
        return QString();
    }

    /// Строка подсказки горячих клавиш (полиморфно: каждый тип контрола
    /// описывает свои клавиши)
    virtual QString getHotkeysString() const
    {
        if (keyName.isEmpty())
        {
            return QString();
        }

        QString hot_keys = "Клавиши: ";

        if (!keyModOnName.isEmpty())
        {
            hot_keys += keyModOnName + "+" + keyName.mid(4);
        }

        if (!keyModOffName.isEmpty() && keyModOnName != keyModOffName)
        {
            hot_keys += " | " + keyModOffName + "+" + keyName.mid(4);
        }

        return hot_keys;
    }

    bool toBool() const
    {
        return static_cast<bool>(value);
    }

    int toInt() const
    {
        return static_cast<int>(value);
    }


    /// Слать значение по его изменению - экономим трафик
    bool setValueIfChanged(float new_value, float epsilon = 1e-6f);

    /// Безусловно слать значение
    void setValue(float new_value)
    {
        value = new_value;
        sendControlSignal();
    }

    // Сброс контрола, что бы это не значило для конкретного типа
    virtual void reset() {}

signals:

    void sigSendControlCommand(const QByteArray &data);

    void sigOnValueChanged(const float &value);

protected:

    /// Вектор дополнительных, зависимых от value параметров, инициализируемых
    /// внутри конкретной реализации контрола (разного рода контакторы на валах и пр.)
    std::vector<float> params;

    const std::vector<float> *feedback_signals = nullptr;

    const QMap<QString, uint16_t> *animation_signals_map = nullptr;

    /// Проверка нажатого модификатора
    bool isKeyModifier(const std::set<uint16_t>& keys, const QString& modName);

    /// Проверка, а нажат ли какой-нибудь модификатор
    bool isAnyModifier(const std::set<uint16_t> &keys) const;

    QByteArray serialize() const
    {
        QByteArray data;
        QDataStream stream(&data, QIODevice::WriteOnly);

        // Серверу передаем только эти значения
        stream << controlled_vehicle_idx;
        stream << cabine_idx;
        stream << id;
        stream << value;

        quint32 size = static_cast<quint32>(params.size());

        stream << size;

        for (auto param : params)
        {
            stream << param;
        }

        stream << client_priority;

        return data;
    }

    void deserialize(QByteArray &data)
    {
        QDataStream stream(&data, QIODevice::ReadOnly);

        stream >> controlled_vehicle_idx;
        stream >> cabine_idx;
        stream >> id;
        stream >> value;

        quint32 size;

        stream >> size;

        if (size != 0 && size <= params.size())
        {
            for (quint32 i = 0; i < size; ++i)
            {
                stream >> params[i];
            }
        }

        stream >> client_priority;
    }

    uint32_t getButtonCode(const QString &buttonName) const
    {
        QString tmp = buttonName;
        tmp.remove(' ');

        if (tmp == "LEFT_BUTTON")
        {
            return CTRL_LEFT_MOUSE_BUTTON;
        }

        if (tmp == "MIDDLE_BUTTON")
        {
            return CTRL_MIDDLE_MOUSE_BUTTON;
        }

        if (tmp == "RIGHT_BUTTON")
        {
            return CTRL_RIGHT_MOUSE_BUTTON;
        }

        return 0;
    }

    QString getButtonTooltip(uint32_t buttonCode) const
    {
        QString tooltip = "";

        switch (buttonCode)
        {
        case CTRL_LEFT_MOUSE_BUTTON: tooltip = "ЛКМ"; break;
        case CTRL_RIGHT_MOUSE_BUTTON: tooltip = "ПКМ"; break;
        case CTRL_MIDDLE_MOUSE_BUTTON: tooltip = "СКМ"; break;
        default:

            tooltip = "Не назначено";
            break;
        }

        return tooltip;
    }

    void sendControlSignal();
};

#endif
