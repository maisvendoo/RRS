# Сборка RRS под Linux (Docker и нативная, Убунту 26.04)

Два способа получить рабочую сборку:

 1. **В Docker-контейнере** на базе **Убунту 26.04** — контейнер даёт только
    окружение (системные пакеты), а сборка идёт тем же скриптом, что и нативно.
    Образ описан в файле [`../Dockerfile.ubuntu`](../Dockerfile.ubuntu), запуск —
    скрипт [`../scripts/build_docker.sh`](../scripts/build_docker.sh).
 2. **Нативно**, без Docker — системные пакеты ставятся в Убунту, зависимости из
    исходников собираются в локальный префикс. Скрипты
    [`../scripts/build_linux.sh`](../scripts/build_linux.sh) (только симулятор) и
    [`../scripts/build_linux_with_addons.sh`](../scripts/build_linux_with_addons.sh)
    (симулятор со всеми аддонами), подробности в разделе
    «[Сборка без Docker](#сборка-без-docker-убунту-2604-и-новее)».

  Скриптов запуска Docker два, и они отличаются только целью по умолчанию:
  [`../scripts/build_docker.sh`](../scripts/build_docker.sh) — только симулятор,
  [`../scripts/build_docker_with_addons.sh`](../scripts/build_docker_with_addons.sh)
  — симулятор со всеми аддонами.

## Что нужно (для сборки в Docker)

- Убунту (или другой Linux) с установленным и запущенным Docker;
- `git` — для получения исходников;
- доступ в интернет: `apt`, `git clone` (vsg, vsgImGui, KTX);
- примерно 5 ГБ свободного места (образ и кеш сборки) плюс место под результат:
  около 550 МБ на `dist/` без маршрутов и до 1,3 ГБ — со всеми четырьмя
  тестовыми маршрутами;
- 64-разрядная ОС (артефакты собираются под `x86_64`).

## Быстрый старт

```bash
cd <путь к репозиторию>/RRS
./scripts/build_docker.sh
```

Скрипт соберёт образ (если его ещё нет) и запустит сборку в контейнере. Каталог
проекта монтируется по тому же абсолютному пути, что и на хосте, поэтому:

- `build/`, `.deps/` и `dist/` остаются в каталоге проекта — выгружать
  артефакты из образа не нужно;
- внутри контейнера работает тот же `scripts/build_linux.sh` и те же цели
  `scripts/Makefile.linux`, что и при нативной сборке.

```
dist/
  bin/        исполняемые файлы (launcher, simulator, viewer, утилиты)
  lib/        библиотеки vsg, vsgXchange, vsgImGui, ktx
  modules/    модели подвижного состава и приборов, lua/ — модули сценариев
  plugins/    плагины
  sdk/        заголовки SDK для сторонних модулей
  cfg/, data/ конфигурация и данные (нужны для запуска)
  routes/     маршруты (копируются из каталога routes/ репозитория)
```

Маршруты (около 750 МБ на все четыре тестовых полигона) на этапе компиляции не
нужны, но в образ не копируются: цель `dist` берёт их из `routes/` репозитория и
кладёт в `dist/routes/` — уже готовыми к запуску. К размеру `dist/` прибавьте
размер скопированных маршрутов.

Полезные варианты запуска:

| Команда | Что делает |
|---|---|
| `./scripts/build_docker.sh` | все этапы: `check deps simulator dist` |
| `./scripts/build_docker.sh dist ROUTES=none` | комплект без маршрутов |
| `./scripts/build_docker.sh deps JOBS=8` | только зависимости, 8 задач сборки |
| `./scripts/build_docker_with_addons.sh` | все этапы, включая аддоны |
| `./scripts/build_docker.sh --no-build dist` | не собирать образ, сразу сборка |
| `./scripts/build_docker.sh --image my-rrs:build` | использовать другой образ |
| `./scripts/build_docker.sh --help` | справка по скрипту |
| `RRS_BASE_IMAGE=ubuntu:26.04 ./scripts/build_docker.sh` | собрать образ на другой базе |

## Ручная сборка в Docker (без скрипта)

```bash
# 1. образ-окружение (только системные пакеты, без сборки)
docker build --build-arg BASE_IMAGE=ubuntu:26.04 -t rrs-build:ubuntu -f Dockerfile.ubuntu .

# 2. сборка: проект монтируется по тому же пути, управление — общему скрипту
docker run --rm --user "$(id -u):$(id -g)" --env HOME=/tmp \
    --volume "$PWD:$PWD" --workdir "$PWD" rrs-build:ubuntu \
    ./scripts/build_linux.sh

# 3. то же самое со всеми аддонами: другой скрипт внутри контейнера
docker run --rm --user "$(id -u):$(id -g)" --env HOME=/tmp \
    --volume "$PWD:$PWD" --workdir "$PWD" rrs-build:ubuntu \
    ./scripts/build_linux_with_addons.sh
```

## Сборка без Docker (Убунту 26.04 и новее)

Системные библиотеки ставятся пакетами дистрибутива, а то, чего в репозиториях
Убунту нет — **VulkanSceneGraph, vsgXchange, vsgImGui и KTX** — собирается из
исходников в локальный префикс `.deps/install`. Все шаги описаны целями
[`../scripts/Makefile.linux`](../scripts/Makefile.linux); запускать их удобно
через обёртку [`../scripts/build_linux.sh`](../scripts/build_linux.sh). Ниже
описано, что именно делает каждая цель и как повторить это вручную.

### 1. Системные пакеты

```bash
sudo apt install build-essential ninja-build pkg-config git cmake \
    qt6-base-dev qt6-pdf-dev qt6-serialbus-dev qt6-l10n-tools qt6-tools-dev \
    libvulkan-dev vulkan-tools glslang-tools glslang-dev \
    libgl1-mesa-dev libglu1-mesa-dev \
    libopenal-dev liblua5.4-dev \
    libassimp-dev libfreetype-dev zlib1g-dev libpng-dev \
    libx11-dev libxcb1-dev libxkbcommon-x11-dev libwayland-dev \
    libxrandr-dev libxcursor-dev libxi-dev libudev-dev \
    libsfml-dev sol2-dev python3 python3-yaml
```

| Пакеты | Что дают |
|---|---|
| `build-essential`, `git`, `pkg-config` | компилятор, доступ к исходникам, поиск библиотек |
| `cmake` (≥ 3.29), `ninja-build` | сама сборка |
| `qt6-base-dev`, `qt6-tools-dev` | GUI; `qt6-tools-dev` даёт `Qt6LinguistTools` — без него не собирается лаунчер |
| `qt6-pdf-dev`, `qt6-serialbus-dev`, `qt6-l10n-tools` | просмотр PDF, шина CAN, утилиты переводов |
| `libvulkan-dev`, `vulkan-tools`, `glslang-tools`, `glslang-dev` | Vulkan, `vulkaninfo` и компиляция GLSL в SPIR-V; без glslang вьювер падает с `not compiled with GLSLang` |
| `libgl1-mesa-dev`, `libglu1-mesa-dev` | OpenGL и GLU для vsg |
| `libopenal-dev` | звук |
| `liblua5.4-dev` | сценарии на Lua (`modules/lua`) |
| `libassimp-dev`, `libfreetype-dev`, `zlib1g-dev`, `libpng-dev` | загрузка моделей, шрифты, сжатие текстур |
| `libsfml-dev`, `sol2-dev` | SFML 3.0 для симулятора, Lua-биндинги |
| `python3`, `python3-yaml` | загрузка и сборка аддонов: `scripts/addonsBuilding/addons.py` читает `addons.yml` |
| `libx11-dev`, `libxcb1-dev`, `libxkbcommon-x11-dev`, `libwayland-dev`, `libxrandr-dev`, `libxcursor-dev`, `libxi-dev`, `libudev-dev` | окна и ввод Qt |

Проверить, что всё нашлось (цель `check` сверяет инструменты, CMake-конфиги и
`pkg-config`-модули):

```bash
./scripts/build_linux.sh check
```

### 2. Сборка скриптом

Скрипты [`../scripts/build_linux.sh`](../scripts/build_linux.sh) и
[`../scripts/build_linux_with_addons.sh`](../scripts/build_linux_with_addons.sh) —
тонкие обёртки: они проверяют наличие утилиты `make` и передают ему все
параметры. Сами цели сборки описаны в
[`../scripts/Makefile.linux`](../scripts/Makefile.linux), поэтому их можно
вызывать и напрямую:

```bash
make -C . -f scripts/Makefile.linux dist JOBS=16
```

| Цель | Что делает |
|---|---|
| `all` | все этапы по порядку зависимостей (цель по умолчанию) |
| `check` | проверка инструментов и системных библиотек |
| `deps` | сборка того, чего нет в пакетах, в `.deps/install` |
| `simulator` | конфигурирование и сборка RRS в `build/` |
| `dist` | `cmake --install`, артефакты и маршруты в `dist/` |
| `addons` | загрузка и сборка аддонов в `external_addons/` |
| `dist-addons` | перенос собранных аддонов в `dist/` |
| `clean` | полная очистка (см. ниже) |
| `clean-artifacts` | очистка только `build/` и `dist/` |

```bash
./scripts/build_linux.sh                            # только симулятор: check deps simulator dist
./scripts/build_linux.sh dist                       # только симулятор и дистрибутив
./scripts/build_linux.sh simulator BUILD_TYPE=Debug # отладочная сборка
./scripts/build_linux_with_addons.sh                # всё, включая аддоны
./scripts/build_linux_with_addons.sh all JOBS=16    # все этапы, 16 задач сборки
./scripts/build_linux_with_addons.sh addons ADDONS_FLAGS=--only\ tep70
./scripts/build_linux_with_addons.sh dist-addons    # аддоны в dist/
```

Порядок шагов задаётся зависимостями целей, а не порядком в командной строке:

```
all → dist-addons → addons → dist → simulator → check + deps
```

Каждая цель выполняется один раз за запуск, поэтому `all` — полный цикл без
повторных шагов. Цели работают независимо от текущего каталога.

Что делает `deps`:

1. проверяет системные зависимости (цель `check`);
2. собирает из исходников то, чего нет в пакетах, в `.deps/install`
   (исходники — в `.deps/src`): `vsg` v1.1.18, `vsgXchange` v1.1.15,
   `vsgImGui` (ветка `master-RRS`), `KTX` (коммит `983695c105618462b8e96458b378222e99faec98`),
   а `sol2` и `SFML` — только если их системных CMake-конфигураций не нашлось.

Уже собранные зависимости повторно не собираются — по отметкам в `.deps`, так
что повторный запуск продолжает с места остановки.

Артефакты native-сборки кладутся **не** в `build/`: проект задаёт выходные пути
относительно каталога сборки (`../../bin`, `../../lib`), поэтому исполняемые
файлы, библиотеки, модули и плагины оказываются в корне репозитория —
в `bin/`, `lib/`, `modules/`, `plugins/`. Там же лежат `cfg/` и `data/`, а
маршруты — в `routes/`, так что комплект для запуска собирать не нужно.

Сам `cmake --install` кладёт только `sdk/` (CMake-пакет для сторонних модулей)
и `modules/lua/`, поэтому цель `dist` дополнительно копирует `bin/`, `lib/`,
`modules/`, `plugins/`, `cfg/`, `data/`, `fonts/`, `themes/` и библиотеки
зависимостей из `.deps/install/lib` — иначе в `dist/` не было бы ни одного
исполняемого файла. Маршруты попадают в `dist/routes/`.

Переменные задаются в командной строке make или в окружении:

| Переменная | Назначение |
|---|---|
| `BUILD_DIR`, `DIST_DIR` | каталог сборки и каталог дистрибутива |
| `BUILD_TYPE` | `Release` (по умолчанию) или `Debug` |
| `JOBS`, `GENERATOR` | число задач сборки и генератор CMake (по умолчанию Ninja) |
| `CMAKE_ARGS` | дополнительные параметры `cmake` |
| `DEPS_PREFIX`, `DEPS_SRC_DIR`, `EXTRA_PREFIX_PATH` | префикс зависимостей, исходники, дополнительный `CMAKE_PREFIX_PATH` |
| `ROUTES`, `ROUTES_SRC` | список маршрутов (`all` / `none` / имена) и их исходный каталог |
| `ADDONS_CONFIG`, `ADDONS_FLAGS`, `ADDONS_DIR`, `SDK_DIR` | конфиг аддонов, флаги `addons.py`, каталог аддонов, каталог SDK |

### 2.1 Аддоны (цели `addons` и `dist-addons`)

Аддоны — отдельные репозитории (тепловозы, вагоны, оборудование), которые
собираются как подключаемые модули RRS. Перечень, ссылки и ветки описаны в
[`../scripts/addonsBuilding/addons.yml`](../scripts/addonsBuilding/addons.yml),
загрузчик и сборщик — `../scripts/addonsBuilding/addons.py`.

```bash
./scripts/build_linux_with_addons.sh addons                            # все аддоны
./scripts/build_linux_with_addons.sh addons ADDONS_FLAGS="--only tep70 --only chs2t"
./scripts/build_linux_with_addons.sh dist-addons                       # аддоны в dist/
./scripts/build_linux_with_addons.sh                                   # симулятор, dist и аддоны
```

Как это работает:

1. репозиторий аддона загружается в `external_addons/<аддон>` (каталог в корне
   репозитория, в git не входит; путь переопределяется переменной `ADDONS_DIR`);
2. аддон собирается CMake-ом против SDK из `dist/sdk`, поэтому цель `addons`
   зависит от `dist`. Сборка идёт в `external_addons/<аддон>/build`, готовые
   модули остаются в `external_addons/<аддон>/modules/<цель>/*.so`;
3. если сборка падает, а в `addons.yml` перечислены запасные ветки
   (`branches`, например у ТЭП70 — `devel` и `devel-for-1.10.0`), загрузчик
   пробует их по порядку: ветка переключается в том же клоне, каталог сборки
   сбрасывается;
4. цель `dist-addons` переносит модули, конфигурацию и данные аддонов в
   `dist/modules/`, `dist/cfg/`, `dist/data/` — аддоны становятся частью
   дистрибутива.

Сборка не прерывается из-за одного неудачного аддона: остальные собираются, а в
конце выводится отчёт — сколько загружено, собрано и пропущено, и по каждому
пропущенному причина (последняя строка ошибки компиляции). Полный вывод —
в `external_addons/logs/addons-<дата>-<время>.log`, состояние загрузки —
в `external_addons/addons.manifest.json`. Код возврата равен 1 только если не
удалось загрузить ни одного аддона.

В `addons.yml` у аддона есть поля `name`, `url`, `branch`, `branches`,
`commit` (пусто — последний коммит ветки), `subdirectory`, `license`,
`homepage`, `clone` (глубина, подмодули, таймаут, повторы) и `build`
(`enabled` — собирать ли, `install` — переносить ли в дистрибутив).

### 2.2 Полная очистка (цель `clean`)

```bash
./scripts/build_linux.sh clean
```

Удаляет всё, что появилось в результате сборки, установки и загрузки аддонов:

| Что удаляется | Путь |
|---|---|
| Каталог сборки CMake | `build/` (или `BUILD_DIR`) |
| Исполняемые файлы | `bin/` |
| Библиотеки | `lib/` |
| Подключаемые модули | `modules/` |
| Плагины | `plugins/` |
| Каталог дистрибутива | `dist/` (или `DIST_DIR`) |
| Зависимости: исходники и сборки | `.deps/src/` |
| Зависимости: установленные | `.deps/install/` |
| Каталог зависимостей целиком | `.deps/` |
| Аддоны: исходники, сборки и кеш | `external_addons/` в корне репозитория |

`cfg/` и `data/` не трогаются: они входят в репозиторий, это исходные данные, а
не результат сборки.

Если нужно сохранить зависимости и аддоны, а удалить только результат сборки —
цель `clean-artifacts`: она убирает `build/` и `dist/`, но не `.deps/` и не
`external_addons/`:

```bash
./scripts/build_linux.sh clean-artifacts
```

Свои пути (если каталоги переопределялись при сборке):

```bash
make -f scripts/Makefile.linux clean BUILD_DIR=build-debug \
    DIST_DIR=/opt/rrs DEPS_PREFIX=/opt/rrs-deps
```

Особенности:

- `clean` ничего не собирает и не проверяет зависимости — его можно вызвать на
  сломанном дереве;
- повторный вызов безопасен: уже удалённое печатается как `[НЕТ]`;
- есть защита от удаления `/` и корня репозитория;
- после `clean` зависимости (VulkanSceneGraph, vsgXchange, vsgImGui, KTX)
  собираются заново — это 10–20 минут; если пересборка не нужна, собирайте
  зависимости отдельно: `./scripts/build_linux.sh deps`.

### 3. Ручная сборка (только cmake)

Если скрипт по каким-то причинам не подходит, те же шаги командами:

```bash
DEPS="$PWD/.deps/install"

# VulkanSceneGraph: ShaderCompiler обязателен, ShaderOptimizer выключен
git clone --depth 1 --branch v1.1.18 \
    https://github.com/vsg-dev/VulkanSceneGraph.git .deps/src/vsg
cmake -S .deps/src/vsg -B .deps/src/vsg/build -G Ninja \
      -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON \
      -DCMAKE_INSTALL_PREFIX="$DEPS" -DCMAKE_PREFIX_PATH="$DEPS" \
      -DVSG_SUPPORTS_ShaderCompiler=ON -DVSG_SUPPORTS_ShaderOptimizer=OFF \
      -DVSG_SUPPORTS_Windowing=ON
cmake --build .deps/src/vsg/build -j "$(nproc)"
cmake --install .deps/src/vsg/build

# vsgXchange
git clone --depth 1 --branch v1.1.15 \
    https://github.com/vsg-dev/vsgXchange.git .deps/src/vsgXchange
cmake -S .deps/src/vsgXchange -B .deps/src/vsgXchange/build -G Ninja \
      -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON \
      -DCMAKE_INSTALL_PREFIX="$DEPS" -DCMAKE_PREFIX_PATH="$DEPS"
cmake --build .deps/src/vsgXchange/build -j "$(nproc)"
cmake --install .deps/src/vsgXchange/build

# vsgImGui: ветка master-RRS (в vsgImGui 0.9 и стабильных тегах vsg 1.1.16
# использует поля vsg::GraphicsPipelineState, удалённые в vsg)
git clone --depth 1 --recursive --shallow-submodules --branch master-RRS \
    https://github.com/maisvendoo/vsgImGui.git .deps/src/vsgImGui
cmake -S .deps/src/vsgImGui -B .deps/src/vsgImGui/build -G Ninja \
      -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON \
      -DCMAKE_INSTALL_PREFIX="$DEPS" -DCMAKE_PREFIX_PATH="$DEPS"
cmake --build .deps/src/vsgImGui/build -j "$(nproc)"
cmake --install .deps/src/vsgImGui/build

# KTX-Software: закреплённый коммит (в релизах 4.x vsgXchange не находит
# нужные ktxTexture_* функции). --branch с SHA-1 git не принимает, поэтому
# сначала обычное клонирование, затем fetch и checkout коммита
git clone https://github.com/KhronosGroup/KTX-Software.git .deps/src/KTX-Software
git -C .deps/src/KTX-Software fetch --depth 1 origin 983695c105618462b8e96458b378222e99faec98
git -C .deps/src/KTX-Software checkout FETCH_HEAD
cmake -S .deps/src/KTX-Software -B .deps/src/KTX-Software/build -G Ninja \
      -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON \
      -DCMAKE_INSTALL_PREFIX="$DEPS" -DCMAKE_PREFIX_PATH="$DEPS" \
      -DKTX_FEATURE_TESTS=OFF -DKTX_FEATURE_TOOLS=OFF -DKTX_FEATURE_DOC=OFF \
      -DKTX_FEATURE_JNI=OFF -DKTX_FEATURE_PY=OFF \
      -DKTX_FEATURE_VK_UPLOAD=ON -DKTX_FEATURE_GL_UPLOAD=OFF
cmake --build .deps/src/KTX-Software/build -j "$(nproc)"
cmake --install .deps/src/KTX-Software/build

# сам RRS
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH="$PWD/.deps/install" \
      -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
      -DCLIENT_BUILD=ON -DBUILD_TESTING=OFF
cmake --build build -j "$(nproc)"
```

### 4. Запуск после нативной сборки

```bash
cd bin
./launcher
```

- запускать нужно из `bin/` в корне репозитория: корень комплекта приложения
  вычисляют как каталог на уровень выше рабочего (см. «Запуск собранного»);
- маршруты берутся из `routes/` в корне репозитория;
- шрифты и темы оформления берутся из `fonts/` и `themes/` корня комплекта: при
  запуске из `dist/bin` эти каталоги должны лежать в `dist/` (цель `dist` копирует
  их), иначе вьювер пишет `Could not load font file!` и падает;
- нужен Vulkan-драйвер. Для проверки без видеокарты:
  `sudo apt install mesa-vulkan-drivers` и `LIBGL_ALWAYS_SOFTWARE=1`;
- симулятор запускается так же: `./simulator --route=<имя маршрута> --scenario=hello_scenario`
  (имя маршрута — имя каталога в `routes/`, сценарий — имя каталога в `scenarios/`).

### 5. Чем Docker-сборка отличается от нативной

Отличие ровно одно: **тонкий запускающий скрипт**. Всё остальное — общий код.

| | Нативная сборка | Docker-сборка |
|---|---|---|
| Скрипт сборки | `scripts/build_linux.sh` | тот же `scripts/build_linux.sh` |
| Цели и флаги | `scripts/Makefile.linux` | тот же `scripts/Makefile.linux` |
| Зависимости | `.deps/install` | тот же `.deps/install` (тот же каталог) |
| Результат | `build/`, `dist/` | те же `build/`, `dist/` |
| Окружение | система хоста | образ `Dockerfile.ubuntu` |

Что именно делает `scripts/build_docker.sh`:

1. собирает образ, если его нет (образ = только `apt`-пакеты);
2. запускает контейнер с `--user $(id -u):$(id -g)`, `HOME=/tmp` и томом
   `${ROOT_DIR}:${ROOT_DIR}` — путь внутри контейнера совпадает с путём на хосте,
   поэтому кеш CMake действителен и файлы принадлежат владельцу каталога;
3. вызывает `./scripts/build_linux.sh` с теми же аргументами.

Практические следствия:

- сборку можно прервать и продолжить как нативно: `make` и `ninja` видят
  результаты предыдущего шага;
- `make clean` в контейнере и на хосте делает одно и то же, потому что это одна
  и та же цель;
- версии зависимостей задаются только в `scripts/versions.env` — образ их не
  дублирует, пересобирать его при смене версий не нужно;
- сеть в контейнере повторяет настройки хоста (переменные `*_proxy` передаются
  внутрь), поэтому `git clone` аддонов ведёт себя так же.

## Что происходит при сборке в Docker

1. **Образ** — только системные пакеты Убунту: CMake, Ninja, Qt 6, Vulkan,
   glslang, OpenAL, Lua 5.4, assimp, FreeType, SFML 3.0, sol2, X11/xcb, curl.
   Никакой компиляции в образе нет, поэтому он собирается один раз и быстро.
2. **Контейнер** — монтирует каталог проекта и запускает `scripts/build_linux.sh`.
   Дальше всё идёт как при нативной сборке: цель `deps` собирает из исходников
   `vsg` v1.1.18, `vsgXchange` v1.1.15, `vsgImGui` (ветка `master-RRS`) и
   `KTX-Software` (конкретный коммит `main`, см. ниже) в `.deps/install`, затем
   `check`, `simulator`, `dist`, `addons`, `dist-addons`.
3. **Результат** — в `build/` и `dist/` каталога проекта. Ничего не копируется
   ни в образ, ни обратно, поэтому «выгрузка артефактов» не нужна.

Если меняется список пакетов в `Dockerfile.ubuntu`, образ нужно пересобрать
(шаг 1) или запустить `./scripts/build_docker.sh` без `--no-build`.

## Особенности этой сборки

- **`glslang`** ставится пакетом `glslang-dev` (в Убунту 26.04 он так называется,
  пакета `libglslang-dev` больше нет). Без него VulkanSceneGraph молча выключает
  ShaderCompiler, и вьювер падает с `not compiled with GLSLang`.
- **vsg ShaderCompiler** собирается включённым (`-DVSG_SUPPORTS_ShaderCompiler=ON`),
  ShaderOptimizer — выключенным (нет `SPIRV-Tools-opt`).
- **KTX-Software** собирается из конкретного коммита `main`: в релизах 4.x нет
  поля `ktxBasisParams::codec`, которое использует код RRS.
- **`SFML 3.0`, `sol2 3.5`, `Qt 6.10`** берутся из репозиториев Убунту 26.04,
  из исходников не собираются.

## Запуск собранного

Приложения RRS вычисляют корень комплекта от **текущего рабочего каталога**
(корень = каталог на уровень выше рабочего), а не от пути к исполняемому файлу.
Поэтому запускать нужно из каталога `bin/`:

```bash
cd dist/bin
./launcher
```

- `cfg/`, `data/`, `routes/`, `modules/`, `plugins/`, `lib/` должны лежать на
  уровень выше `bin/`, то есть в `dist/`;
- если запустить `./dist/bin/launcher` из корня комплекта, лаунчер откроется, но
  список маршрутов будет пустым — маршруты он ищет в каталоге на уровень выше
  рабочего;
- нужен X11 (или Wayland) и Vulkan-драйвер; для проверки без видеокарты —
  `LIBGL_ALWAYS_SOFTWARE=1` и `QT_QPA_PLATFORM=xcb` (Mesa/lavapipe);
- маршруты лежат в `dist/routes/` — их копирует туда цель `dist`
  (см. переменную `ROUTES`); лаунчер просматривает только вложенные каталоги, а название
  маршрута берёт из `description.xml` (тег `Route/Title`).

Какие пакеты нужны в системе для такого запуска — в разделе «Что установить в
систему для запуска Docker-сборки» ниже.

## Что установить в систему для запуска Docker-сборки

В `dist/` лежат только артефакты сборки: бинарники, библиотеки RRS (`lib/`),
плагины (`plugins/`), модули аддонов (`modules/<аддон>/`) и данные (`cfg/`,
`data/`, `routes/`). Системных библиотек там нет, поэтому на машине, где вы будете запускать собранное, нужен минимальный набор
пакетов. Для Убунту 26.04 он такой:

```bash
sudo apt install libqt6core6t64 libqt6gui6 libqt6widgets6 libqt6network6 \
    libqt6xml6 qt6-qpa-plugins libqt6serialbus6 libqt6pdf6 \
    libvulkan1 mesa-vulkan-drivers \
    liblua5.4-0 libfreetype6 libassimp6 libopenal1 \
    libsfml-system3.0 libsfml-window3.0 \
    fontconfig fonts-dejavu-core
```

| Пакеты | Что дают |
|---|---|
| `libqt6core6t64`, `libqt6gui6`, `libqt6widgets6`, `libqt6network6`, `libqt6xml6` | Qt6: ядро, GUI, виджеты, сеть, XML |
| `qt6-qpa-plugins` | плагин платформы xcb и его зависимости (`libxcb-cursor0`, `libxkbcommon-x11-0` и т. д.) |
| `libqt6serialbus6`, `libqt6pdf6` | шина CAN, просмотр PDF |
| `libvulkan1`, `mesa-vulkan-drivers` | загрузчик Vulkan и программный драйвер lavapipe |
| `liblua5.4-0` | сценарии на Lua |
| `libfreetype6`, `libassimp6`, `libopenal1` | шрифты, модели, звук |
| `libsfml-system3.0`, `libsfml-window3.0` | SFML 3.0 для симулятора |
| `fontconfig`, `fonts-dejavu-core` | поиск шрифтов и сами шрифты |

- `-dev`-пакеты не нужны — они требуются только для сборки (см. «Системные пакеты»);
- система должна быть **Убунту 26.04 или новее**: артефакты собраны на 26.04
  (glibc 2.42), на 24.04 и старше они не запустятся — используйте контейнер
  `ubuntu:26.04` с примонтированным `dist/`;
- `LD_LIBRARY_PATH` при запуске задавать не нужно: у бинарников прописан RPATH
  на `../lib`;
- без видеокарты `mesa-vulkan-drivers` даёт программный Vulkan (lavapipe), а без
  дисплея помогает `xvfb` вместе с `QT_QPA_PLATFORM=xcb` и `LIBGL_ALWAYS_SOFTWARE=1`.

Проверить, что на машине есть всё нужное (выводятся только ненайденные библиотеки;
`modules/` указан в `LD_LIBRARY_PATH` потому, что `ldd` не смотрит в каталог самого
файла):

```bash
cd dist
for f in bin/* lib/*.so* modules/*.so modules/*/*.so plugins/*.so; do
    LD_LIBRARY_PATH="$PWD/lib:$PWD/modules:$PWD/modules/*" ldd "$f" 2>/dev/null
done | awk '/not found/{print $1}' | sort -u
```

Пустой вывод — всё найдено. Если что-то вывелось, пакет подбирается по имени
библиотеки: `libQt6SerialBus.so.6` → `libqt6serialbus6`, `libQt6Pdf.so.6` →
`libqt6pdf6`, `libsfml-system.so.3.0` → `libsfml-system3.0`,
`libsfml-window.so.3.0` → `libsfml-window3.0`, `liblua5.4.so.0` →
`liblua5.4-0`.

Проверено: в чистом контейнере `ubuntu:26.04` только с этими пакетами (без
компилятора и `-dev`-пакетов) проверка выше не находит пропущенных библиотек,
`simulator` работает, `launcher` рисует интерфейс.

## Если что-то не работает

| Симптом | Причина / решение |
|---|---|
| `not compiled with GLSLang` при запуске вьювера | VulkanSceneGraph собран без компилятора шейдеров. Нативная сборка: не установлен `glslang-dev` — поставьте пакет и пересоберите зависимости (`./scripts/build_linux.sh deps`). Docker-образ: пересоберите образ (запустите `./scripts/build_docker.sh` без `--no-build`) |
| `imgui-error ... Could not load font file!` | в каталоге установки нет `fonts/` (и `themes/`). Цель `dist` копирует их; при ручной сборке скопируйте `fonts/` и `themes/` рядом с `bin/` |
| `zsh: segmentation fault (core dumped) ./viewer` | следствие предыдущих двух пунктов (нет шейдеров и/или шрифта): сначала устраните `not compiled with GLSLang` и `Could not load font file!`, затем запускайте вьювер снова |
| Двоичные файлы не запускаются на хосте | артефакты собраны в более новой системе, чем хост (версия glibc); соберите на целевой системе или в контейнере той же версии |
| `error while loading shared libraries: libQt6*.so.6` | в системе нет пакетов Qt6 — см. «Что установить в систему для запуска Docker-сборки» |
| `Could not load the Qt platform plugin "xcb"` | не установлен `qt6-qpa-plugins` |
| `vsg::Instance::create(...) failed to create VkInstance` | нет Vulkan-драйвера: `sudo apt install mesa-vulkan-drivers` |
| `Не найден .../Dockerfile.ubuntu` | файл образа переименован или отсутствует; путь можно задать через `RRS_DOCKERFILE` |
| `Образ ... не найден` при `--no-build` | сначала соберите образ: `./scripts/build_docker.sh` (без `--no-build`) |
| Список маршрутов в лаунчере пуст | лаунчер запущен не из `bin/`; корень комплекта вычисляется от рабочего каталога, см. «Запуск собранного» |
| В `dist/routes/` нет маршрутов | каталог `routes/` пуст или не загружен, либо задан `ROUTES=none`; список задаётся переменными `ROUTES` и `ROUTES_SRC` |
| `Could not find a package configuration file ... Qt6LinguistTools` (нативная сборка) | не установлен `qt6-tools-dev` — без него не собирается лаунчер |
| `Compatibility with CMake < 3.5 has been removed` (нативная сборка) | старые конфигурации зависимостей; добавьте `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` (цель `simulator` добавляет его сама) |
| `Could not find vsg / vsgXchange / vsgImGui / KTX` (нативная сборка) | зависимости не собраны: `./scripts/build_linux.sh deps` |
| `module 'triggers_fabric' not found` (нативная сборка) | в сборочном дереве нет `modules/lua` — пересоберите RRS: `cmake --build build --target rrs_lua` |
| Аддон не появился в `dist/modules/` | аддон не загрузился или не собрался: запустите `./scripts/build_linux_with_addons.sh addons` и посмотрите отчёт в конце вывода; подробности — в `external_addons/logs/` |
| Сообщения `proxychains ... DLL init` | посторонний шум перехватчика в окружении, к сборке не относится |

## Смежные документы

- [BUILD_MACOS.md](BUILD_MACOS.md) — сборка на macOS;
- [Руководство разработчика.pdf](Руководство%20разработчика.pdf) — сборка на Windows;
- [README](../README.md) — список зависимостей и общие сведения;
- [addons.yml](../scripts/addonsBuilding/addons.yml) — перечень аддонов, их репозитории и ветки;
- [Makefile.linux](../scripts/Makefile.linux) — цели сборки, переменные и порядок шагов.
