# План миграции RRS-NG-Mod → Основное дерево RRS

**Дата:** 31.12.2026  
**Базовая версия:** RRS v1.10.0 (коммит 55ecf7e)  
**Мод:** RRS-NG-Mod 1.10 (на базе a069b485)

---

## Содержание

1. [Общая информация](#1-общая-информация)
2. [Структура миграции по слайсам](#2-структура-миграции-по-слайсам)
3. [Слайс 1: SDK-заголовки и погодная система](#3-слайс-1-sdk-заголовки-и-погодная-система)
4. [Слайс 2: Осадки и снежные эффекты](#4-слайс-2-осадки-и-снежные-эффекты)
5. [Слайс 3: Кабина, дворники, зеркала](#5-слайс-3-кабина-дворники-зеркала)
6. [Слайс 4: Сигналы, дуга пантографа, световые эффекты](#6-слайс-4-сигналы-дуга-пантографа-световые-эффекты)
7. [Слайс 5: Дизельный выхлоп, стрелки, HUD, сезонные эффекты](#7-слайс-5-дизельный-выхлоп-стрелки-hud-сезонные-эффекты)
8. [Слайс 6: Evidence, реконнект, IO-controller](#8-слайс-6-evidence-реконнект-io-controller)
9. [Слайс 7: Сборка (CMake), инфраструктура, тесты](#9-слайс-7-сборка-cmake-инфраструктура-тесты)
10. [Изменения SDK (требуют отдельного разрешения)](#10-изменения-sdk-требуют-отдельного-разрешения)
11. [Карта зависимостей между слайсами](#11-карта-зависимостей-между-слайсами)

---

## 1. Общая информация

### 1.1. Статистика изменений

| Параметр | Значение |
|----------|----------|
| Всего изменённых файлов | 95 |
| Новых файлов | 56 |
| Существующих файлов (модифицировано) | 39 |
| Компонентов, затрагивающих SDK | 6 |

### 1.2. Расположение репозиториев

| Репозиторий | Путь |
|-------------|------|
| Основное дерево RRS | `D:\work\Projects\RRS\RRS` |
| RRS-NG-Mod (источник) | `D:\work\Projects\RRS\RRS-NG-Mod\sources\viewer\source` |
| VulkanSceneGraph | `E:\work\Projects\VSG-master-RRS\VulkanSceneGraph` |
| vsgXchange | `E:\work\Projects\VSG-master-RRS\vsgXchange` |
| vsgImGui | `E:\work\Projects\VSG-master-RRS\vsgImGui` |

### 1.3. Правила миграции

- Каждый слайс сопровождается коммитом и push в удалённый репозиторий
- Комментарии к коммитам — на русском языке
- Комментарии в коде — на русском языке
- Слияние веток запрещено без явного указания
- Изменения SDK (публичных заголовочных файлов, устанавливаемых `make install`) — только с отдельного разрешения

---

## 2. Структура миграции по слайсам

```
Слайс 1 ───────────────────────────────────────────────┐
  SDK: WorldCulling, tcp-client, filesystem (sidecar)   │
  NG: NgWeather, NgWeatherTransition, NgWeatherClient,  │
      NgWind, NgCloudMotion, NgSkyGlow,                 │
      NewSkybox, Sun, MyGui, settings                   │
                                                        │
Слайс 2 ───────────────────────────────────────────────┤
  NG: NgWorldRain, NgGlassRain, NgTerrainSnow,          │
      NgVehicleSnow, NgWheelSnow, NgSnowOcclusion,      │
      NgPuddles, NgRainLights, NgRoofExposure,          │
      NgLeafSources, NgSandDust, NgSandDustModel,       │
      NgTepGlassHeat                                    │
                                                        │
Слайс 3 ───────────────────────────────────────────────┤
  SDK: VehicleExterior, AnimatedDatabasePager           │
  NG: NgCabMotion, NgCabMotionMath, NgCabPoseFilter,    │
      NgCabVisibility, NgCabAtmosphere,                 │
      NgExternalWipers, NgStockWipers, NgGlassProfiles, │
      NgWiperKeyHandler, NgWiperChord,                   │
      NgMirror, NgMirrorMask, NgMirrorProfiles,         │
      NgMemoryPolicy, NgPipelineSafety                  │
                                                        │
Слайс 4 ───────────────────────────────────────────────┤
  SDK: TrafficLight, TrafficLightsHandler               │
  NG: NgSignalBeams, NgSignalLens, NgSignalAtmosphere,  │
      NgSignalScatterPolicy, NgArcRisk, NgPantoArc      │
                                                        │
Слайс 5 ───────────────────────────────────────────────┤
  NG: NgDieselExhaust, NgDieselExhaustModel,            │
      NgTurnoutVisuals, NgSeasons,                      │
      NgHudKeyHandler, NgHudLayout,                     │
      NgSpeedPerspective, NgVehicleInitialBounds,       │
      NgVisualCadence, NgWiperChord                      │
  SDK: MyGui (дополнения), settings (дополнения)        │
                                                        │
Слайс 6 ───────────────────────────────────────────────┤
  SDK: VehiclesHandler, RouteViewer, io-controller,     │
      UpdateViewerHandler                                │
  NG: EvidenceControlIntent, SessionEvidence,           │
      NgDisplayCompatibility, NgWeatherAudio,            │
      NgWeatherAudioMix                                  │
                                                        │
Слайс 7 ───────────────────────────────────────────────┤
  CMake: viewer/CMakeLists.txt, корневой CMakeLists.txt │
  Тесты: ng_arc_model_test, ng_tep70_110_glass_heat_test│
         ng_wire_icing_test, wheel_cloud_test            │
```

---

## 3. Слайс 1: SDK-заголовки и погодная система

### 3.1. Краткое описание

Перенос базовой погодной системы: управление видимостью в зависимости от погоды, пресеты погоды, ветер, облака, свечение неба, sidecar-режим Filesystem, улучшенный TCP-фрейминг.

### 3.2. Изменения SDK (требуют разрешения)

#### 3.2.1. `graphics/include/graphics/WorldCulling.h`

**Тип изменения:** Модификация публичного API  
**Файл:** `D:\work\Projects\RRS\RRS\graphics\include\graphics\WorldCulling.h`

**Что меняется:**
- Сигнатура `add()` расширяется параметрами `radius` и `memoryEligible`
- Добавляется структура `VisibilityStats`
- Добавляются методы `updateWeatherVisibility()` и `visibilityStats()`
- Добавляется внутренняя структура `WeatherTile` и контейнер `weatherTiles`
- Добавляются поля состояния погодного culling'а

**Было:**
```cpp
void add(const vsg::dvec3 point, vsg::ref_ptr<vsg::Node> node);
```

**Стало:**
```cpp
void add(const vsg::dvec3 point, vsg::ref_ptr<vsg::Node> node,
         double radius = -1.0, bool memoryEligible = false);
```

**Добавляемые типы и методы:**
```cpp
struct VisibilityStats {
    double configured = 0.0, limit = 0.0, hardwareLimit = 0.0;
    size_t managedTiles = 0, enabledTiles = 0, hiddenTiles = 0,
           pendingReveals = 0, revealed = 0;
    size_t managedPlacements = 0, preservedPlacements = 0;
};

const VisibilityStats& updateWeatherVisibility(
    vsg::dvec3 eye, double configured,
    bool winter, int preset, double snow, int quality,
    double dt, double memoryLimit = 0.0, double fogStrength = 1.0);

const VisibilityStats& visibilityStats() const noexcept { return weatherStats; }
```

**Добавляемые внутренние поля:**
```cpp
struct WeatherTile {
    vsg::dvec3 center;
    double radius = 0.0;
    vsg::ref_ptr<vsg::CullGroup> group;
    bool memoryEligible = false;
};
std::map<std::tuple<tile_index_t, tile_index_t, bool>, WeatherTile> weatherTiles;
VisibilityStats weatherStats;
vsg::dvec3 lastWeatherEye{};
double lastScannedLimit = 0.0, lastScannedMemory = 0.0,
       currentWeatherLimit = 0.0, weatherScanAge = 1.0;
bool weatherLimited = false;
void restoreWeatherTiles();
```

**Добавляемые `#include`:**
```cpp
#include <vsg/nodes/Switch.h>
#include <vsg/nodes/Group.h>
```

**Обоснование:** Система погодной видимости требует привязки радиуса к каждому узлу сцены для выборочного скрытия/показа статических объектов при изменении погоды. Параметр `memoryEligible` позволяет выгружать из памяти узлы, находящиеся за пределами видимости.

#### 3.2.2. `network/include/tcp-client.h`

**Тип изменения:** Модификация публичного API  
**Файл:** `D:\work\Projects\RRS\RRS\network\include\tcp-client.h`

**Добавляемые публичные методы:**
```cpp
void setCommandsEnabled(bool enabled) noexcept { commands_enabled = enabled; }
void stopReconnect();
```

**Добавляемые приватные поля:**
```cpp
bool commands_enabled = true;
bool reconnect_stopped = false;
void resetReceiveState();
```

**Обоснование:** NG Mod добавляет управление reconnect и блокировку команд при переподключении. Флаг `commands_enabled` предотвращает отправку команд на сервер во время переподключения. Метод `stopReconnect()` позволяет полностью остановить цикл реконнекта.

#### 3.2.3. `network/src/tcp-client.cpp`

**Тип изменения:** Модификация реализации

**Основные изменения:**

1. **Проверка `commands_enabled` во всех send-методах** — каждая команда (sendSwitchCommand, sendSignalCommand, sendBuildRouteCommand, sendTrainRouteCommand, sendShuntingRouteCommand, sendControlledChange, sendNewTrainName, sendReverseTrain, sendSimSpeedCommand, sendSetVehicleControlPriority, slotSendVehicleControlCommand) получает дополнительную проверку `commands_enabled`.

**Было:**
```cpp
void TcpClient::sendSwitchCommand(QByteArray switch_command)
{
    if (!canSend()) return;
    // ...
}
```

**Стало:**
```cpp
void TcpClient::sendSwitchCommand(QByteArray switch_command)
{
    if (!commands_enabled || !canSend()) return;
    // ...
}
```

2. **Метод `connectToServer()`** — добавлен вызов `resetReceiveState()` перед connect:
```cpp
void TcpClient::connectToServer(const tcp_config_t &tcp_config)
{
    resetReceiveState();
    socket->abort();
    socket->connectToHost(QHostAddress(tcp_config.host_addr),
                          tcp_config.port, QIODevice::ReadWrite);
}
```

3. **Метод `slotConnect()`** — добавлен `resetReceiveState()`:
```cpp
void TcpClient::slotConnect()
{
    resetReceiveState();
    connectionTimer->stop();
    connection_attempts = 0;
    emit connected();
}
```

4. **Метод `slotDisconnect()`** — сброс состояния + проверка reconnect_stopped:
```cpp
void TcpClient::slotDisconnect()
{
    resetReceiveState();
    if (reconnect_stopped) return;
    emit sendLogMessage("Disconnected from the server. Try to reconnect...");
    connection_attempts = 0;
    connectionTimer->start();
    emit disconnected();
}
```

5. **Метод `slotOnConnectionTimeout()`** — проверка reconnect_stopped:
```cpp
void TcpClient::slotOnConnectionTimeout()
{
    if (reconnect_stopped) return;
    // ...
}
```

6. **Полная переработка `slotReceive()`** — строгий фрейминг с валидацией:
```cpp
void TcpClient::slotReceive()
{
    constexpr quint32 MaxFrame = 128u * 1024u * 1024u;
    constexpr int MinFrame = 10;
    auto badFrame = [this]() {
        emit sendLogMessage("Invalid network frame. Reconnecting...");
        resetReceiveState();
        socket->abort();
    };
    if (!canSend()) return;
    while (socket->bytesAvailable() && canSend())
    {
        recvBuff.append(socket->read(1024 * 1024));
        while (recvBuff.size() >= 4 && canSend())
        {
            const auto* bytes = reinterpret_cast<const uchar*>(recvBuff.constData());
            const quint32 size = qFromBigEndian<quint32>(bytes);
            if (size < MinFrame || size > MaxFrame) { badFrame(); return; }
            if (recvBuff.size() < size) break;
            const quint8 type = bytes[4], compressed = bytes[5];
            const unsigned header = compressed ? 14u : 10u;
            if (type > STYPE_SET_VEHICLE_CONTROL_PRIORITY || compressed > 1 || size < header)
            { badFrame(); return; }
            const quint32 payloadSize = qFromBigEndian<quint32>(bytes + header - 4);
            const bool nullPayload = payloadSize == 0xffffffffu;
            if ((nullPayload && (compressed || size != header)) ||
                (!nullPayload && payloadSize != size - header) ||
                (compressed && (qFromBigEndian<quint32>(bytes + 6) == 0 ||
                               qFromBigEndian<quint32>(bytes + 6) > MaxFrame)))
            { badFrame(); return; }
            QByteArray frame = recvBuff.left(size);
            recvBuff.remove(0, size);
            network_data_t packet;
            packet.deserialize(frame);
            if (packet.stype != static_cast<StructureType>(type))
            { badFrame(); return; }
            process_received_data(packet);
        }
    }
}
```

7. **Новые методы:**
```cpp
void TcpClient::resetReceiveState()
{
    recvBuff.clear();
    received_data = network_data_t{};
    wait_data_size = 0;
    is_first_data = true;
    in.resetStatus();
}

void TcpClient::stopReconnect()
{
    reconnect_stopped = true;
    commands_enabled = false;
    connectionTimer->stop();
    resetReceiveState();
    socket->abort();
}
```

### 3.3. Изменения без SDK (не затрагивают публичный API)

#### 3.3.1. `filesystem/src/filesystem.cpp` — Sidecar-режим

**Тип изменения:** Модификация конструктора  
**Файл:** `D:\work\Projects\RRS\RRS\filesystem\src\filesystem.cpp`

**Добавляемый блок** (в начало конструктора, после определения `app_dir`):
```cpp
#ifdef _WIN32
    // NG mod Viewer is a sidecar, while stock 1.10 resolves paths by its executable.
    // Only the canonical <game>/rrs-ng-mod/bin layout launched from the same
    // <game>/bin may use the game tree. Stock executable layout is unchanged.
    const QString exeBin = QDir(app_dir).canonicalPath();
    const QDir exeDir(exeBin);
    QDir modDir(exeBin);
    if (exeDir.dirName().compare(QStringLiteral("bin"), Qt::CaseInsensitive) == 0 &&
        modDir.cdUp() && modDir.dirName().compare(QStringLiteral("rrs-ng-mod"), Qt::CaseInsensitive) == 0)
    {
        QDir gameDir(modDir.canonicalPath());
        if (!gameDir.cdUp())
            throw std::runtime_error("NG mod: game root unavailable");
        const QString gameBin = QDir(gameDir.filePath(QStringLiteral("bin"))).canonicalPath();
        if (gameBin.isEmpty() ||
            QDir::current().canonicalPath().compare(gameBin, Qt::CaseInsensitive) != 0 ||
            !QFileInfo(gameDir.filePath(QStringLiteral("bin/simulator.exe"))).isFile() ||
            !QFileInfo(gameDir.filePath(QStringLiteral("cfg/settings.xml"))).isFile() ||
            !QDir(gameDir.filePath(QStringLiteral("routes"))).exists() ||
            !QDir(gameDir.filePath(QStringLiteral("data"))).exists())
            throw std::runtime_error("NG mod: launch from the stock game bin directory");
        app_dir = gameBin;
    }
#endif
```

**Добавляемые `#include`:**
```cpp
#include <QFileInfo>
#include <stdexcept>
```

#### 3.3.2. `viewer/include/settings.h` — Новые поля настроек NG

**Тип изменения:** Модификация структуры `settings_t`

**Добавляемые поля:**
```cpp
bool ng_online_weather = false;       // онлайн-погода
int ng_season = 0;                    // сезон (0=auto, 1=winter, 2=spring, ...)
int ng_weather_preset = -1;           // пресет погоды (-1=off)
int ng_weather_quality = 2;           // качество погоды: 0 low / 1 med / 2 high / 3 ultra
int ng_mirror_quality = 2;            // качество зеркал: 0 off / 1 low / 2 med / 3 max
bool ng_mirror_quality_explicit = false; // явное качество зеркал
bool ng_speed_fov = true;             // FOV от скорости
bool ng_speed_fov_diagnostics = false;  // диагностика FOV
bool ng_atmosphere = false;           // атмосферные эффекты
bool ng_stable_details = false;        // стабильная детализация
int ng_texture_filter = 16;           // анизотропная фильтрация (16x)
int ng_shadow_filter = 1;             // фильтр теней: 0 orig / 1 balanced / 2 soft / 3 very soft
```

#### 3.3.3. `viewer/include/MyGui.h` — Новые поля GUIParams

**Тип изменения:** Модификация структуры `GUIParams`

**Добавляемые поля:**
```cpp
bool ng_fog = false;                  // туман активен
int ngWeatherVolume = 70;             // громкость погоды
bool ngWeatherAudioDucked = false;    // приглушение звука погоды
bool ngGlassWipers = false;           // дворники на стекле активны
bool ngTemWipersAvailable = false;    // доступны дворники TEM
bool ngTemWipersFront = false;        // передние дворники TEM
bool ngTemWipersRear = false;         // задние дворники TEM
bool ngTepHeatAvailable = false;      // доступен обогрев TEP
bool ngTepHeatFront = false;          // передний обогрев TEP
bool ngTepHeatRear = false;           // задний обогрев TEP
bool ngTepHeatPowered = false;        // питание обогрева TEP
bool ngGlassAvailable = false;        // стекло доступно
bool ngGlassWiperAvailable = false;   // дворник на стекле доступен
float ngRoofExposure = 1.0f;          // экспозиция крыши
float ngStaticLimit = 0.0f;           // лимит статики
float ngStaticConfigured = 0.0f;      // настроенный лимит статики
bool ngOnlineWeather = false;         // онлайн-погода
bool ngSyncConfigured = false;        // синхронизация настроена
bool ngSyncConnected = false;         // синхронизация подключена
bool ngSyncDisconnect = false;        // синхронизация отключена
int ng_weather = 0;                   // текущая погода
int ng_season = 0;                    // текущий сезон
int ngEffectiveSeason = 2;            // эффективный сезон
bool ngSeasonTextures = false;        // сезонные текстуры
```

**Добавляемый метод:**
```cpp
void showWeather();  // отображение виджета погоды в GUI
```

#### 3.3.4. `viewer/include/NewSkybox.h` — Расширение класса NewSkybox

**Тип изменения:** Модификация публичного API класса `NewSkybox`

**Изменение конструктора:**
```cpp
// Было:
NewSkybox(const std::string& skybox_config_filepath,
          vsg::ref_ptr<vsg::Options> options = {});

// Стало:
NewSkybox(const std::string& skybox_config_filepath,
          vsg::ref_ptr<vsg::Options> options = {},
          bool atmosphere = false,
          int weatherQuality = 2,
          vsg::ref_ptr<vsg::vec4Value> environment = {});
```

**Новые методы:**
```cpp
void update_clouds();   // движение облаков
void set_environment(int weather, bool haze, float elapsed,
                     float windFactor, float baseAmount, uint32_t seed,
                     float localSkyGlow = 0.f, float cloudLevel = -1.f);
```

**Новые поля:**
```cpp
bool atmosphere = false;
vsg::ref_ptr<vsg::vec4Value> ngEnvironment;
int ngWeather = 0;
float ngCloudLevel = -1.f;
int ngQuality = 2;
bool ngHaze = false;
ngcloud::Motion cloudMotion;
float cloudVx = 0.f, cloudVy = 0.f, skyGlow = 0.f;
```

#### 3.3.5. `viewer/include/Sun.h` — Дополнение класса Sun

**Тип изменения:** Модификация

**Добавляемые поля:**
```cpp
vsg::ref_ptr<vsg::vec4Value> ngCloudDirect;   // прямое освещение облаков
vsg::ref_ptr<vsg::vec4Value> ngCloudAmbient;  // фоновое освещение облаков
```

#### 3.3.6. `viewer/src/NewSkybox.cpp` — Реализация облаков и погоды

**Добавляемые реализации методов:**
```cpp
void NewSkybox::update_clouds()
{
    cloudMotion.step(/*dt*/, cloudVx, cloudVy);
    // применение смещения облаков к трансформации неба
}

void NewSkybox::set_environment(int weather, bool haze, float elapsed,
                                float windFactor, float baseAmount,
                                uint32_t seed, float localSkyGlow,
                                float cloudLevel)
{
    ngWeather = weather;
    ngHaze = haze;
    ngCloudLevel = cloudLevel;
    skyGlow = localSkyGlow;
    // обновление cloudInfo для шейдера
    // применение ветра к cloudMotion
}
```

#### 3.3.7. `viewer/src/Sun.cpp` — Применение NG-освещения

**Добавляемая логика** (в метод обновления солнца):
```cpp
// Применение ngCloudDirect / ngCloudAmbient к соответствующим
// uniforms шейдеров неба и облаков
```

### 3.4. Новые файлы (не SDK)

Все новые файлы создаются в `viewer/include/`:

#### 3.4.1. `NgWeather.h` — Пресеты погоды (namespace `ngweather`)

```cpp
#pragma once
#include <algorithm>
#include <cmath>
#include <string>

namespace ngweather {

struct Preset {
    float rain;      // 0..1 интенсивность дождя
    float thunder;   // 0..1 интенсивность грозы
    bool fast;       // ветрено
    int sky;         // индекс неба 0..4
};

inline Preset preset(int i) {
    switch (i) {
        case 0:  return {0,   0,   false, 0};  // ясно
        case 1:  return {0,   0,   false, 1};  // малооблачно
        case 2:  return {0,   0,   false, 2};  // облачно
        case 3:  return {0,   0,   false, 3};  // пасмурно
        case 4:  return {0.8, 0.6, true,  4};  // гроза
        case 5:  return {0.2, 0,   false, 3};  // слабый дождь
        case 6:  return {0.5, 0,   false, 3};  // умеренный дождь
        case 7:  return {0.8, 0,   false, 4};  // сильный дождь
        case 8:  return {0.4, 0,   false, 3};  // морось
        case 9:  return {1.0, 0,   false, 4};  // ливень
        case 10: return {0.3, 0.3, true,  4};  // шторм 1
        case 11: return {0.6, 0.6, true,  4};  // шторм 2
        case 12: return {1.0, 1.0, true,  4};  // шторм 3
        case 13: return {0.0, 0.0, false, 3};  // плотный туман (локально)
        default: return {0,   0,   false, 0};
    }
}

inline float thunderPeriod(float intensity) {
    return 36.0f - 24.0f * std::clamp(intensity, 0.0f, 1.0f);
}

inline float intensityAt(int presetIndex, float elapsed) {
    // интенсивность дождя с естественными колебаниями
    // на основе сида пресета и времени
}

// GLSL-код для шейдеров дождя (4 уровня качества)
inline std::string shaderHelpers(int quality) { /* ... */ }

} // namespace ngweather
```

#### 3.4.2. `NgWeatherVisibility.h` — Видимость по погоде (namespace `ngvisibility`)

```cpp
#pragma once
// #includes: QFile, QJsonArray/Document/Object, vsg/maths/vec3.h

namespace ngvisibility {

inline bool finite(double v) {
    // битовая проверка на NaN/Inf
}

inline double target(double configured, double fogStrength,
                     double snow, int quality, bool winter) {
    // расчёт целевой дистанции видимости
    // учитывает туман, снегопад, качество, сезон
}

inline double approach(double current, double goal, double dt) {
    // плавное приближение к целевой дистанции
    // скорость изменения: не быстрее 650-700 м/с
    const double rate = std::clamp(700.0 * dt, 10.0, 700.0);
    if (current < goal)
        return std::min(goal, current + rate);
    else
        return std::max(goal, current - rate);
}

inline bool optionalPath(const std::string& path) {
    // фильтр: только статические .gltf без сигналов/анимаций
}

inline double staticRadius(const std::string& gltfPath) {
    // анализ .gltf: вычисление консервативного радиуса
    // (до 240 м) через обход узлов и пропагацию матриц
}

} // namespace ngvisibility
```

#### 3.4.3. `NgWeatherTransition.h` — Плавные переходы погоды

```cpp
#pragma once
#include "NgWeather.h"
#include <algorithm>
#include <cmath>

namespace ngweather {

struct Transition {
    int applied = -1;    // текущий применённый пресет
    int requested = -1;  // запрошенный пресет
    float stable = 0;    // время стабильности
    float rain = 0;      // текущий уровень дождя (плавный)
    float thunder = 0;   // текущий уровень грозы (плавный)
    float wind = 0.4f;   // текущий уровень ветра (плавный)
    float cloud = 0;     // текущая облачность (плавная)
    float fog = 0;       // текущий туман (плавный)

    static float toward(float a, float b, float step) {
        return a < b ? std::min(b, a + step) : std::max(b, a - step);
    }

    static bool windy(int p) {
        return p == 4 || (p >= 10 && p <= 12);
    }

    void update(int request, float desiredRain, float desiredThunder,
                float desiredWind, float dt) {
        // плавное движение всех параметров к целевым значениям
        // коалесценция: не перестраивает сцену каждый кадр
    }
};

} // namespace ngweather
```

#### 3.4.4. `NgWeatherClient.h` — HTTP-клиент погоды

```cpp
#pragma once
#include <QNetworkAccessManager>
// другие Qt includes
#include "Logger.h"

class NgWeatherClient {
public:
    struct State {
        qint64 revision = 0, effective = 0, issued = 0, seed = 0;
        int weather = 0, rain = 0, thunder = 0, wind = 0, season = 0;
        bool haze = false;
    };

    NgWeatherClient(QString gameHost, int gamePort);
    ~NgWeatherClient();

    bool configured() const;
    bool connected() const;
    void disconnect();
    void tick(const std::string& route);
    const State* state() const;
    float elapsed() const;

private:
    QNetworkAccessManager* manager;
    QUrl weatherUrl;
    // etag, body, session, reply, таймеры
    State currentState;
    // методы: integer(), readState(), estimatedServer(),
    //         markFailure(), clearSnapshot(), finished()
};
```

#### 3.4.5. `NgWind.h` — Ветер (namespace `ngwind`)

```cpp
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ngwind {

struct Sample {
    float vx = 0, vy = 0;  // скорость ветра
    float dx = 0, dy = 0;  // смещение (интеграл)
};

inline Sample sample(float elapsed, float windFactor,
                     float baseAmount, uint32_t seed = 0) {
    // генерация ветра с порывами (~27s период),
    // затуханием, изменением направления (<42° за 5 мин)
    // направление хэшируется от seed, фаза — от elapsed
    // dx,dy интегрируются по модулю 60 м (период решётки частиц)
    // возвращает нулевой Sample при factor < 0.001
}
```

#### 3.4.6. `NgCloudMotion.h` — Движение облаков

```cpp
#pragma once
#include <algorithm>
#include <cmath>

namespace ngcloud {

struct Motion {
    double x = 0, y = 0;     // текущее смещение
    double vx = 0, vy = 0;   // скорость
    bool initialized = false;

    void step(double dt, double tx, double ty) {
        // плавное движение с экспоненциальным сглаживанием
        // time constant: 3.5s
        // ограничение скорости ветра: 0.24 м/с
        // координаты x,y смещаются противоположно ветру
    }
};

} // namespace ngcloud
```

#### 3.4.7. `NgSkyGlow.h` — Свечение неба

```cpp
#pragma once
#include <vsg/all.h>
#include "NgRainLights.h"

namespace ngskyglow {

struct Entry {
    vsg::dvec3 world{};
    float strength = 0.f;
    int age = 0;
    float elevated = 0.f;
};

class State {
    std::array<Entry, 128> previous{};
    int previousCount = 0;
    vsg::dmat4 lastView{};
    bool haveView = false;
    float sampleClock = .5f, target = 0.f, value = 0.f;

public:
    // анализ массива точечных/spot-светов от рендерера,
    // поиск стабильных (age>=3) источников на 7-280 м
    // возврат 0..1 — интенсивность свечения неба
    float update(const vsg::vec4Array* data, const vsg::dmat4& view,
                 float dt, double altitude,
                 bool allowElevatedSingle = false);
};

} // namespace ngskyglow
```

### 3.5. Файлы для копирования (слайс 1)

| Файл в моде | Путь назначения | Тип |
|-------------|-----------------|-----|
| `graphics/include/graphics/WorldCulling.h` | `graphics/include/graphics/WorldCulling.h` | SDK (модификация) |
| `graphics/src/WorldCulling.cpp` | `graphics/src/WorldCulling.cpp` | SDK (модификация) |
| `network/include/tcp-client.h` | `network/include/tcp-client.h` | SDK (модификация) |
| `network/src/tcp-client.cpp` | `network/src/tcp-client.cpp` | SDK (модификация) |
| `filesystem/src/filesystem.cpp` | `filesystem/src/filesystem.cpp` | модификация |
| `viewer/include/settings.h` | `viewer/include/settings.h` | модификация |
| `viewer/include/MyGui.h` | `viewer/include/MyGui.h` | модификация |
| `viewer/src/MyGui.cpp` | `viewer/src/MyGui.cpp` | модификация |
| `viewer/include/NewSkybox.h` | `viewer/include/NewSkybox.h` | модификация |
| `viewer/src/NewSkybox.cpp` | `viewer/src/NewSkybox.cpp` | модификация |
| `viewer/include/Sun.h` | `viewer/include/Sun.h` | модификация |
| `viewer/src/Sun.cpp` | `viewer/src/Sun.cpp` | модификация |
| `viewer/include/NgWeather.h` | `viewer/include/NgWeather.h` | новый |
| `viewer/include/NgWeatherVisibility.h` | `viewer/include/NgWeatherVisibility.h` | новый |
| `viewer/include/NgWeatherTransition.h` | `viewer/include/NgWeatherTransition.h` | новый |
| `viewer/include/NgWeatherClient.h` | `viewer/include/NgWeatherClient.h` | новый |
| `viewer/include/NgWind.h` | `viewer/include/NgWind.h` | новый |
| `viewer/include/NgCloudMotion.h` | `viewer/include/NgCloudMotion.h` | новый |
| `viewer/include/NgSkyGlow.h` | `viewer/include/NgSkyGlow.h` | новый |

---

## 4. Слайс 2: Осадки и снежные эффекты

### 4.1. Краткое описание

Перенос систем: мировой дождь/снег на стёклах, снег на террейне и транспорте, снежная пыль из-под колёс, лужи, песок/пыль, листва, обогрев стёкол ТЭП70.

### 4.2. Изменения SDK

Нет. Все файлы — новые, не затрагивают существующий публичный API.

### 4.3. Новые файлы

#### 4.3.1. `NgWorldRain.h` — Мировой дождь

```cpp
#pragma once
#include <vsg/all.h>
#include "NgRainLights.h"
#include "NgWind.h"

namespace ngworldrain {

// Рендеринг глобальных осадков (дождь/снег) с использованием частиц
// на базе VulkanSceneGraph. Использует ветер для направления частиц.
// Поддерживает уровни качества от low до ultra.

class Effect {
    // vsg::Node с геометрией дождя/снега
    // управление плотностью, скоростью, направлением
    // LOD по расстоянию от камеры
};

} // namespace ngworldrain
```

#### 4.3.2. `NgGlassRain.h` — Дождь/снег/лёд на стекле

```cpp
#pragma once
#include <vsg/all.h>
#include <vsg/utils/PropagateDynamicObjects.h>
#include "NgRainLights.h"
#include "NgGlassProfiles.h"
#include "NgStockWipers.h"
#include "NgExternalWipers.h"
#include "NgTepGlassHeat.h"

namespace ngglass {

constexpr const char* objectKey = "RRSNG.glass.rain.v1";

// Нормализация пути к файлу стекла
inline std::string normalizedGlassPath(std::string path) { /* ... */ }

// Проверка: родное стекло ТЭП70
inline bool nativeTep70Glass(const std::string& p) { /* ... */ }

// Проверка: поддержка данного стекла
inline bool supported(const std::string& path) { /* ... */ }

// Поиск индекса дворника по имени узла (Cab1_Dwornik_L/R, Cab2_*)
inline int bladeIndex(const vsg::Object& object) { /* ... */ }

// Поиск узлов дворников в сцене
struct FindBlades : vsg::Inherit<vsg::Visitor, FindBlades> {
    std::array<vsg::ref_ptr<vsg::MatrixTransform>, 4> blades{};
    // обход сцены, поиск MatrixTransform с именами дворников
};

// GPU-рендеринг: классы Pane, Drop, SnowPatch, PipelineCache
// Отрисовка капель, снежинок, льда на текстуре стекла
// Интеграция с дворниками (стирание области контакта)

} // namespace ngglass
```

#### 4.3.3. `NgTerrainSnow.h` — Снег на террейне

```cpp
namespace ngterrain {
// Управление снежным покровом на ландшафте
// Замена/смешивание текстур террейна в зимний период
// Плавный переход при смене сезона
}
```

#### 4.3.4. `NgVehicleSnow.h` — Снег на транспортных средствах

```cpp
namespace ngvehiclesnow {
// Накопление снега на крышах и горизонтальных поверхностях вагонов
// Зависит от погоды, скорости, времени
}
```

#### 4.3.5. `NgWheelSnow.h` — Снежная пыль из-под колёс

```cpp
#pragma once
#include <vsg/all.h>
#include "NgCabMotion.h"  // для ConsistMass

namespace ngwheelsnow {

struct Axles {
    vsg::dvec3 leftFront, rightFront, leftRear, rightRear;
    // позиции колёсных пар для генерации частиц
};

class AxleFinder {
    // поиск колёсных пар в модели транспортного средства
    // чтение конфигурации осей из .xml
};

// powderAmount, rate — расчёт количества снежной пыли
// в зависимости от скорости, ветра, длины состава

} // namespace ngwheelsnow
```

#### 4.3.6. `NgSnowOcclusion.h` — Карта высот снега

```cpp
namespace ngsnow {
// Карта высот снежного покрова для оклюжн-эффектов
// Используется для правильного отображения снега на рельефе
}
```

#### 4.3.7. `NgPuddles.h` — Лужи

```cpp
namespace ngpuddle {
// Рендеринг луж на маршруте (отражения, рябь)
// Зависит от погоды (дождь) и температуры
// 3 уровня качества (band)
}
```

#### 4.3.8. `NgRainLights.h` — Источники света для дождя

```cpp
namespace ngrainlight {
// Анализ источников света сцены для подсветки дождя/снега
// Формирование массива позиций/цветов для шейдера частиц
}
```

#### 4.3.9. `NgRoofExposure.h` — Экспозиция крыши

```cpp
namespace ngroof {

class Index {
    // определение степени открытости крыши кабины
    // влияет на накопление снега/льда
};

} // namespace ngroof
```

#### 4.3.10. `NgLeafSources.h` — Источники листвы

```cpp
namespace ngleaf {
// Источники листвы для сезонных эффектов
// Привязка деревьев к координатам маршрута
// Сброс листьев осенью, появление весной
}
```

#### 4.3.11. `NgSandDust.h` и `NgSandDustModel.h` — Песок/пыль

```cpp
namespace ngsand {
// GPU-рендеринг песка/пыли
// NgSandDust — визуализация
// NgSandDustModel — профили: sample/state/response
// Зависит от ветра, типа грунта, скорости
}
```

#### 4.3.12. `NgTepGlassHeat.h` — Обогрев стёкол ТЭП70

```cpp
namespace nstep {
// namespace для обогрева стёкол тепловозов ТЭП70
// Проверка: активен ли калорифер, работает ли дизель
// Таяние снега/льда на стекле при включённом обогреве
}
```

### 4.4. Файлы для копирования (слайс 2)

Все файлы — новые, копируются в `viewer/include/`:

| Файл в моде | Путь назначения |
|-------------|-----------------|
| `viewer/include/NgWorldRain.h` | `viewer/include/NgWorldRain.h` |
| `viewer/include/NgGlassRain.h` | `viewer/include/NgGlassRain.h` |
| `viewer/include/NgTerrainSnow.h` | `viewer/include/NgTerrainSnow.h` |
| `viewer/include/NgVehicleSnow.h` | `viewer/include/NgVehicleSnow.h` |
| `viewer/include/NgWheelSnow.h` | `viewer/include/NgWheelSnow.h` |
| `viewer/include/NgSnowOcclusion.h` | `viewer/include/NgSnowOcclusion.h` |
| `viewer/include/NgPuddles.h` | `viewer/include/NgPuddles.h` |
| `viewer/include/NgRainLights.h` | `viewer/include/NgRainLights.h` |
| `viewer/include/NgRoofExposure.h` | `viewer/include/NgRoofExposure.h` |
| `viewer/include/NgLeafSources.h` | `viewer/include/NgLeafSources.h` |
| `viewer/include/NgSandDust.h` | `viewer/include/NgSandDust.h` |
| `viewer/include/NgSandDustModel.h` | `viewer/include/NgSandDustModel.h` |
| `viewer/include/NgTepGlassHeat.h` | `viewer/include/NgTepGlassHeat.h` |

---

## 5. Слайс 3: Кабина, дворники, зеркала

### 5.1. Краткое описание

Физика кабины (раскачивание), дворники (внешние и штатные), зеркала заднего вида, управление памятью GPU, culling кабины.

### 5.2. Изменения SDK (требуют разрешения)

#### 5.2.1. `viewer/include/VehicleExterior.h`

**Тип изменения:** Модификация публичного API

**Изменение сигнатуры `step()`:**
```cpp
// Было:
void step(float t, float dt);
void step(float t, float dt, std::vector<float>* server_signals);

// Стало:
void step(float t, float dt, std::vector<float>* server_signals,
          bool localDetail);
```

**Новые публичные поля:**
```cpp
std::vector<std::size_t> ngPrioritySoundSignals;
std::vector<ngweather::OneShotSignal> ngPriorityOneShots;
bool ngPriorityEpkMapped = false;
bool ngWeakCabCulling = false;
vsg::ref_ptr<vsg::Switch> ngSeparateCabGate;
```

**Новые публичные методы:**
```cpp
bool updateWeakCabVisibility(const vsg::dvec3& eye, bool forceVisible);
std::size_t applyWeakInitialBounds(double vehicleLength);
```

**Новые приватные методы:**
```cpp
void attachVehicleModel(vsg::ref_ptr<vsg::Node> model,
                        const std::string& path,
                        bool eligibleInterior);
```

**Новое публичное поле:**
```cpp
ngvisual::Cadence ngAnimationCadence;
```

**Новый `#include`:**
```cpp
#include "NgWeatherAudioMix.h"
#include "NgVisualCadence.h"
```

**Обоснование:** NG Mod требует передачи флага `localDetail` для выбора между детальным (NG) и базовым рендерингом. Слабое culling кабины (`ngWeakCabCulling`) позволяет показывать кабину даже при нахождении камеры снаружи (для зеркал). Массив `ngPrioritySoundSignals` и `ngPriorityOneShots` — для приоритетных звуковых сигналов.

#### 5.2.2. `viewer/include/AnimatedDatabasePager.h`

**Тип изменения:** Модификация публичного API

**Новые методы:**
```cpp
void updateSceneGraph(vsg::ref_ptr<vsg::FrameStamp> frameStamp,
                      vsg::CompileResult& cr) override;
void configureMemoryPolicy(const ngmemory::Policy& policy,
                           vsg::Device* device,
                           double configuredDistance);
double sceneryBudget() const noexcept { return _sceneryBudget.load(/*...*/); }
void noteCamera(const vsg::dvec3& eye);
```

**Новые внутренние компоненты:**
```cpp
// Pipeline cache для стеклянных шейдеров
std::shared_ptr<ngglass::PipelineCache> _glassPipelineCache;

// Управление памятью
ngmemory::CacheBudget _cacheBudget;
double _configuredScenery = 0.;
std::atomic<double> _sceneryBudget{0.};
ngmemory::Policy _memoryPolicy{};
ngmemory::PressureController _memoryPressure;

// Ограничение компиляции шейдеров
std::atomic_uint _compileQueueLimit{24};
std::atomic_uint _queuedCompiles{0};

// Счётчики ошибок
std::atomic_uint64_t _failedReads{0}, _failedCompiles{0};
std::atomic_uint64_t _expiredReads{0}, _throttledReads{0};
```

**Новые приватные методы:**
```cpp
void discardFailed(vsg::ref_ptr<vsg::PagedLOD> plod, bool compileFailed);
void trackAnimationResident(vsg::ref_ptr<AnimatedPagedLOD> plod);
void releaseEvictedAnimations();
void retainPipelines(vsg::Node& node);
```

**Обоснование:** NG Mod требует управления памятью GPU для предотвращения вылетов при нехватке видеопамяти. Метод `updateSceneGraph()` переопределяет родительский для встраивания NG-логики. Кэш пайплайнов стекла необходим для шейдеров дождя на стекле.

#### 5.2.3. `viewer/src/VehicleExterior.cpp` — Детали реализации

**Изменение `step()`:**
```cpp
// Было:
void VehicleExterior::step(float t, float dt,
                           std::vector<float>* server_signals)
{
    // базовая логика
}

// Стало:
void VehicleExterior::step(float t, float dt,
                           std::vector<float>* server_signals,
                           bool localDetail)
{
    // базовая логика + если localDetail:
    //   - обновление ngAnimationCadence
    //   - обновление слабого culling кабины
    //   - проверка приоритетных звуков
}
```

**Реализация `attachVehicleModel()`:**
```cpp
void VehicleExterior::attachVehicleModel(
    vsg::ref_ptr<vsg::Node> model,
    const std::string& path,
    bool eligibleInterior)
{
    // анализирует модель на предмет:
    //   - узлов дворников (bladeIndex)
    //   - отдельных интерьеров кабин для culling
    //   - привязка к ngSeparateCabGate
}
```

**Реализация `updateWeakCabVisibility()`:**
```cpp
bool VehicleExterior::updateWeakCabVisibility(
    const vsg::dvec3& eye, bool forceVisible)
{
    // при ngWeakCabCulling=true:
    //   кабина остаётся видимой даже снаружи
    //   (для рендеринга зеркал)
}
```

#### 5.2.4. `viewer/src/AnimatedDatabasePager.cpp` — Детали реализации

```cpp
void AnimatedDatabasePager::updateSceneGraph(
    vsg::ref_ptr<vsg::FrameStamp> frameStamp,
    vsg::CompileResult& cr)
{
    // вызов родительского updateSceneGraph
    // затем:
    //   - освобождение вытесненных анимаций
    //   - проверка budget
    //   - управление памятью через _memoryPressure
    //   - логгирование производительности
}

void AnimatedDatabasePager::configureMemoryPolicy(
    const ngmemory::Policy& policy,
    vsg::Device* device,
    double configuredDistance)
{
    // применение политики управления памятью
    // настройка budget в зависимости от configuredDistance
}
```

### 5.3. Изменения без SDK

Нет.

### 5.4. Новые файлы

#### 5.4.1. `NgCabMotion.h` — Раскачивание кабины

```cpp
#pragma once
#include "NgCabMotionMath.h"
#include "NgCabPoseFilter.h"
#include "VehiclesHandler.h"
#include "filesystem.h"

namespace ngcab {

// SwitchIndex — поиск стрелочных переводов в топологии маршрута
// для расчёта ударов при прохождении стрелок
class SwitchIndex {
    // загрузка topology.xml, поиск точек стрелок
    // grid-индексация для быстрого поиска (ячейки 32 м)
    unsigned crossings(vsg::dvec3 a, vsg::dvec3 b) const;
};

// ConsistMass — расчёт массы состава для физики кабины
class ConsistMass {
    // загрузка конфигураций вагонов из cfg/vehicles/
    // расчёт полной массы состава
    double totalMass() const;
};

// Effect — главный класс, связывающий всё вместе
class Effect {
    SwitchIndex switches;
    ConsistMass masses;
    Dynamics dynamics;
    PoseFilter poseFilter;
    unsigned lastHits = 0;
    double speed = 0;

    void reset();
    bool ready() const;
    double totalMass() const;
    size_t switchCount() const;
    PoseFilter& ridePose();
};

} // namespace ngcab
```

#### 5.4.2. `NgCabMotionMath.h` — Профили подвески

```cpp
namespace ngcab {

// Профили подвески для моделей:
// VL60, CHS2T, EP1M, TEP70, TEM15, RA3

struct Spring {
    double stiffness;
    double damping;
};

struct Dynamics {
    Spring primary;    // первичная подвеска
    Spring secondary;  // вторичная подвеска
    void reset();
};

} // namespace ngcab
```

#### 5.4.3. `NgCabPoseFilter.h` — Фильтр положения кабины

```cpp
namespace ngcab {

class PoseFilter {
    // сглаживание yaw/pitch/roll
    // фильтрация низких частот для устранения дрожания
    void reset();
};

} // namespace ngcab
```

#### 5.4.4. `NgCabVisibility.h` — Culling кабины

```cpp
namespace ngcab {

// Определение: имеет ли модель отдельный файл интерьера
inline bool knownSeparateInterior(const std::string& path);

// Проверка видимости кабины с текущей позиции камеры
inline bool visible(const vsg::dvec3& eye, const vsg::dvec3& cabPos);

} // namespace ngcab
```

#### 5.4.5. `NgCabAtmosphere.h` — Атмосфера кабины

```cpp
namespace ngcabatm {

// Патч шейдеров кабины для восстановления отражённого освещения
// под NG-эффектами (туман, дымка)
void patch(vsg::ref_ptr<vsg::Node> cabNode);

} // namespace ngcabatm
```

#### 5.4.6. `NgExternalWipers.h` — Внешние дворники

```cpp
namespace ngextwipers {

// Измеренная геометрия дворников для CHS2T, TEP70, EP1M
// Расчёт углов поворота, зоны очистки

struct Profile {
    std::string model;
    double pivotX, pivotY;     // ось вращения
    double bladeLength;        // длина щётки
    double angleMin, angleMax; // углы поворота
};

} // namespace ngextwipers
```

#### 5.4.7. `NgStockWipers.h` — Штатные дворники

```cpp
namespace ngstockwipers {

// Калибровки штатных дворников для разных моделей
// Интеграция с IOController (клавиши дворников)

} // namespace ngstockwipers
```

#### 5.4.8. `NgGlassProfiles.h` — Профили стёкол

```cpp
namespace ngglass {

// namespace из NgGlassRain.h
// Измеренные профили стёкол кабин для моделей:
// CHS2T, TEP70 (0545, 0212, 0555), EP1M, TEM15, RA3

} // namespace ngglass
```

#### 5.4.9. `NgWiperKeyHandler.h` — Обработчик клавиш дворников

```cpp
// Обработка клавиш управления дворниками
// Включение/выключение, прерывистый режим, скорость
```

#### 5.4.10. `NgWiperChord.h` — Хорда дворников

```cpp
namespace ngwiper {
// namespace для хорды (дуги) движения дворника
}
```

#### 5.4.11. `NgMirror.h` — Рендеринг зеркал заднего вида

```cpp
#pragma once
#include <vsg/all.h>
#include "VehicleExterior.h"
#include "NgMirrorProfiles.h"
#include "NgMirrorMask.h"
#include "NgPipelineSafety.h"

namespace ngmirror {

struct Quality {
    uint32_t width, height;
    double farDistance, seconds;
    int count;
};

inline Quality quality(int q) {
    switch (q) {
        case 1: return {128, 192, 90,  .125, 2};
        case 2: return {256, 384, 180, .067, 2};
        case 3: return {384, 576, 350, .04,  2};
        default: return {0, 0, 0, 0, 0};
    }
}

// PlaneCamera — расчёт матрицы проекции для плоского зеркала
struct PlaneCamera {
    vsg::dvec3 eye{}, center{}, right{}, up{}, normal{};
    vsg::dmat4 proj{};
    // ...
};

class Effect {
    // два слота зеркал (левое/правое)
    std::array<Slot, 2> mirrorSlots{};
    // рендеринг сцены через reflection view
    // применение маски (NgMirrorMask)
};

} // namespace ngmirror
```

#### 5.4.12. `NgMirrorMask.h` — Маска зеркал

```cpp
namespace ngmirror {
// Маска для ограничения области рендеринга зеркал
// Оптимизация: рендеринг только relevant-части сцены
}
```

#### 5.4.13. `NgMirrorProfiles.h` — Профили зеркал

```cpp
namespace ngmirror {
// Профили зеркал для CHS2T, TEP70, EP1M
// Позиции, ориентация, размеры зеркал
}
```

#### 5.4.14. `NgMemoryPolicy.h` — Политика управления памятью

```cpp
namespace ngmemory {

struct Policy {
    double totalMemoryMB = 0;       // доступная память GPU
    double targetUsage = 0.85;      // целевая загрузка (85%)
    double minSceneryMB = 200;      // минимум для сцены
    // ...
};

struct CacheBudget {
    double current = 0;
    double target = 0;
    // ...
};

class PressureController {
    // мониторинг давления на память GPU
    // автоматическое снижение детализации при нехватке
};

} // namespace ngmemory
```

#### 5.4.15. `NgPipelineSafety.h` — Безопасность пайплайнов

```cpp
namespace ngpipeline {
// Утилиты для безопасного создания и кэширования
// графических пайплайнов (Vulkan pipelines)
}
```

### 5.5. Файлы для копирования (слайс 3)

| Файл в моде | Путь назначения | Тип |
|-------------|-----------------|-----|
| `viewer/include/VehicleExterior.h` | `viewer/include/VehicleExterior.h` | SDK (модификация) |
| `viewer/src/VehicleExterior.cpp` | `viewer/src/VehicleExterior.cpp` | SDK (модификация) |
| `viewer/include/AnimatedDatabasePager.h` | `viewer/include/AnimatedDatabasePager.h` | SDK (модификация) |
| `viewer/src/AnimatedDatabasePager.cpp` | `viewer/src/AnimatedDatabasePager.cpp` | SDK (модификация) |
| `viewer/include/NgCabMotion.h` | `viewer/include/NgCabMotion.h` | новый |
| `viewer/include/NgCabMotionMath.h` | `viewer/include/NgCabMotionMath.h` | новый |
| `viewer/include/NgCabPoseFilter.h` | `viewer/include/NgCabPoseFilter.h` | новый |
| `viewer/include/NgCabVisibility.h` | `viewer/include/NgCabVisibility.h` | новый |
| `viewer/include/NgCabAtmosphere.h` | `viewer/include/NgCabAtmosphere.h` | новый |
| `viewer/include/NgExternalWipers.h` | `viewer/include/NgExternalWipers.h` | новый |
| `viewer/include/NgStockWipers.h` | `viewer/include/NgStockWipers.h` | новый |
| `viewer/include/NgGlassProfiles.h` | `viewer/include/NgGlassProfiles.h` | новый |
| `viewer/include/NgWiperKeyHandler.h` | `viewer/include/NgWiperKeyHandler.h` | новый |
| `viewer/include/NgWiperChord.h` | `viewer/include/NgWiperChord.h` | новый |
| `viewer/include/NgMirror.h` | `viewer/include/NgMirror.h` | новый |
| `viewer/include/NgMirrorMask.h` | `viewer/include/NgMirrorMask.h` | новый |
| `viewer/include/NgMirrorProfiles.h` | `viewer/include/NgMirrorProfiles.h` | новый |
| `viewer/include/NgMemoryPolicy.h` | `viewer/include/NgMemoryPolicy.h` | новый |
| `viewer/include/NgPipelineSafety.h` | `viewer/include/NgPipelineSafety.h` | новый |

---

## 6. Слайс 4: Сигналы, дуга пантографа, световые эффекты

### 6.1. Краткое описание

Лучи сигналов (светофоров), линзы, атмосферные эффекты на сигналах, рассеяние света, визуализация дуги пантографа, модель риска дуги.

### 6.2. Изменения SDK (требуют разрешения)

#### 6.2.1. `viewer/include/TrafficLight.h`

**Тип изменения:** Модификация публичного API

**Добавляемые методы:**
```cpp
vsg::ref_ptr<vsg::Node> beamLenses() const { return beam_lenses; }
bool beamGeometryReady() const;
```

**Добавляемые поля:**
```cpp
vsg::ref_ptr<vsg::Node> beam_lenses;  // геометрия линз для лучей
```

#### 6.2.2. `viewer/include/TrafficLightsHandler.h`

**Тип изменения:** Модификация публичного API

**Добавляемые методы:**
```cpp
void refreshSnapshot();
vsg::ref_ptr<vsg::Node> visibleBeams() const { return beam_grid; }
```

**Добавляемые поля:**
```cpp
vsg::ref_ptr<vsg::Group> beam_grid;  // группа видимых лучей сигналов
```

**Обоснование:** NG Mod добавляет рендеринг лучей сигналов (световых конусов) для улучшения видимости сигналов в условиях тумана/ночи. Методы `beamLenses()`, `visibleBeams()` и `refreshSnapshot()` необходимы для интеграции с NG-системой сигналов.

#### 6.2.3. `viewer/src/TrafficLight.cpp` — Реализация

```cpp
// В методе загрузки сигнала:
//   - создание кэша beamCache
//   - вызов ngsignal::profile() для определения профиля луча
//   - создание geometry для beam_lenses

// В методе обновления:
//   - применение atmosphereOptions() для цвета/яркости луча
```

#### 6.2.4. `viewer/src/TrafficLightsHandler.cpp` — Реализация

```cpp
// refreshSnapshot():
//   - обновление списка видимых сигналов
//   - создание/обновление beam_grid

// visibleBeams():
//   - возврат группы узлов видимых лучей
```

### 6.3. Новые файлы

#### 6.3.1. `NgSignalBeams.h` — Лучи сигналов

```cpp
namespace ngsignal {

// Beams — управление лучами сигналов
// Создание геометрии конусов/цилиндров света
// Цвет, интенсивность, дальность в зависимости от погоды

struct Beams {
    // создание луча для сигнала
    static vsg::ref_ptr<vsg::Node> create(
        const vsg::dvec3& position,
        const vsg::dvec3& direction,
        const vsg::vec4& color,
        float intensity,
        float range);
};

} // namespace ngsignal
```

#### 6.3.2. `NgSignalLens.h` — Линзы сигналов

```cpp
namespace ngsignal {

struct Lens {
    // профиль линзы сигнала (цвет, тип, угол рассеяния)
    vsg::vec4 color;
    float spreadAngle;
    // ...
};

// profile() — определение профиля линзы по типу сигнала
Lens profile(const std::string& signalType);

} // namespace ngsignal
```

#### 6.3.3. `NgSignalAtmosphere.h` — Атмосферные эффекты

```cpp
namespace ngsignal {

// Применение атмосферных эффектов к сигналам
// Управление видимостью сигналов в тумане/дожде/снегу

void atmosphereOptions(vsg::ref_ptr<vsg::Node> signal,
                       float fogDensity,
                       float rainIntensity);

} // namespace ngsignal
```

#### 6.3.4. `NgSignalScatterPolicy.h` — Рассеяние света

```cpp
namespace ngsignalscatter {

// Политика рассеяния света сигналов в атмосфере
// Моделирование эффекта гало/ореола вокруг сигнала

} // namespace ngsignalscatter
```

#### 6.3.5. `NgArcRisk.h` — Модель риска дуги пантографа

```cpp
namespace ngarc {

// namespace для расчёта риска возникновения дуги пантографа
// Факторы: обледенение контактной сети, ветер, износ, геометрия

float risk(float icingLevel, float windSpeed,
           float wearLevel, float geometryFactor);

} // namespace ngarc
```

#### 6.3.6. `NgPantoArc.h` — Визуализация дуги пантографа

```cpp
namespace ngarc {

class ArcEffect {
    // GPU-рендеринг дуги пантографа
    // частицы, свечение, звук
    // активация при подтверждённом контакте + нагрузке
};

} // namespace ngarc
```

### 6.4. Файлы для копирования (слайс 4)

| Файл в моде | Путь назначения | Тип |
|-------------|-----------------|-----|
| `viewer/include/TrafficLight.h` | `viewer/include/TrafficLight.h` | SDK (модификация) |
| `viewer/src/TrafficLight.cpp` | `viewer/src/TrafficLight.cpp` | SDK (модификация) |
| `viewer/include/TrafficLightsHandler.h` | `viewer/include/TrafficLightsHandler.h` | SDK (модификация) |
| `viewer/src/TrafficLightsHandler.cpp` | `viewer/src/TrafficLightsHandler.cpp` | SDK (модификация) |
| `viewer/include/NgSignalBeams.h` | `viewer/include/NgSignalBeams.h` | новый |
| `viewer/include/NgSignalLens.h` | `viewer/include/NgSignalLens.h` | новый |
| `viewer/include/NgSignalAtmosphere.h` | `viewer/include/NgSignalAtmosphere.h` | новый |
| `viewer/include/NgSignalScatterPolicy.h` | `viewer/include/NgSignalScatterPolicy.h` | новый |
| `viewer/include/NgArcRisk.h` | `viewer/include/NgArcRisk.h` | новый |
| `viewer/include/NgPantoArc.h` | `viewer/include/NgPantoArc.h` | новый |

---

## 7. Слайс 5: Дизельный выхлоп, стрелки, HUD, сезонные эффекты

### 7.1. Краткое описание

Визуализация дизельного выхлопа для тепловозов, анимация стрелочных переводов, сезонная смена текстур, HUD-виджеты, каденция анимации, перспектива скорости.

### 7.2. Изменения SDK

Нет. Все файлы — новые, не затрагивают существующий публичный API.

### 7.3. Новые файлы

#### 7.3.1. `NgDieselExhaust.h` — Выхлоп дизеля

```cpp
#pragma once
#include <vsg/all.h>
#include "NgDieselExhaustModel.h"

class NgDieselExhaust {
    // GPU-рендеринг дизельного выхлопа для TEM15/TEP70
    // Частицы дыма с физикой (температура, скорость, ветер)
    // Шейдеры для объёмного дыма

    void update(float dt, float engineLoad, float rpm);
    vsg::ref_ptr<vsg::Node> getNode() const;
};
```

#### 7.3.2. `NgDieselExhaustModel.h` — Модель выхлопа

```cpp
namespace ngdiesel {

// Профили выхлопа для разных моделей дизелей
struct Sample { float load; float particles; };
struct State { float temperature; float density; };
struct Response { float rate; float spread; };

} // namespace ngdiesel
```

#### 7.3.3. `NgTurnoutVisuals.h` — Визуализация стрелок

```cpp
namespace ngturnout {

class Visuals {
    // Анимация стрелочных переводов
    // Поворот перьев стрелки при переключении
    // Загрузка моделей стрелок из маршрута
    // Интеграция с топологией (получение состояния стрелок)

    void update(const simulator_switch_state_t& switches);
    vsg::ref_ptr<vsg::Node> getNode() const;
};

} // namespace ngturnout
```

#### 7.3.4. `NgSeasons.h` — Сезонные эффекты

```cpp
namespace ngseason {

class TreeIndex {
    // Индекс деревьев на маршруте для сезонной смены текстур
    // Загрузка данных о растительности из маршрута
    // Смена текстур: лето -> осень -> зима -> весна
};

// TreeIndex — структура для идентификации типа дерева
struct SeasonIndex {
    int summer, autumn, winter, spring;
};

} // namespace ngseason
```

#### 7.3.5. `NgHudKeyHandler.h` — Обработчик клавиш HUD

```cpp
// Обработка клавиш для отображения/скрытия HUD
// Включение/выключение виджетов: погода, профиль, расписание
```

#### 7.3.6. `NgHudLayout.h` — Компоновка HUD

```cpp
// Управление расположением HUD-элементов
// Адаптивная компоновка под разные разрешения экрана
```

#### 7.3.7. `NgSpeedPerspective.h` — Перспектива скорости

```cpp
namespace ngspeed {

// namespace для динамического изменения FOV в зависимости от скорости
// Эффект "туннельного зрения" на высокой скорости

float fovFactor(float speed, bool enabled);

} // namespace ngspeed
```

#### 7.3.8. `NgVehicleInitialBounds.h` — Начальные границы

```cpp
// Утилиты для установки начальных границ (bounding box)
// транспортных средств для корректного culling
```

#### 7.3.9. `NgVisualCadence.h` — Каденция анимации

```cpp
namespace ngvisual {

class Cadence {
    // Управление каденцией анимации (пропуск кадров)
    // для снижения нагрузки на CPU/GPU
    bool shouldAnimate(float dt);
};

} // namespace ngvisual
```

### 7.4. Файлы для копирования (слайс 5)

| Файл в моде | Путь назначения |
|-------------|-----------------|
| `viewer/include/NgDieselExhaust.h` | `viewer/include/NgDieselExhaust.h` |
| `viewer/include/NgDieselExhaustModel.h` | `viewer/include/NgDieselExhaustModel.h` |
| `viewer/include/NgTurnoutVisuals.h` | `viewer/include/NgTurnoutVisuals.h` |
| `viewer/include/NgSeasons.h` | `viewer/include/NgSeasons.h` |
| `viewer/include/NgHudKeyHandler.h` | `viewer/include/NgHudKeyHandler.h` |
| `viewer/include/NgHudLayout.h` | `viewer/include/NgHudLayout.h` |
| `viewer/include/NgSpeedPerspective.h` | `viewer/include/NgSpeedPerspective.h` |
| `viewer/include/NgVehicleInitialBounds.h` | `viewer/include/NgVehicleInitialBounds.h` |
| `viewer/include/NgVisualCadence.h` | `viewer/include/NgVisualCadence.h` |

---

## 8. Слайс 6: Evidence, реконнект, IO-controller

### 8.1. Краткое описание

Система сбора evidence (статистика сессии), управление реконнектом с восстановлением состояния, обработчик ввода IO-controller для NG, сброс ввода при реконнекте.

### 8.2. Изменения SDK (требуют разрешения)

#### 8.2.1. `viewer/include/VehiclesHandler.h`

**Тип изменения:** Крупное расширение публичного API

**Добавляемые публичные методы:**
```cpp
// NG звуки
ngweather::CabSound ngCriticalCabSound() noexcept;

// Evidence (статистика сессии)
int evidenceControl() const noexcept;
void noteEvidenceControlInput(int controlled) noexcept;
quint64 evidencePositionSequence() const noexcept;
QString evidenceTrainName(int controlled) const;
int evidenceEpkState(int controlled, int& cab) const noexcept;
EvidenceDrivingMode evidenceDrivingMode(int controlled) const noexcept;
QString evidenceModel(int controlled) const;
autopilot_timetable_t evidenceTimetable(int controlled) const;
void resetEvidenceControl() noexcept;

// Реконнект
void resetForReconnect();
bool reconnectNeedsAuthority() const noexcept;
bool hasControlAuthority() const noexcept;

// Cab culling
void setWeakCabCulling(bool active) noexcept;
void updateWeakCabCulling(const vsg::dvec3& eye);
bool weakCabCullingEnabled() const noexcept;

// Доступ к аналоговым сигналам
const std::vector<float>* ngVehicleAnalog(std::size_t i) const noexcept;
```

**Новые сигналы:**
```cpp
signals:
    void reconnectRejected(QString reason);
    void controlAuthorityChanged();
```

**Новые приватные поля:**
```cpp
// Cab culling
bool ngWeakCabCulling = false;
struct NgSoundPose { vsg::dvec3 position{}, orth{}, up{}; bool ready = false; };
std::vector<NgSoundPose> ngSoundPoses;
std::vector<std::size_t> ngCabGateVehicles;

// Evidence
std::chrono::steady_clock::time_point evidenceControlTimestamp{};
int evidenceRequestedVehicle = -1;

// Реконнект
bool ngReconnectMode = false;
bool ngAwaitingFreshState = false;
bool ngControlConfirmed = false;
bool ngFirstReconnectPosition = false;
double ngLastServerTime = -1.0;
```

**Новые `#include`:**
```cpp
#include <EvidenceControlIntent.h>
#include "NgWeatherAudioMix.h"
```

**Обоснование:** NG Mod добавляет систему evidence для сбора статистики сессии (пройденная дистанция, состояние EPK, режимы управления) и механизм безопасного реконнекта с верификацией состояния. Система реконнекта требует проверки authority перед отправкой команд.

#### 8.2.2. `viewer/include/RouteViewer.h`

**Тип изменения:** Крупное расширение публичного API

**Добавляемые приватные методы:**
```cpp
void requestLiveSubscriptions();
void rejectReconnect(const QString& reason);
```

**Добавляемые поля (NG-компоненты):**
```cpp
std::unique_ptr<NgWeatherAudio>        ngWeatherAudio;
std::unique_ptr<NgWeatherClient>       ngWeatherClient;
std::unique_ptr<NgWorldRain>           ngWorldRain;
std::unique_ptr<NgSignalBeams>         ngSignalBeams;
std::unique_ptr<NgWorldRain>           ngWorldLeaves;
std::unique_ptr<NgDieselExhaust>       ngDieselExhaust;
std::unique_ptr<NgWheelSnow>           ngWheelSnow;
std::unique_ptr<ngarc::ArcEffect>      ngArc;
std::unique_ptr<ngmirror::Effect>      ngMirrors;
std::unique_ptr<ngturnout::Visuals>    ngTurnouts;
std::unique_ptr<ngseason::TreeIndex>   ngTrees;
vsg::ref_ptr<vsg::vec4Array>           ngSeasonState;
std::array<vsg::ref_ptr<vsg::Options>, 12> ngSeasonOptions;
std::array<vsg::ref_ptr<vsg::Options>, 3>  ngPuddleOptions;
float puddleCoverage = 0.f;
int previousPuddleBand = -1;
ngskyglow::State ngSkyGlow;
int previousSkyGlowBand = -1;
size_t previousLeafSources = std::numeric_limits<size_t>::max();
vsg::ref_ptr<vsg::Options>             ngTrackOptions;
vsg::ref_ptr<vsg::vec4Value>           ngEnvironment;
std::unique_ptr<ngroof::Index>         ngRoofExposure;
```

**Добавляемые поля (реконнект):**
```cpp
enum class ReconnectPhase {
    Initial, Disconnected, Route, Stations, Vehicles, Signals, Fresh, Ready, Rejected
};
ReconnectPhase reconnectPhase = ReconnectPhase::Initial;
QByteArray routeIdentity, stationsIdentity, vehicleIdentity;
std::vector<QByteArray> reconnectInputInit;
std::chrono::steady_clock::time_point reconnectDeadline{};
```

**Добавляемые поля (память):**
```cpp
ngmemory::Policy ngMemoryPolicy;
```

**Добавляемые forward declarations:**
```cpp
class NgWeatherAudio;
class NgWeatherClient;
class NgWorldRain;
class NgSignalBeams;
class NgDieselExhaust;
class NgWheelSnow;
namespace ngarc { class ArcEffect; }
namespace ngmirror { class Effect; }
namespace ngturnout { class Visuals; }
namespace ngseason { class TreeIndex; }
namespace ngroof { class Index; }
```

**Обоснование:** RouteViewer — главный класс приложения, владеющий всеми NG-компонентами. Для интеграции NG-функций необходимо добавить unique_ptr для каждого NG-компонента. Система реконнекта требует нового enum-состояния и очереди восстановления.

#### 8.2.3. `viewer/IO-controller/include/io-controller.h`

**Тип изменения:** Модификация публичного API

**Добавляемый метод:**
```cpp
void discardInputForReconnect();
```

**Обоснование:** При переподключении необходимо очистить состояние pressed_keys, чтобы избежать "залипания" клавиш.

#### 8.2.4. `viewer/include/UpdateViewerHandler.h`

**Тип изменения:** Модификация публичного API

**Добавляемые методы:**
```cpp
void ngSoakCycleMovingCamera();
void ngSoakTakeMirrorOwner();
bool speedFocusEnabled() const;
void setSpeedFocusEnabled(bool enabled);
float speedFocusInfo() const;
```

**Добавляемые поля:**
```cpp
// cab motion
```

#### 8.2.5. `viewer/src/VehiclesHandler.cpp` — Реализация evidence и реконнекта

```cpp
void VehiclesHandler::resetForReconnect()
{
    // сброс состояния для реконнекта
    ngReconnectMode = true;
    ngAwaitingFreshState = false;
    ngControlConfirmed = false;
    ngFirstReconnectPosition = false;
    ngLastServerTime = -1.0;
    evidenceControlTimestamp = {};
    evidenceRequestedVehicle = -1;
}

bool VehiclesHandler::hasControlAuthority() const noexcept
{
    // если реконнект не активен — всегда true
    // если реконнект активен — только после подтверждения
    return !ngReconnectMode || ngControlConfirmed;
}

// Evidence методы:
int VehiclesHandler::evidenceControl() const noexcept
{
    // возвращает индекс управляемого ТС на момент сбора evidence
}

quint64 VehiclesHandler::evidencePositionSequence() const noexcept
{
    // порядковый номер записи позиции для синхронизации
    return pos_write.load(std::memory_order_acquire);
}
```

#### 8.2.6. `viewer/src/RouteViewer.cpp` — Инициализация NG-компонентов

```cpp
void RouteViewer::requestLiveSubscriptions()
{
    // запрос подписок на обновления после реконнекта
    // маршрут, станции, транспортные средства, сигналы
}

void RouteViewer::rejectReconnect(const QString& reason)
{
    // отклонение реконнекта (несовместимость версий)
    reconnectPhase = ReconnectPhase::Rejected;
    emit logMessage("Reconnect rejected: " + reason);
}
```

#### 8.2.7. `viewer/IO-controller/src/io-controller.cpp` — Реализация discard

```cpp
void IOController::discardInputForReconnect()
{
    // очистка всех pressed_keys
    // сброс состояния обработчиков
}
```

### 8.3. Новые файлы

#### 8.3.1. `EvidenceControlIntent.h` — Намерение управления

```cpp
#pragma once

enum class EvidenceDrivingMode {
    Unknown, Manual, Automatic, Coasting, Emergency
};

// Функции определения намерения управления (клавиши WASD, R, EPK)
// для сбора evidence
EvidenceDrivingMode detectDrivingMode(
    const std::vector<float>& analogSignals,
    bool epkActive);

bool hasControlInput(const std::vector<float>& analogSignals);
```

#### 8.3.2. `SessionEvidence.h` и `SessionEvidence.cpp` — Статистика сессии

```cpp
#pragma once
#include <chrono>
#include <vector>
#include <QString>

class SessionEvidence {
public:
    struct Entry {
        std::chrono::steady_clock::time_point timestamp;
        double position;           // пройденная дистанция
        int epkState;              // состояние EPK
        EvidenceDrivingMode mode;  // режим управления
        double speed;              // скорость
    };

    void record(double position, int epkState,
                EvidenceDrivingMode mode, double speed);
    void reset();

    const std::vector<Entry>& data() const { return entries; }
    double totalDistance() const;
    int epkActivations() const;

private:
    std::vector<Entry> entries;
    double lastPosition = 0.0;
    double cumulativeDistance = 0.0;
};
```

#### 8.3.3. `NgDisplayCompatibility.h` — Совместимость DLL дисплеев

```cpp
namespace ngdisplay {

// Проверка совместимости DLL дисплеев по SHA-256
// Подмена совместимых DLL приборов для NG-кабин

bool isCompatible(const std::string& dllPath);
void substitute(const std::string& originalDll,
                const std::string& ngDll);

} // namespace ngdisplay
```

#### 8.3.4. `NgWeatherAudio.h` — Звуки погоды

```cpp
class NgWeatherAudio {
    // Управление звуками погоды (дождь, гром, ветер)
    // Интеграция со SoundManager
    void update(float rainIntensity, float thunderIntensity,
                float windIntensity);
};
```

#### 8.3.5. `NgWeatherAudioMix.h` — Микширование звуков погоды

```cpp
namespace ngweather {

enum class CabSound { Unknown, Idle, Active, Epk };

// Состояние звукового сигнала
OneShotSignal {
    bool step(const std::vector<float>& analog);
};

// Определение текущего звука кабины
CabSound signalState(
    const std::vector<std::size_t>& prioritySignals,
    bool epkMapped,
    const std::vector<float>& analog);

// Слияние звуков для нескольких кабин
CabSound mergeCabSound(CabSound a, CabSound b);

} // namespace ngweather
```

### 8.4. Файлы для копирования (слайс 6)

| Файл в моде | Путь назначения | Тип |
|-------------|-----------------|-----|
| `viewer/include/VehiclesHandler.h` | `viewer/include/VehiclesHandler.h` | SDK (модификация) |
| `viewer/src/VehiclesHandler.cpp` | `viewer/src/VehiclesHandler.cpp` | SDK (модификация) |
| `viewer/include/RouteViewer.h` | `viewer/include/RouteViewer.h` | SDK (модификация) |
| `viewer/src/RouteViewer.cpp` | `viewer/src/RouteViewer.cpp` | SDK (модификация) |
| `viewer/IO-controller/include/io-controller.h` | `viewer/IO-controller/include/io-controller.h` | SDK (модификация) |
| `viewer/IO-controller/src/io-controller.cpp` | `viewer/IO-controller/src/io-controller.cpp` | SDK (модификация) |
| `viewer/include/UpdateViewerHandler.h` | `viewer/include/UpdateViewerHandler.h` | SDK (модификация) |
| `viewer/src/UpdateViewerHandler.cpp` | `viewer/src/UpdateViewerHandler.cpp` | SDK (модификация) |
| `viewer/include/EvidenceControlIntent.h` | `viewer/include/EvidenceControlIntent.h` | новый |
| `viewer/include/SessionEvidence.h` | `viewer/include/SessionEvidence.h` | новый |
| `viewer/src/SessionEvidence.cpp` | `viewer/src/SessionEvidence.cpp` | новый |
| `viewer/include/NgDisplayCompatibility.h` | `viewer/include/NgDisplayCompatibility.h` | новый |
| `viewer/include/NgWeatherAudio.h` | `viewer/include/NgWeatherAudio.h` | новый |
| `viewer/include/NgWeatherAudioMix.h` | `viewer/include/NgWeatherAudioMix.h` | новый |
| `viewer/include/NgHudKeyHandler.h` | `viewer/include/NgHudKeyHandler.h` | новый (из слайса 5) |

---

## 9. Слайс 7: Сборка (CMake), инфраструктура, тесты

### 9.1. Краткое описание

Обновление файлов сборки для включения NG-компонентов, добавление NG-тестов, флагов компиляции.

### 9.2. Изменения без SDK

#### 9.2.1. `viewer/CMakeLists.txt`

**Тип изменения:** Модификация

**Добавляемая зависимость:**
```cmake
find_package(OpenAL REQUIRED)
target_link_libraries(viewer PRIVATE OpenAL::OpenAL)
```

**Добавляемые флаги (MinGW):**
```cmake
if(MINGW)
    set_target_properties(viewer PROPERTIES LINK_FLAGS "-mwindows")
endif()

if(MSVC)
    set_target_properties(viewer PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
```

#### 9.2.2. Корневой `CMakeLists.txt`

**Тип изменения:** Модификация (опционально)

Возможные изменения:
```cmake
# Опция сборки общих библиотек (если требуется для тестов)
option(BUILD_SHARED_LIBS "Build shared libraries" ON)

# Подключение NG-тестов (если выделены в отдельную директорию)
# add_subdirectory(viewer/tests)
```

#### 9.2.3. `viewer/src/Settings.cpp` — Парсинг CLI-аргументов NG

**Добавляемая логика:**
```cpp
// Парсинг новых CLI-аргументов:
// --ng-weather <preset>
// --ng-season <season>
// --ng-weather-quality <0-3>
// --ng-mirror-quality <0-3>
// --ng-speed-fov <on/off>
```

### 9.3. Новые тесты

#### 9.3.1. `viewer/tests/ng_arc_model_test.cpp`

Тест модели риска дуги пантографа:
- Проверка функции `ngarc::risk()` с разными параметрами
- Проверка крайних случаев (icing=0, wind=0)

#### 9.3.2. `viewer/tests/ng_tep70_110_glass_heat_test.cpp`

Тест обогрева стёкол ТЭП70:
- Проверка: условие активации обогрева
- Проверка: таяние льда при включённом обогреве

#### 9.3.3. `viewer/tests/ng_wire_icing_test.cpp`

Тест обледенения контактной сети:
- Проверка: накопление льда в зависимости от погоды
- Проверка: влияние на риск дуги

#### 9.3.4. `viewer/tests/wheel_cloud_test.cpp`

Тест снежной пыли из-под колёс:
- Проверка: количество частиц в зависимости от скорости
- Проверка: влияние ветра на направление

### 9.4. Файлы для копирования (слайс 7)

| Файл в моде | Путь назначения | Тип |
|-------------|-----------------|-----|
| `viewer/CMakeLists.txt` | `viewer/CMakeLists.txt` | модификация |
| `viewer/src/Settings.cpp` | `viewer/src/Settings.cpp` | модификация |
| `viewer/tests/ng_arc_model_test.cpp` | `viewer/tests/ng_arc_model_test.cpp` | новый |
| `viewer/tests/ng_tep70_110_glass_heat_test.cpp` | `viewer/tests/ng_tep70_110_glass_heat_test.cpp` | новый |
| `viewer/tests/ng_wire_icing_test.cpp` | `viewer/tests/ng_wire_icing_test.cpp` | новый |
| `viewer/tests/wheel_cloud_test.cpp` | `viewer/tests/wheel_cloud_test.cpp` | новый |

---

## 10. Изменения SDK (требуют отдельного разрешения)

### 10.1. Сводная таблица

| № | Файл | Тип изменения | Критичность | Причина |
|---|------|---------------|-------------|---------|
| 1 | `graphics/include/graphics/WorldCulling.h` | Расширение `add()`, новые методы/поля | **Высокая** | Погодная видимость |
| 2 | `network/include/tcp-client.h` | Новые публичные методы | **Высокая** | Реконнект и блокировка команд |
| 3 | `viewer/include/VehicleExterior.h` | Изменение `step()`, новые поля/методы | **Высокая** | NG-рендеринг, звуки, culling |
| 4 | `viewer/include/AnimatedDatabasePager.h` | Новые виртуальные методы | **Высокая** | Управление памятью GPU |
| 5 | `viewer/include/VehiclesHandler.h` | ~25 новых методов, сигналы | **Высокая** | Evidence, реконнект |
| 6 | `viewer/include/RouteViewer.h` | ~15 новых полей, методы | **Высокая** | Интеграция NG-компонентов |
| 7 | `viewer/include/TrafficLight.h` | Новые методы (beamLenses) | **Средняя** | Лучи сигналов |
| 8 | `viewer/include/TrafficLightsHandler.h` | Новые методы (refreshSnapshot) | **Средняя** | Лучи сигналов |
| 9 | `viewer/IO-controller/include/io-controller.h` | 1 новый метод (discardInput) | **Средняя** | Реконнект |
| 10 | `viewer/include/UpdateViewerHandler.h` | Новые методы (cab motion) | **Средняя** | Раскачивание кабины |
| 11 | `viewer/include/NewSkybox.h` | Изменение конструктора, новые методы | **Средняя** | Погода и облака |
| 12 | `viewer/include/settings.h` | Новые поля | **Низкая** | Только данные |
| 13 | `viewer/include/MyGui.h` | Новые поля + метод showWeather() | **Низкая** | Только GUI |
| 14 | `viewer/include/Sun.h` | Новые поля | **Низкая** | Только данные |

### 10.2. Обратная совместимость

Все изменения SDK спроектированы с обратной совместимостью:

| Изменение | Механизм совместимости |
|-----------|----------------------|
| `WorldCulling::add()` | Параметры `radius=-1.0, memoryEligible=false` (по умолчанию) |
| `VehicleExterior::step()` | Параметр `bool localDetail=false` в конце (по умолчанию) |
| `AnimatedDatabasePager::updateSceneGraph()` | Переопределение виртуального метода — существующий код не вызывает |
| `VehiclesHandler` | Все новые методы — расширение, старые сигнатуры не меняются |
| `settings_t` | Новые поля с значениями по умолчанию (не активны) |
| `NewSkybox` | Новые параметры конструктора с умолчаниями |

### 10.3. Риски

1. **WorldCulling.h** — изменение `add()` может потребовать перекомпиляции всех клиентов SDK
2. **AnimatedDatabasePager** — переопределение `updateSceneGraph()` может изменить поведение, если родительский метод вызывается
3. **VehiclesHandler** — новые сигналы могут потребовать обновления слотов в других компонентах
4. **RouteViewer** — добавление NG-полей может увеличить время компиляции и потребление памяти

---

## 11. Карта зависимостей между слайсами

```
Слайс 1 (SDK: WorldCulling, tcp-client, filesystem)
  │
  ├──► Слайс 2 (Осадки — зависит от WorldCulling, NgWeather)
  │       │
  │       └──► Слайс 5 (Сезоны — зависит от NgWeather)
  │
  ├──► Слайс 3 (Кабина — зависит от AnimatedDatabasePager)
  │       │
  │       ├──► Слайс 4 (Сигналы — независим)
  │       │
  │       └──► Слайс 5 (Выхлоп, стрелки — независимы)
  │
  ├──► Слайс 6 (Evidence, реконнект — зависит от tcp-client)
  │
  └──► Слайс 7 (CMake, тесты — завершающий)
```

### Рекомендуемый порядок выполнения:

```
Слайс 1 ──► Слайс 2 ──► Слайс 3 ──► Слайс 4 ──► Слайс 5 ──► Слайс 6 ──► Слайс 7
   │            │            │            │            │            │
   └───── коммит + push ─────┴───── коммит + push ─────┴───── коммит + push
```

Каждый слайс самодостаточен и не ломает сборку проекта. После каждого слайса — коммит и push.