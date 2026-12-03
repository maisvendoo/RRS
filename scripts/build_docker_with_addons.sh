#!/usr/bin/env bash
# =============================================================================
#  build_docker_with_addons.sh — сборка симулятора RRS со всеми аддонами в Docker.
#
#  Тонкая обёртка: готовит образ (scripts/build_docker.sh) и передаёт управление
#  тому же скрипту, что и при нативной сборке — scripts/build_linux_with_addons.sh
#  внутри контейнера. Логика сборки, цели и переменные — общие с нативной сборкой,
#  отличается только запуск: контейнер с примонтированным каталогом проекта.
#
#  Без аргументов собираются все этапы симулятора и аддонов:
#    check -> deps -> simulator -> dist -> addons -> dist-addons
#  Аддоны загружаются по scripts/addonsBuilding/addons.yml, собираются против
#  SDK из dist/sdk, собранные переносятся в dist/ (modules, cfg, data).
#
# Использование (те же цели и переменные, что у make):
#   ./scripts/build_docker_with_addons.sh                  # всё, включая аддоны
#   ./scripts/build_docker_with_addons.sh addons           # только аддоны
#   ./scripts/build_docker_with_addons.sh addons ADDONS_FLAGS=--only\ tep70
#   ./scripts/build_docker_with_addons.sh dist-addons      # аддоны в dist/
#   ./scripts/build_docker_with_addons.sh clean-artifacts  # очистка build и dist
#   ./scripts/build_docker_with_addons.sh --no-build dist  # не собирать образ
#   ./scripts/build_docker_with_addons.sh --help           # эта справка
#
# Список целей и переменных — в комментарии в начале scripts/Makefile.linux.
#
# Кодировка: UTF-8. Комментарии — на русском.
# =============================================================================

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

usage() {
    sed -n '/^# Использование/,/^# Кодировка/p' "${BASH_SOURCE[0]}" \
        | sed '$d' \
        | sed -e 's/^# \{0,1\}//' -e 's/^#$//'
}

case "${1:-}" in
    -h | --help)
        usage
        exit 0
        ;;
esac

# Внутри контейнера запускается тот же скрипт, что и при нативной сборке.
export RRS_DOCKER_ENTRY="./scripts/build_linux_with_addons.sh"

exec "${SCRIPT_DIR}/build_docker.sh" "$@"