#!/usr/bin/env bash
# =============================================================================
#  build_linux_with_addons.sh — сборка симулятора RRS со всеми аддонами.
#
#  Обёртка над scripts/Makefile.linux: подключает scripts/make/common.sh
#  (поиск корня проекта, проверка make, загрузка scripts/versions.env) и
#  передаёт цели make. Описание целей — в scripts/Makefile.linux.
#
#  Без аргументов собираются все этапы симулятора и аддонов:
#    check -> deps -> simulator -> dist -> addons -> dist-addons
#  Аддоны загружаются по scripts/addonsBuilding/addons.yml, собираются против
#  SDK из dist/sdk, собранные переносятся в dist/ (modules, cfg, data).
#  Аддоны, которые не собрались, пропускаются с отчётом — остальные продолжают
#  собираться; полный список и причины видны в логе addons-<дата>.log.
#
#  Установка зависимостей (build-essential, cmake, ninja, qt6-*, libvulkan-dev,
#  glslang-dev, libopenal-dev, liblua5.4-dev, libassimp-dev, libfreetype-dev,
#  zlib1g-dev, libpng-dev, libx11-dev, libxcb1-dev, libxkbcommon-x11-dev,
#  libwayland-dev, libxrandr-dev, libxcursor-dev, libxi-dev, libudev-dev,
#  pkg-config, python3, python3-yaml, libsfml-dev, sol2-dev, squashfs-tools)
#  — в документации:
#    docs/HOWTOBUILD_Linux.md
#
# Использование (те же цели и переменные, что у make):
#   ./scripts/build_linux_with_addons.sh                  # всё, включая аддоны
#   ./scripts/build_linux_with_addons.sh addons           # только аддоны
#   ./scripts/build_linux_with_addons.sh addons ADDONS_FLAGS=--only\ tep70
#   ./scripts/build_linux_with_addons.sh dist-addons      # аддоны в dist/
#   ./scripts/build_linux_with_addons.sh clean-artifacts  # очистка build и dist
#   ./scripts/build_linux_with_addons.sh clean            # полная очистка
#   ./scripts/build_linux_with_addons.sh --help           # эта справка
#
# Список целей и переменных — в комментарии в начале scripts/Makefile.linux.
#
# Кодировка: UTF-8. Комментарии — на русском.
# =============================================================================

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# shellcheck source=scripts/make/common.sh
. "${SCRIPT_DIR}/make/common.sh"

usage() {
    sed -n '/^# Использование/,/^# Список целей/p' "${BASH_SOURCE[0]}" \
        | sed '$d' | sed -e 's/^# \{0,1\}//' -e 's/^#$//'
}

rrs_setup

# --- Разбор аргументов -----------------------------------------------------
# Без аргументов — полная сборка симулятора и аддонов. С аргументами — всё, что
# передали, уходит make (цели и переменные вида ИМЯ=ЗНАЧЕНИЕ).
case "${1:-}" in
    "")
        set -- check deps simulator dist addons dist-addons
        ;;
    -h|--help)
        usage
        exit 0
        ;;
    -*)
        echo "Ошибка: неизвестный параметр «$1»." >&2
        usage >&2
        exit 2
        ;;
esac

# Аддоны собираются только этим скриптом; «чистая» сборка симулятора —
# ./scripts/build_linux.sh.
rrs_make "$@"