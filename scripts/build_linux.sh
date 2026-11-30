#!/usr/bin/env bash
# =============================================================================
#  build_linux.sh — сборка только симулятора RRS (без аддонов).
#
#  Обёртка над scripts/Makefile.linux: подключает scripts/make/common.sh
#  (поиск корня проекта, проверка make, загрузка scripts/versions.env) и
#  передаёт цели make. Описание целей — в scripts/Makefile.linux.
#
#  Без аргументов собираются все этапы самого симулятора:
#    check -> deps -> simulator -> dist
#  Аддоны в этот набор не входят: их загрузка и сборка — отдельный скрипт
#  scripts/build_linux_with_addons.sh.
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
#   ./scripts/build_linux.sh                    # check deps simulator dist
#   ./scripts/build_linux.sh simulator          # сборка симулятора
#   ./scripts/build_linux.sh simulator BUILD_TYPE=Debug
#   ./scripts/build_linux.sh dist               # сборка и дистрибутив в dist/
#   ./scripts/build_linux.sh dist DIST_DIR=/tmp/rrs-dist
#   ./scripts/build_linux.sh clean-artifacts    # очистка build и dist
#   ./scripts/build_linux.sh clean              # полная очистка
#   ./scripts/build_linux.sh --help             # эта справка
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
# Без аргументов — полная сборка симулятора. С аргументами — всё, что передали,
# уходит make (цели и переменные вида ИМЯ=ЗНАЧЕНИЕ).
case "${1:-}" in
    "")
        set -- check deps simulator dist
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

# Аддоны собирает отдельный скрипт: здесь цель «addons» не поддерживается,
# чтобы «чистая» сборка симулятора не тянула за собой чужие репозитории.
for arg in "$@"; do
    case "${arg}" in
        addons|dist-addons)
            echo "Ошибка: цель «${arg}» не поддерживается скриптом build_linux.sh." >&2
            echo "Для сборки аддонов используйте: ./scripts/build_linux_with_addons.sh ${arg}" >&2
            exit 2
            ;;
    esac
done

rrs_make "$@"