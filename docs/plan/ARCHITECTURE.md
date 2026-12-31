# Архитектура RRS-NG-Mod

**Дата:** 31.12.2026  
**Базовая версия:** RRS v1.10.0 (коммит a069b485)  
**Версия мода:** RRS-NG-Mod 1.10 (коммит 55ecf7e)

---

## Содержание

1. [Общая архитектура](#1-общая-архитектура)
2. [Sidecar-компоновка](#2-sidecar-компоновка)
3. [Погодная система](#3-погодная-система)
4. [Осадки и визуальные эффекты](#4-осадки-и-визуальные-эффекты)
5. [Стёкла, дворники и обогрев](#5-стёкла-дворники-и-обогрев)
6. [Зеркала заднего вида](#6-зеркала-заднего-вида)
7. [Сигналы и дуга пантографа](#7-сигналы-и-дуга-пантографа)
8. [Кабина и управление](#8-кабина-и-управление)
9. [HUD и интерфейс](#9-hud-и-интерфейс)
10. [Реконнект и evidence](#10-реконнект-и-evidence)
11. [Управление памятью GPU](#11-управление-памятью-gpu)
12. [Новогодняя тематика (NY)](#12-новогодняя-тематика-ny)
13. [Модифицированные SDK-компоненты](#13-модифицированные-sdk-компоненты)
14. [Зависимости от внешних библиотек](#14-зависимости-от-внешних-библиотек)
15. [Полный список файлов мода](#15-полный-список-файлов-мода)

---

## 1. Общая архитектура

### 1.1. Концепция

RRS-NG-Mod — это **sidecar-модификация** для Russian Railway Simulator (RRS). Мод не заменяет оригинальные исполняемые файлы игры, а устанавливается параллельно в отдельную директорию `<game>/rrs-ng-mod/` и использует ресурсы оригинальной игры (маршруты, конфигурации, модели, текстуры).

```
<game>/                          # Оригинальная установка RRS
  bin/
    simulator.exe
    viewer.exe
    network.dll
    io-controller.dll
  cfg/
    settings.xml
    ...
  routes/
    ...
  data/
    ...
  rrs-ng-mod/                    # Установка NG мода
    bin/
      viewer.exe                 # NG Viewer (sidecar)
      network.dll                # NG network DLL
      io-controller.dll          # NG IO-controller DLL
```

### 1.2. Компонентная архитектура

Мод состоит из следующих крупных подсистем:

```
┌────────────────────────────────────────────────────────────────────┐
│                        RRS-NG-Mod Viewer                          │
├────────────────────────────────────────────────────────────────────┤
│                                                                    │
│  ┌──────────────┐  ┌──────────────┐  ┌────────────────────────┐   │
│  │  Погода      │  │  Осадки      │  │  Стёкла / Дворники /   │   │
│  │  NgWeather   │─▶│  NgWorldRain │  │  Зеркала               │   │
│  │  NgWind      │  │  NgGlassRain │  │  NgGlassRain           │   │
│  │  NgCloud     │  │  NgWheelSnow │  │  NgExternalWipers      │   │
│  │  NgSkyGlow   │  │  NgPuddles   │  │  NgMirror              │   │
│  └──────────────┘  └──────────────┘  └────────────────────────┘   │
│                                                                    │
│  ┌──────────────┐  ┌──────────────┐  ┌────────────────────────┐   │
│  │  Сигналы     │  │  Кабина      │  │  HUD / Интерфейс       │   │
│  │  NgSignal*   │  │  NgCab*      │  │  NgHudLayout           │   │
│  │  NgArc*      │  │  VehicleExt. │  │  NgHudKeyHandler       │   │
│  │              │  │  AnimatedDB  │  │  MyGui                 │   │
│  └──────────────┘  └──────────────┘  └────────────────────────┘   │
│                                                                    │
│  ┌──────────────┐  ┌──────────────┐  ┌────────────────────────┐   │
│  │  Реконнект   │  │  Evidence    │  │  NY тематика           │   │
│  │  tcp-client  │  │  SessionEv.  │  │  NgNyCabGarland        │   │
│  │  VehiclesH.  │  │  EvidenceCI  │  │  NgNyProfile           │   │
│  │  RouteViewer │  │              │  │  NgNyAnchors           │   │
│  └──────────────┘  └──────────────┘  └────────────────────────┘   │
│                                                                    │
│  ┌────────────────────────────────────────────────────────────┐    │
│  │  SDK: WorldCulling, filesystem, settings, MyGui, Logger    │    │
│  └────────────────────────────────────────────────────────────┘    │
│                                                                    │
└────────────────────────────────────────────────────────────────────┘
```

### 1.3. Взаимодействие с оригинальным RRS

Мод не заменяет оригинальные компоненты:

| Компонент | Оригинальный RRS | RRS-NG-Mod |
|-----------|-----------------|-------------|
| Сервер симуляции | `simulator.exe` | Не изменяется |
| Сетевой протокол | TCP на 127.0.0.1:1992 | Тот же протокол + расширения |
| Физика | В сервере | Не изменяется |
| Маршруты | В `routes/` | Читаются из оригинальной директории |
| Модели | В `data/models/` | Читаются из оригинальной директории |
| Viewer | `bin/viewer.exe` | Заменяется на NG Viewer |
| network.dll | `bin/network.dll` | Заменяется на NG версию |
| io-controller.dll | `bin/io-controller.dll` | Заменяется на NG версию |

---

## 2. Sidecar-компоновка

### 2.1. Механизм (`filesystem/src/filesystem.cpp`)

При запуске NG Viewer из `<game>/rrs-ng-mod/bin/`, конструктор `FileSystem` детектирует эту компоновку и **перенаправляет корневую директорию** на `<game>/bin/`:

```cpp
// Псевдокод логики:
if (exeDir.dirName() == "bin"
    && parentDir.dirName() == "rrs-ng-mod"
    && grandParentDir содержит simulator.exe, settings.xml, routes/, data/)
{
    app_dir = grandParentDir/bin;   // используем оригинальное дерево
}
```

**Валидация:** Проверяется наличие `bin/simulator.exe`, `cfg/settings.xml`, `routes/`, `data/`.

### 2.2. Преимущества

- Оригинальная установка RRS не затрагивается
- Простая установка/удаление (копирование/удаление папки `rrs-ng-mod/`)
- Возможность параллельного использования оригинального и NG Viewer
- Обновления мода не требуют переустановки игры

---

## 3. Погодная система

Погодная система — центральная подсистема мода, от которой зависят практически все визуальные эффекты.

### 3.1. Пресеты погоды (`NgWeather.h`)

```cpp
namespace ngweather {

struct Preset {
    float rain;      // 0..1 интенсивность дождя
    float thunder;   // 0..1 интенсивность грозы
    bool fast;       // ветрено
    int sky;         // индекс неба 0..4
};

Preset preset(int i);  // 14 пресетов (0-13)
```

| Индекс | Название | Rain | Thunder | Fast | Sky |
|--------|----------|------|---------|------|-----|
| 0 | Ясно | 0 | 0 | - | 0 |
| 1 | Малооблачно | 0 | 0 | - | 1 |
| 2 | Облачно | 0 | 0 | - | 2 |
| 3 | Пасмурно | 0 | 0 | - | 3 |
| 4 | Гроза | 0.8 | 0.6 | ✓ | 4 |
| 5 | Слабый дождь | 0.2 | 0 | - | 3 |
| 6 | Умеренный дождь | 0.5 | 0 | - | 3 |
| 7 | Сильный дождь | 0.8 | 0 | - | 4 |
| 8 | Морось | 0.4 | 0 | - | 3 |
| 9 | Ливень | 1.0 | 0 | - | 4 |
| 10 | Шторм 1 | 0.3 | 0.3 | ✓ | 4 |
| 11 | Шторм 2 | 0.6 | 0.6 | ✓ | 4 |
| 12 | Шторм 3 | 1.0 | 1.0 | ✓ | 4 |
| 13 | Плотный туман | 0 | 0 | - | 3 |

### 3.2. Плавные переходы (`NgWeatherTransition.h`)

```cpp
struct Transition {
    int applied = -1;    // применённый пресет
    int requested = -1;  // запрошенный пресет
    float rain, thunder, wind, cloud, fog;  // текущие (плавные) значения

    void update(int request, float desiredRain, float desiredThunder,
                float desiredWind, float dt);
    // Плавное движение всех параметров к целевым значениям
    // Коалесценция: не перестраивает сцену каждый кадр
};
```

### 3.3. Видимость по погоде (`NgWeatherVisibility.h`)

```cpp
namespace ngvisibility {

// Расчёт целевой дистанции видимости:
//   - configured: базовый лимит из настроек
//   - fogStrength: 0..1 туман
//   - snow: 0..1 снегопад
//   - quality: 0..3 качество
//   - winter: зимний сезон
double target(double configured, double fogStrength,
              double snow, int quality, bool winter);

// Плавное приближение к целевой дистанции:
//   - скорость изменения: не быстрее 650-700 м/с
double approach(double current, double goal, double dt);

// Фильтр: только статические .gltf модели (без сигналов/анимаций)
bool optionalPath(const std::string& path);

// Анализ .gltf: вычисление консервативного радиуса модели (до 240 м)
double staticRadius(const std::string& gltfPath);

} // namespace ngvisibility
```

### 3.4. HTTP-клиент погоды (`NgWeatherClient.h`)

Для многопользовательской игры мод поддерживает синхронизацию погоды через HTTP:

- Endpoint: `RRS_NG_WEATHER_URL` (bearer token) или `RRS_NG_WEATHER_LIVE_URL` (automatic discovery)
- Формат: JSON с `current` и `pending` состоянием
- Поля: `revision`, `effective`, `issued`, `seed`, `weather`, `rain`, `thunder`, `wind`, `season`, `haze`
- Механизм: опрос с интервалом min 16s, поддержка ETag, обработка 304/200

### 3.5. Визуальные компоненты погоды

| Компонент | Файл | Описание |
|-----------|------|----------|
| Ветер | `NgWind.h` | Стабильный shared-ветер с порывами, хэшированное направление от seed |
| Облака | `NgCloudMotion.h` | Движение облаков, привязанное к мировому ветру (экспоненц. сглаживание) |
| Свечение неба | `NgSkyGlow.h` | Зарево от городских огней (анализ renderer-provided lights) |
| Звуки погоды | `NgWeatherAudio.h` | Синтез звуков дождя и грома через OpenAL (PCM, noise-based) |
| Микширование | `NgWeatherAudioMix.h` | Определение критических звуков (EPK, свисток) для приглушения погоды |

### 3.6. Интеграция с существующими компонентами

**WorldCulling** — расширен для погодной видимости:
- Новый метод `updateWeatherVisibility()` динамически меняет лимит видимости
- `WeatherTile` — микро-тайлы для статической сцены, управляемые погодой
- Поддержка аппаратного лимита (ограничение по памяти GPU)

**NewSkybox** — расширен для поддержки атмосферы:
- Параметры `atmosphere`, `weatherQuality`, `environment` в конструкторе
- Метод `set_environment()` — обновляет погодные параметры неба
- Метод `update_clouds()` — двигает облака с помощью `ngcloud::Motion`

**Settings** — новые поля: `ng_online_weather`, `ng_season`, `ng_weather_preset`, `ng_weather_quality`

**MyGui** — новые поля состояния погоды, виджет `showWeather()`

---

## 4. Осадки и визуальные эффекты

### 4.1. Мировой дождь (`NgWorldRain.h`)

- Пространственная решётка стрик дождя в мировом пространстве
- Один instanced depth-tested pass
- Направление частиц от ветра
- LOD по расстоянию от камеры
- 4 уровня качества (low/medium/high/ultra)

### 4.2. Дождь/снег на стекле (`NgGlassRain.h`)

Наиболее сложный визуальный компонент мода:

```
NgGlassRain
├── GPU-рендеринг капель, снежинок, льда на текстуре стекла
├── Измеренная геометрия проёмов и дуга щёток
├── Локальная гравитация + аэродинамический сдвиг
├── Интеграция с дворниками (стирание области контакта)
├── Поддержка известных профилей стёкол (CHS2T, TEP70, EP1M, TEM15, RA3)
└── PipelineCache для шейдеров стекла
```

**Ключевые структуры:**
```cpp
namespace ngglass {

// Поиск индекса дворника по имени узла
// Имена: Cab1_Dwornik_L, Cab1_Dwornik_R, Cab2_Dwornik_L, Cab2_Dwornik_R
int bladeIndex(const vsg::Object& object);

// Поиск узлов дворников в сцене (FindBlades)
struct FindBlades : vsg::Inherit<vsg::Visitor, FindBlades> {
    std::array<vsg::ref_ptr<vsg::MatrixTransform>, 4> blades{};
};

// Проверка поддержки данного стекла
bool supported(const std::string& path);

// Конвертация координат: GLTF -> vehicle space
vsg::dvec3 toVehicle(vsg::dvec3 gltf);  // {x, -z, y}

} // namespace ngglass
```

### 4.3. Снежные эффекты

| Компонент | Файл | Описание |
|-----------|------|----------|
| Снег на террейне | `NgTerrainSnow.h` | Коллизионная сетка из VSG-геометрии, верхняя огибающая |
| Снег на ТС | `NgVehicleSnow.h` | Накопление снега на крышах, сброс при смене сезона |
| Снежная пыль из-под колёс | `NgWheelSnow.h` | Мировой trail, зависимость от скорости, ветра, длины состава |
| Карта высот снега | `NgSnowOcclusion.h` | Локальные коллизионные proxy, ячейки 2 м |

### 4.4. Прочие осадки и эффекты

| Компонент | Файл | Описание |
|-----------|------|----------|
| Лужи | `NgPuddles.h` | Визуальное накопление воды, 3 уровня (band) |
| Источники света для дождя | `NgRainLights.h` | До 8 ближайших источников для подсветки частиц |
| Экспозиция крыши | `NgRoofExposure.h` | Определение открытости крыши для снега/льда |
| Листва | `NgLeafSources.h` | Профили крон деревьев из GLTF (центр, радиус, высота) |
| Песок/Пыль | `NgSandDust.h`, `NgSandDustModel.h` | Для верифицированных форсунок, bounded instanced batch |
| Обогрев стёкол ТЭП70 | `NgTepGlassHeat.h` | Визуальная аппроксимация обдува, таяние снега |

---

## 5. Стёкла, дворники и обогрев

### 5.1. Профили стёкол (`NgGlassProfiles.h`)

Измеренные профили для реалистичной симуляции стекания воды:

- CHS2T
- TEP70-0545, TEP70-0212, TEP70-0555
- EP1M
- TEM15
- RA3

Профили содержат точки полигонов стекла для расчёта траекторий капель.

### 5.2. Внешние дворники (`NgExternalWipers.h`)

Измеренная геометрия дворников для:

- CHS2T
- TEP70
- EP1M

```cpp
struct Profile {
    std::string model;
    double pivotX, pivotY;     // ось вращения
    double bladeLength;        // длина щётки
    double angleMin, angleMax; // углы поворота
};
```

### 5.3. Штатные дворники (`NgStockWipers.h`)

Поддержка штатных щёток TEM15-010/011 с измеренными центрами крепления и резинками.

### 5.4. Обработка клавиш дворников

| Файл | Описание |
|------|----------|
| `NgWiperKeyHandler.h` | Обработчик F13-F16 и chord-комбинаций |
| `NgWiperChord.h` | Распознавание Ctrl+Shift+8/9 для дворников |

### 5.5. Обогрев стёкол (`NgTepGlassHeat.h`)

```cpp
namespace ngtepheat {

struct Thermal {
    // Температура стекла
    // Таяние снега/льда при работающем калорифере и дизеле
    // Активация: штатный автозапуск, калорифер
    // Проверка: работает ли дизель, включён ли обогрев
};

} // namespace ngtepheat
```

---

## 6. Зеркала заднего вида

### 6.1. Рендеринг зеркал (`NgMirror.h`)

Реалистичные planar-зеркала с off-screen рендером:

```cpp
namespace ngmirror {

struct Quality {
    uint32_t width, height;    // разрешение текстуры зеркала
    double farDistance;        // дальность рендера
    double seconds;            // интервал обновления
    int count;                 // количество зеркал
};

Quality quality(int q);
// 0: отключено
// 1: 128x192, 90м, 0.125s
// 2: 256x384, 180м, 0.067s (default)
// 3: 384x576, 350м, 0.04s

// Off-axis проекция для каждого зеркала
struct PlaneCamera {
    vsg::dvec3 eye{}, center{}, right{}, up{}, normal{};
    vsg::dmat4 proj{};
    // Расчёт матрицы проекции по точкам полигона зеркала
};

class Effect {
    std::array<Slot, 2> mirrorSlots{};  // левое/правое
    // Каждый слот: vsg::View + vsg::LookAt + MatrixProjection
    // Рендеринг сцены с точки отражения
    // Применение маски для исключения original-зеркал
};

} // namespace ngmirror
```

### 6.2. Профили зеркал (`NgMirrorProfiles.h`)

Измеренные профили для моделей: VL60k, VL60pk, EP1m, TEP70, CHS2T. Содержат нормали и точки полигонов.

### 6.3. Маска зеркал (`NgMirrorMask.h`)

Маски для reflection/оригинальных зеркал. Tagging и wrapping узлов для исключения из рендера.

### 6.4. Качество зеркал

Настраивается в `settings_t`:
```cpp
int ng_mirror_quality = 2;           // 0 off / 1 low / 2 med / 3 max
bool ng_mirror_quality_explicit = false;
```

---

## 7. Сигналы и дуга пантографа

### 7.1. Лучи сигналов

| Компонент | Файл | Описание |
|-----------|------|----------|
| Линзы | `NgSignalLens.h` | Чтение линз из flat nodes, структуры Lens/Beam/Beams |
| Лучи | `NgSignalBeams.h` | Instanced billboard, GLSL-шейдер встроен в файл |
| Атмосфера | `NgSignalAtmosphere.h` | Патчинг шейдеров для атмосферного затухания |
| Рассеяние | `NgSignalScatterPolicy.h` | Weather medium + локальный дым |

Лучи сигналов создают видимые конусы света для улучшения видимости сигналов в условиях тумана/ночи.

### 7.2. Модификация SDK

**TrafficLight.h** — добавлены:
```cpp
vsg::ref_ptr<vsg::Node> beamLenses() const;  // геометрия линз
bool beamGeometryReady() const;               // готовность геометрии
```

**TrafficLightsHandler.h** — добавлены:
```cpp
void refreshSnapshot();                       // обновление видимых лучей
vsg::ref_ptr<vsg::Node> visibleBeams() const; // группа видимых лучей
```

### 7.3. Дуга пантографа

| Компонент | Файл | Описание |
|-----------|------|----------|
| Риск дуги | `NgArcRisk.h` | Оценка риска: обледенение, скорость, ветер, осадки |
| Триггер | `NgArcTrigger.h` | Параметры вспышки: радиус, opacity, ночной коэффициент |
| Модели | `NgArcModel.h` | Известные body-файлы VL60k/VL60pk |
| Визуализация | `NgPantoArc.h` | GPU-частицы, расчёт влажности провода |

---

## 8. Кабина и управление

### 8.1. Обзор компонентов кабины

| Компонент | Файл | Описание |
|-----------|------|----------|
| Видимость кабины | `NgCabVisibility.h` | Culling: отдельные interior-файлы, дистанц. отсечение |
| Атмосфера кабины | `NgCabAtmosphere.h` | Патчинг шейдеров для отражённого света |
| Раскачивание | `NgCabMotion*` | **Не реализовано** в текущей версии мода |

### 8.2. Culling кабины

Мод использует **слабое culling кабины** (`ngWeakCabCulling`):

```cpp
// VehicleExterior.h
bool ngWeakCabCulling = false;
vsg::ref_ptr<vsg::Switch> ngSeparateCabGate;

// Когда ngWeakCabCulling = true:
//   - кабина остаётся видимой даже при камере снаружи
//   - необходимо для рендеринга зеркал
//   - отдельный Switch (ngSeparateCabGate) для управления видимостью
```

### 8.3. Модификация VehicleExterior

```cpp
// Сигнатура step() расширена параметром localDetail:
void step(float t, float dt, std::vector<float>* server_signals,
          bool localDetail);

// Новые поля:
std::vector<std::size_t> ngPrioritySoundSignals;  // приоритетные звуки
std::vector<ngweather::OneShotSignal> ngPriorityOneShots;
bool ngPriorityEpkMapped = false;
ngvisual::Cadence ngAnimationCadence;

// Новые методы:
void attachVehicleModel(vsg::ref_ptr<vsg::Node> model,
                        const std::string& path,
                        bool eligibleInterior);
bool updateWeakCabVisibility(const vsg::dvec3& eye, bool forceVisible);
std::size_t applyWeakInitialBounds(double vehicleLength);
```

### 8.4. IO-Controller

Добавлен метод `discardInputForReconnect()`:
```cpp
void IOController::discardInputForReconnect();
// Очистка pressed_keys при переподключении
```

---

## 9. HUD и интерфейс

### 9.1. HUD-виджеты

| Компонент | Файл | Описание |
|-----------|------|----------|
| Компоновка | `NgHudLayout.h` | Отображение станций (prev/target/next), пресеты погоды |
| Клавиши HUD | `NgHudKeyHandler.h` | Обработчик F7-F11 для переключения виджетов |

### 9.2. FOV от скорости (`NgSpeedPerspective.h`)

```cpp
namespace ngfocus {
// Опциональная коррекция FOV в зависимости от скорости
// Эффект "туннельного зрения" на высокой скорости
float fovFactor(float speed, bool enabled);
}
```

Настройка: `ng_speed_fov` (bool) и `ng_speed_fov_diagnostics` (bool) в `settings_t`.

### 9.3. Модификация MyGui

В `GUIParams` добавлены поля состояния:
```cpp
bool ng_fog;
bool ngOnlineWeather, ngSyncConfigured, ngSyncConnected, ngSyncDisconnect;
bool ngGlassWipers, ngTemWipersAvailable, ngTepHeatAvailable;
int ngWeatherVolume;
float ngRoofExposure, ngStaticLimit, ngStaticConfigured;
int ng_weather, ng_season, ngEffectiveSeason;
bool ngSeasonTextures;
```

Добавлен метод `showWeather()` для отображения виджета погоды.

---

## 10. Реконнект и evidence

### 10.1. Система реконнекта

При разрыве соединения с сервером мод выполняет восстановление с верификацией:

```
Состояния реконнекта (ReconnectPhase):
  Initial ──► Disconnected ──► Route ──► Stations ──► Vehicles
      └────────── Signals ──── Fresh ──► Ready
                                      └── Rejected
```

**Ключевые элементы:**
- `TcpClient::stopReconnect()` — полная остановка реконнекта
- `TcpClient::setCommandsEnabled(bool)` — блокировка команд при реконнекте
- `TcpClient::resetReceiveState()` — сброс состояния приёма
- `VehiclesHandler::resetForReconnect()` — сброс состояния ТС
- `VehiclesHandler::reconnectNeedsAuthority()` — проверка authority
- `VehiclesHandler::hasControlAuthority()` — подтверждение управления
- `RouteViewer::requestLiveSubscriptions()` — переподписка на обновления
- `RouteViewer::rejectReconnect(QString)` — отклонение реконнекта

### 10.2. TCP-фрейминг

`slotReceive()` полностью переписан для строгой валидации:

```cpp
// Базовая схема нового фрейминга:
// [4B: size][1B: type][1B: compressed][4B: decompressed_size][payload]
// Проверки:
// - MinFrame <= size <= MaxFrame (128 MB)
// - type <= STYPE_SET_VEHICLE_CONTROL_PRIORITY
// - compressed: 0 или 1
// - header размер: 10 (plain) или 14 (compressed)
// - payloadSize совпадает с size - header
// - decompressed_size > 0 для compressed
```

### 10.3. Evidence (статистика сессии)

Система сбора статистики о сессии управления:

```cpp
// EvidenceControlIntent.h
enum class EvidenceDrivingMode {
    Unknown, Manual, Automatic, Coasting, Emergency
};

// Определение режима управления по аналоговым сигналам
EvidenceDrivingMode detectDrivingMode(
    const std::vector<float>& analogSignals, bool epkActive);

// SessionEvidence.h
class SessionEvidence {
    struct Entry {
        std::chrono::steady_clock::time_point timestamp;
        double position;           // пройденная дистанция
        int epkState;              // состояние EPK
        EvidenceDrivingMode mode;  // режим управления
        double speed;              // скорость
    };

    void record(double position, int epkState,
                EvidenceDrivingMode mode, double speed);
    double totalDistance() const;
    int epkActivations() const;
};
```

**Методы VehiclesHandler для evidence:**
```cpp
int evidenceControl() const;              // индекс управляемого ТС
quint64 evidencePositionSequence() const; // порядковый номер позиции
QString evidenceTrainName(int controlled) const;
int evidenceEpkState(int controlled, int& cab) const;
EvidenceDrivingMode evidenceDrivingMode(int controlled) const;
QString evidenceModel(int controlled) const;
autopilot_timetable_t evidenceTimetable(int controlled) const;
```

### 10.4. Совместимость DLL дисплеев (`NgDisplayCompatibility.h`)

```cpp
namespace ngdisplay {
// Проверка SHA-256 DLL дисплеев
// Подмена совместимых DLL для NG-кабин
bool isCompatible(const std::string& dllPath);
void substitute(const std::string& originalDll,
                const std::string& ngDll);
}
```

---

## 11. Управление памятью GPU

### 11.1. Политика памяти (`NgMemoryPolicy.h`)

```cpp
namespace ngmemory {

struct Policy {
    double totalMemoryMB = 0;       // доступная память GPU
    double targetUsage = 0.85;      // целевая загрузка (85%)
    double minSceneryMB = 200;      // минимум для сцены
    double maxSceneryMB = 4096;     // максимум для сцены
    double evictThreshold = 0.92;   // порог вытеснения
};

struct CacheBudget {
    double current = 0;             // текущий budget
    double target = 0;              // целевой budget
    bool withinBudget() const;
};

class PressureController {
    // Мониторинг давления на память GPU
    // Автоматическое снижение при нехватке
    // Вытеснение неиспользуемых ресурсов
};

// Определение Tier по RAM/VRAM:
enum class Tier { Normal, Constrained, Weak };
Tier detectTier();

} // namespace ngmemory
```

### 11.2. AnimatedDatabasePager

```cpp
class AnimatedDatabasePager : public vsg::Inherit<vsg::DatabasePager, ...> {
    // Новые методы:
    void updateSceneGraph(vsg::ref_ptr<vsg::FrameStamp>, vsg::CompileResult&) override;
    void configureMemoryPolicy(const ngmemory::Policy&, vsg::Device*, double configuredDistance);
    double sceneryBudget() const noexcept;
    void noteCamera(const vsg::dvec3& eye);

    // Pipeline cache для шейдеров стекла
    std::shared_ptr<ngglass::PipelineCache> _glassPipelineCache;

    // Управление памятью
    ngmemory::CacheBudget _cacheBudget;
    ngmemory::Policy _memoryPolicy{};
    ngmemory::PressureController _memoryPressure;

    // Ограничение компиляции
    std::atomic_uint _compileQueueLimit{24};

    // Счётчики ошибок
    std::atomic_uint64_t _failedReads{0}, _failedCompiles{0};
};
```

### 11.3. Безопасность пайплайнов (`NgPipelineSafety.h`)

```cpp
namespace ngpipeline {
// Безопасная компиляция пайплайнов:
// - disable_optimization для отладки
// - Graceful fallback при ошибках компиляции шейдеров
// - Кэширование скомпилированных пайплайнов
}
```

---

## 12. Новогодняя тематика (NY)

### 12.1. Обзор

Мод содержит независимую подсистему новогоднего освещения, которая управляется отдельно от погоды:

| Компонент | Файл | Описание |
|-----------|------|----------|
| Профили | `NgNyProfile.h` | Holiday-варианты моделей, алиасы variant->base |
| Гирлянды кабины | `NgNyCabGarland.h` | Режимы: steady, breath, alternating, wave, slowBlink, off |
| Хорда гирлянд | `NgNyGarlandChord.h` | Распознавание Ctrl+Shift+G |
| Клавиши гирлянд | `NgNyGarlandKeyHandler.h` | Обработчик горячих клавиш |
| Якоря | `NgNyAnchors.h` | Чтение позиций лампочек из extras holiday-модели |

### 12.2. Режимы гирлянд

```cpp
enum class GarlandMode {
    Off = 0,
    Steady = 1,        // постоянное горение
    Breath = 2,        // пульсация
    Alternating = 3,    // попеременное
    Wave = 4,           // волна
    SlowBlink = 5       // медленное мигание
};
```

### 12.3. Интеграция

Новогоднее освещение включается через меню настроек отображения (Shift+F10). Штатные сигнальные огни не затрагиваются. Для текстурных гирлянд требуется отдельный именованный декоративный узел в модели.

---

## 13. Модифицированные SDK-компоненты

### 13.1. WorldCulling (`graphics/include/graphics/WorldCulling.h`)

**Изменения:**
1. Сигнатура `add()` расширена: `radius`, `memoryEligible`
2. Добавлена структура `VisibilityStats`
3. Добавлены методы `updateWeatherVisibility()` и `visibilityStats()`
4. Добавлены WeatherTile, контейнер `weatherTiles`, поля состояния

### 13.2. TcpClient (`network/include/tcp-client.h`)

**Изменения:**
1. Новые публичные методы: `setCommandsEnabled()`, `stopReconnect()`
2. Новые приватные поля: `commands_enabled`, `reconnect_stopped`
3. Новый приватный метод: `resetReceiveState()`
4. Все send-методы проверяют `commands_enabled`
5. `slotReceive()` — полная переработка фрейминга

### 13.3. Filesystem (`filesystem/src/filesystem.cpp`)

**Изменения:**
1. Sidecar-детекция `rrs-ng-mod/bin` layout под Windows
2. Перенаправление `app_dir` на `<game>/bin`
3. Валидация наличия `simulator.exe`, `settings.xml`, `routes/`, `data/`

### 13.4. VehicleExterior (`viewer/include/VehicleExterior.h`)

**Изменения:**
1. Сигнатура `step()` — добавлен `bool localDetail`
2. Новые поля: `ngPrioritySoundSignals`, `ngPriorityOneShots`, `ngPriorityEpkMapped`
3. Новые поля culling: `ngWeakCabCulling`, `ngSeparateCabGate`
4. Новые методы: `attachVehicleModel()`, `updateWeakCabVisibility()`, `applyWeakInitialBounds()`
5. Новое поле: `ngAnimationCadence`

### 13.5. AnimatedDatabasePager (`viewer/include/AnimatedDatabasePager.h`)

**Изменения:**
1. Переопределён `updateSceneGraph()`
2. Новые методы: `configureMemoryPolicy()`, `sceneryBudget()`, `noteCamera()`
3. Новые поля: pipeline cache, memory policy, compile queue limit, error counters

### 13.6. VehiclesHandler (`viewer/include/VehiclesHandler.h`)

**Изменения:**
1. ~25 новых методов (evidence, reconnect, cab culling, NG sound)
2. Новые сигналы: `reconnectRejected`, `controlAuthorityChanged`
3. Новые поля: `ngReconnectMode`, `ngControlConfirmed`, `ngWeakCabCulling`, evidence timestamps

### 13.7. RouteViewer (`viewer/include/RouteViewer.h`)

**Изменения:**
1. ~15 новых unique_ptr для NG-компонентов
2. Новые методы: `requestLiveSubscriptions()`, `rejectReconnect()`
3. Новый enum: `ReconnectPhase` (7 состояний)
4. Новые поля: route/stations/vehicle identity, reconnect deadline, memory policy

### 13.8. TrafficLight / TrafficLightsHandler

**Изменения:**
1. TrafficLight: `beamLenses()`, `beamGeometryReady()`, `beam_lenses`
2. TrafficLightsHandler: `refreshSnapshot()`, `visibleBeams()`, `beam_grid`

### 13.9. Прочие SDK

| Компонент | Изменения |
|-----------|-----------|
| `io-controller.h` | Добавлен `discardInputForReconnect()` |
| `UpdateViewerHandler.h` | Методы cab motion и speed focus |
| `settings.h` | 11 новых полей NG |
| `MyGui.h` | ~20 новых полей состояния, метод `showWeather()` |
| `NewSkybox.h` | Параметры конструктора, `set_environment()`, `update_clouds()` |
| `Sun.h` | Поля `ngCloudDirect`, `ngCloudAmbient` |

---

## 14. Зависимости от внешних библиотек

### 14.1. Фиксированные версии (`scripts/versions.env`)

| Зависимость | Версия / Коммит | Примечание |
|-------------|-----------------|------------|
| VulkanSceneGraph | `v1.1.18` | Минимум из-за ShadowMapBiasValue |
| vsgXchange | `v1.1.15` | Нужна поддержка KTX2 |
| vsgImGui | `master-RRS` | Форк под RRS (maisvendoo/vsgImGui) |
| sol2 | `c1f95a77...` | Форк (maisvendoo/sol2) |
| KTX-Software | `983695c1...` | Master (не релиз) — нужны codec/etc1sCompressionLevel |
| SFML | `3.1.0` | Только если нет системного пакета |

### 14.2. Дополнительные зависимости NG

| Зависимость | Назначение |
|-------------|------------|
| OpenAL | Звуки погоды (NgWeatherAudio) |
| Qt 6.8.0 | SDK MinGW-w64 MSVCRT (не UCRT) |

---

## 15. Полный список файлов мода

### 15.1. Новые файлы (56 шт.)

```
viewer/include/EvidenceControlIntent.h
viewer/include/NgArcModel.h
viewer/include/NgArcRisk.h
viewer/include/NgArcTrigger.h
viewer/include/NgCabAtmosphere.h
viewer/include/NgCabVisibility.h
viewer/include/NgCloudMotion.h
viewer/include/NgDieselExhaust.h
viewer/include/NgDieselExhaustModel.h
viewer/include/NgDisplayCompatibility.h
viewer/include/NgExternalWipers.h
viewer/include/NgGlassProfiles.h
viewer/include/NgGlassRain.h
viewer/include/NgHudKeyHandler.h
viewer/include/NgHudLayout.h
viewer/include/NgLeafSources.h
viewer/include/NgMemoryPolicy.h
viewer/include/NgMirror.h
viewer/include/NgMirrorMask.h
viewer/include/NgMirrorProfiles.h
viewer/include/NgNyAnchors.h
viewer/include/NgNyCabGarland.h
viewer/include/NgNyGarlandChord.h
viewer/include/NgNyGarlandKeyHandler.h
viewer/include/NgNyProfile.h
viewer/include/NgPantoArc.h
viewer/include/NgPipelineSafety.h
viewer/include/NgPuddles.h
viewer/include/NgRainLights.h
viewer/include/NgRoofExposure.h
viewer/include/NgSandDust.h
viewer/include/NgSandDustModel.h
viewer/include/NgSeasons.h
viewer/include/NgSignalAtmosphere.h
viewer/include/NgSignalBeams.h
viewer/include/NgSignalLens.h
viewer/include/NgSignalScatterPolicy.h
viewer/include/NgSkyGlow.h
viewer/include/NgSnowOcclusion.h
viewer/include/NgSpeedPerspective.h
viewer/include/NgStockWipers.h
viewer/include/NgTepGlassHeat.h
viewer/include/NgTerrainSnow.h
viewer/include/NgTurnoutVisuals.h
viewer/include/NgVehicleInitialBounds.h
viewer/include/NgVehicleSnow.h
viewer/include/NgVisualCadence.h
viewer/include/NgWeather.h
viewer/include/NgWeatherAudio.h
viewer/include/NgWeatherAudioMix.h
viewer/include/NgWeatherClient.h
viewer/include/NgWeatherTransition.h
viewer/include/NgWeatherVisibility.h
viewer/include/NgWheelSnow.h
viewer/include/NgWind.h
viewer/include/NgWiperChord.h
viewer/include/NgWiperKeyHandler.h
viewer/include/NgWorldRain.h
viewer/include/SessionEvidence.h
viewer/src/SessionEvidence.cpp
viewer/tests/ng_arc_model_test.cpp
viewer/tests/ng_tep70_110_glass_heat_test.cpp
viewer/tests/ng_wire_icing_test.cpp
viewer/tests/wheel_cloud_test.cpp
```

### 15.2. Модифицированные файлы (39 шт.)

```
filesystem/src/filesystem.cpp
graphics/include/graphics/WorldCulling.h
graphics/src/WorldCulling.cpp
network/include/tcp-client.h
network/src/tcp-client.cpp
viewer/CMakeLists.txt
viewer/IO-controller/include/io-controller.h
viewer/IO-controller/src/io-controller.cpp
viewer/include/AnimatedDatabasePager.h
viewer/include/Logger.h
viewer/include/MyGui.h
viewer/include/NewSkybox.h
viewer/include/RouteViewer.h
viewer/include/Sun.h
viewer/include/TrafficLight.h
viewer/include/TrafficLightsHandler.h
viewer/include/TrainsListWidget.h
viewer/include/UpdateViewerHandler.h
viewer/include/VehicleExterior.h
viewer/include/VehiclesHandler.h
viewer/include/settings.h
viewer/src/AnimatedDatabasePager.cpp
viewer/src/InputRouteHandler.cpp
viewer/src/Logger.cpp
viewer/src/MouseControlHandler.cpp
viewer/src/MyGui.cpp
viewer/src/NewSkybox.cpp
viewer/src/ProcDisplayAnimation.cpp
viewer/src/RouteViewer.cpp
viewer/src/Settings.cpp
viewer/src/Sun.cpp
viewer/src/TrafficLight.cpp
viewer/src/TrafficLightsHandler.cpp
viewer/src/TrainProfileHintWidget.cpp
viewer/src/TrainsListWidget.cpp
viewer/src/UpdateViewerHandler.cpp
viewer/src/VehicleExterior.cpp
viewer/src/VehiclesHandler.cpp
```

---

## Приложение A: Диаграмма зависимостей компонентов

```
NgWeather ────────────────────────────────► NgWeatherTransition
  │                                           │
  ├──► NgWeatherVisibility ────► WorldCulling │
  ├──► NgWeatherAudio ─────────► OpenAL       │
  ├──► NgWeatherClient ───────► HTTP          │
  └──► NgWind ────────────────► NgCloudMotion │
      └──► NgSkyGlow                          │
                                              ▼
NgWorldRain ◄──── wind ──── NgWeather ────► NewSkybox
NgGlassRain ◄──── rain ───┐                  │
  │                       │                  ▼
  ├──► NgExternalWipers   │                Sun
  ├──► NgStockWipers      │
  ├──► NgGlassProfiles    │
  ├──► NgTepGlassHeat     │
  └──► NgMirror           │
      └──► NgMirrorProfiles
           └──► NgMirrorMask
NgWheelSnow ◄──── snow ───┤
NgTerrainSnow ◄───────────┘
NgVehicleSnow
NgPuddles ◄──── rain ─────► NgRainLights
NgSandDust ◄──── wind
NgSeasons ◄───────────────► NgLeafSources
NgTurnoutVisuals ◄────────► TrafficLightsHandler
NgSignalBeams ◄───────────► TrafficLight
  ├──► NgSignalLens
  ├──► NgSignalAtmosphere
  └──► NgSignalScatterPolicy
NgPantoArc ◄──────────────► NgArcRisk
  └──► NgArcModel, NgArcTrigger
NgDieselExhaust ◄─────────► NgDieselExhaustModel
NgSpeedPerspective ◄──────► UpdateViewerHandler
NgMemoryPolicy ◄──────────► AnimatedDatabasePager
SessionEvidence ◄─────────► VehiclesHandler
NgHudLayout ◄─────────────► MyGui
VehiclesHandler ◄─────────► TcpClient (reconnect)
IOController ◄────────────► TcpClient (reconnect)
RouteViewer ──── владеет всеми NG-компонентами через unique_ptr
```

## Приложение Б: Схема потока данных (frame update)

```
┌──────────┐     ┌──────────┐     ┌──────────────┐
│ TcpClient │────►│Vehicles  │────►│ VehicleExt.  │
│ (сеть)    │     │Handler   │     │ step()       │
└──────────┘     └──────────┘     └──────────────┘
                     │
                     ▼
              ┌──────────────┐     ┌──────────────┐
              │ RouteViewer  │────►│ WorldCulling │
              │ update()     │     │ weatherVis.  │
              └──────────────┘     └──────────────┘
                     │
       ┌─────────────┼──────────────┐
       ▼             ▼              ▼
┌──────────┐  ┌──────────┐  ┌──────────────┐
│ NgWorld  │  │NgGlass   │  │ NgMirror     │
│ Rain     │  │Rain      │  │ off-screen   │
└──────────┘  └──────────┘  └──────────────┘
       │             │              │
       ▼             ▼              ▼
┌──────────┐  ┌──────────┐  ┌──────────────┐
│ NgWheel  │  │NgDiesel  │  │ NgSignal     │
│ Snow     │  │Exhaust   │  │ Beams        │
└──────────┘  └──────────┘  └──────────────┘
       │             │              │
       └─────────────┼──────────────┘
                     ▼
              ┌──────────────┐
              │ AnimatedDB   │
              │ Pager        │
              │ (compile +   │
              │  memory mgmt)│
              └──────────────┘
                     │
                     ▼
              ┌──────────────┐
              │ vsg::Viewer  │
              │ (render)     │
              └──────────────┘
```

---

*Документ создан: 31.12.2026. Основан на анализе RRS-NG-Mod (коммит 55ecf7e) и RRS v1.10.0.*