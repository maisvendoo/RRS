#!/usr/bin/env bash
# =============================================================================
#  common.sh — общий код обёрток сборки RRS под Linux.
#
#  Файл не запускается отдельно: он подключается из
#    scripts/build_linux.sh              — сборка только симулятора;
#    scripts/build_linux_with_addons.sh  — сборка симулятора со всеми аддонами.
#
#  Здесь собрано то, что у обеих обёрток одинаково: поиск корня проекта,
#  проверка утилиты make, загрузка scripts/versions.env (централизованное
#  хранение версий и репозиториев зависимостей) и передача параметров make.
#  Сами цели сборки описаны в scripts/Makefile.linux.
#
#  Кодировка: UTF-8. Комментарии — на русском.
# =============================================================================

# rrs_setup — подготовить окружение обёртки.
#
# Ожидается, что вызывающий скрипт уже задал SCRIPT_DIR (каталог scripts/).
# Результат: ROOT_DIR, MAKEFILE, VERSIONS_FILE, загруженные версии зависимостей
# (VSG_VERSION, VSGXCHANGE_VERSION, ...) и проверка наличия make.
rrs_setup() {
    ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
    MAKEFILE="${SCRIPT_DIR}/Makefile.linux"
    VERSIONS_FILE="${SCRIPT_DIR}/versions.env"

    if [ ! -f "${VERSIONS_FILE}" ]; then
        echo "Ошибка: не найден файл версий зависимостей ${VERSIONS_FILE}." >&2
        return 1
    fi

    # Версии и репозитории зависимостей задаются в одном месте; значения из
    # окружения имеют приоритет (в versions.env они через «${VAR:-значение}»).
    # shellcheck source=scripts/versions.env
    . "${VERSIONS_FILE}"
    export VSG_REPO VSG_VERSION VSGXCHANGE_REPO VSGXCHANGE_VERSION \
        VSGIMGUI_REPO VSGIMGUI_VERSION SOL2_REPO SOL2_VERSION \
        KTX_REPO KTX_VERSION SFML_REPO SFML_VERSION

    if ! command -v make >/dev/null 2>&1; then
        echo "Ошибка: не найдена утилита make." >&2
        echo "Установите её пакетом дистрибутива: sudo apt install build-essential make" >&2
        return 127
    fi

    return 0
}

# rrs_make [АРГУМЕНТЫ...] — передать все аргументы make без изменений.
# -C ROOT_DIR: цели работают независимо от текущего каталога.
rrs_make() {
    exec make --no-print-directory -C "${ROOT_DIR}" -f "${MAKEFILE}" "$@"
}