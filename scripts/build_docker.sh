#!/usr/bin/env bash
# =============================================================================
#  build_docker.sh — тонкий запуск сборки RRS в Docker.
#
#  Образ (Dockerfile.ubuntu) содержит только окружение: системные пакеты и
#  инструменты. Сборки внутри образа нет.
#
#  Скрипт делает две вещи:
#    1. собирает образ, если его ещё нет;
#    2. запускает контейнер, монтируя каталог проекта по тому же абсолютному
#       пути, что и на хосте, и передаёт управление общему скрипту
#       scripts/build_linux.sh — с теми же целями и переменными.
#
#  Поэтому Docker- и нативная сборка идут по одному коду:
#  scripts/build_linux.sh -> scripts/Makefile.linux. Результат одинаковый,
#  включая build/, .deps/ и dist/ — они лежат в каталоге проекта и видны на хосте.
#
# Использование (те же цели и переменные, что у make):
#   ./scripts/build_docker.sh                    # check deps simulator dist
#   ./scripts/build_docker.sh dist ROUTES=none   # комплект без маршрутов
#   ./scripts/build_docker.sh deps JOBS=8        # только зависимости, 8 задач
#   ./scripts/build_docker.sh addons             # аддоны (как нативно)
#   ./scripts/build_docker.sh --no-build dist    # не собирать образ, сразу сборка
#   ./scripts/build_docker.sh --image my-rrs:build dist
#   ./scripts/build_docker.sh --help
#
# Переменные окружения:
#   RRS_DOCKER_IMAGE  имя образа (по умолчанию rrs-build:ubuntu);
#   RRS_BASE_IMAGE    базовый образ (по умолчанию ubuntu:26.04);
#   RRS_DOCKERFILE    путь к Dockerfile (по умолчанию Dockerfile.ubuntu);
#   RRS_DOCKER_BIN    команда docker (по умолчанию docker);
#   RRS_DOCKER_ENTRY  скрипт сборки внутри контейнера
#                     (по умолчанию build_linux.sh, для аддонов —
#                     build_linux_with_addons.sh).
#
# =============================================================================

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

IMAGE="${RRS_DOCKER_IMAGE:-rrs-build:ubuntu}"
BASE_IMAGE="${RRS_BASE_IMAGE:-ubuntu:26.04}"
DOCKERFILE="${RRS_DOCKERFILE:-${ROOT_DIR}/Dockerfile.ubuntu}"
DOCKER_BIN="${RRS_DOCKER_BIN:-docker}"
BUILD_IMAGE=1

usage() {
    sed -n '/^# Использование/,/^# Кодировка/p' "${BASH_SOURCE[0]}" \
        | sed '$d' \
        | sed -e 's/^# \{0,1\}//' -e 's/^#$//'
}

# Параметры образа забираются себе, всё остальное уходит make как есть.
MAKE_ARGS=()
while [ $# -gt 0 ]; do
    case "$1" in
        -h | --help)
            usage
            exit 0
            ;;
        -i | --image)
            IMAGE="$2"
            shift 2
            ;;
        --no-build)
            BUILD_IMAGE=0
            shift
            ;;
        --)
            shift
            MAKE_ARGS+=("$@")
            break
            ;;
        *)
            MAKE_ARGS+=("$1")
            shift
            ;;
    esac
done

if ! command -v "${DOCKER_BIN}" >/dev/null 2>&1; then
    echo "ОШИБКА: не найдена команда «${DOCKER_BIN}»." >&2
    echo "Установите Docker: https://docs.docker.com/engine/install/" >&2
    exit 127
fi

image_exists() {
    "${DOCKER_BIN}" image inspect "${IMAGE}" >/dev/null 2>&1
}

if [ "${BUILD_IMAGE}" -eq 0 ] && ! image_exists; then
    echo "ОШИБКА: образ «${IMAGE}» не найден." >&2
    echo "Уберите --no-build или соберите образ вручную:" >&2
    echo "  ${DOCKER_BIN} build --build-arg BASE_IMAGE=${BASE_IMAGE} -t ${IMAGE} -f ${DOCKERFILE} ${ROOT_DIR}" >&2
    exit 1
fi

if [ "${BUILD_IMAGE}" -eq 1 ] && ! image_exists; then
    echo "==> Сборка образа ${IMAGE} (база ${BASE_IMAGE})"
    "${DOCKER_BIN}" build \
        --build-arg "BASE_IMAGE=${BASE_IMAGE}" \
        --tag "${IMAGE}" \
        --file "${DOCKERFILE}" \
        "${ROOT_DIR}"
fi

# Тот же скрипт, что и при нативной сборке: addons/dist-addons уходят
# в build_linux_with_addons.sh, всё остальное — в build_linux.sh.
# RRS_DOCKER_ENTRY задаёт скрипт явно (так делает build_docker_with_addons.sh).
ENTRY="${RRS_DOCKER_ENTRY:-./scripts/build_linux.sh}"
if [ -z "${RRS_DOCKER_ENTRY:-}" ]; then
    for arg in ${MAKE_ARGS[@]+"${MAKE_ARGS[@]}"}; do
        case "${arg}" in
            addons | dist-addons)
                ENTRY="./scripts/build_linux_with_addons.sh"
                break
                ;;
        esac
    done
fi

# Прокси и адресные настройки берутся с хоста, чтобы сеть в контейнере
# вела себя так же, как при нативной сборке.
DOCKER_ENV=(--env "HOME=/tmp")
for name in http_proxy https_proxy ftp_proxy no_proxy \
    HTTP_PROXY HTTPS_PROXY FTP_PROXY NO_PROXY; do
    if [ -n "${!name:-}" ]; then
        DOCKER_ENV+=("--env" "${name}=${!name}")
    fi
done

echo "==> Сборка в контейнере ${IMAGE}"
echo "    каталог проекта: ${ROOT_DIR} (тот же путь внутри контейнера)"
echo "    скрипт сборки внутри контейнера: ${ENTRY}"

# --user  — файлы принадлежат владельцу каталога, а не root;
# HOME=/tmp — у пользователя нет записи в /etc/passwd, а git и cmake пишут в HOME;
# том монтируется по абсолютному пути хоста, поэтому кеши CMake остаются
# действительными и build/, .deps/, dist/ остаются в каталоге проекта.
exec "${DOCKER_BIN}" run --rm \
    --user "$(id -u):$(id -g)" \
    "${DOCKER_ENV[@]}" \
    --volume "${ROOT_DIR}:${ROOT_DIR}" \
    --workdir "${ROOT_DIR}" \
    "${IMAGE}" \
    "${ENTRY}" ${MAKE_ARGS[@]+"${MAKE_ARGS[@]}"}
