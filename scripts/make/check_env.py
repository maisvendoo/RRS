#!/usr/bin/env python3
"""Проверка инструментов и библиотек перед сборкой.

Раньше этот блок жил в рецепте цели check (Makefile.linux) и представлял
собой десятки строк shell с функциями и heredoc. При .ONESHELL такой код
трудно читать и отлаживать, поэтому проверка вынесена в отдельный скрипт.

Скрипт ничего не устанавливает: он только сообщает, чего не хватает, и
возвращает код 1, если без отсутствующих пакетов сборка невозможна.
"""

from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path

# Команды, без которых сборка не начинается.
REQUIRED_COMMANDS = ("cmake", "ninja", "g++", "git", "pkg-config")

# Каталоги, в которых cmake ищет <Пакет>Config.cmake.
CONFIG_DIRS = (
    "lib/cmake",
    "lib64/cmake",
    "share/cmake",
    "/usr/local/lib/cmake",
    "/usr/lib/cmake",
    "/usr/share/cmake",
    "/usr/lib/x86_64-linux-gnu/cmake",
)

# Пакеты pkg-config: (имя, подпись для вывода).
PKG_CONFIG_PACKAGES = (
    ("openal", "OpenAL (libopenal-dev)"),
    ("assimp", "assimp (libassimp-dev)"),
    ("freetype2", "freetype (libfreetype-dev)"),
    ("lua5.4", "Lua 5.4 (liblua5.4-dev)"),
    ("vulkan", "Vulkan (libvulkan-dev)"),
)

# Конфигурации, которые можно собрать целью deps: их отсутствие не фатально.
OPTIONAL_CONFIGS = (
    ("vsg/vsgConfig.cmake", "VulkanSceneGraph"),
    ("vsgXchange/vsgXchangeConfig.cmake", "vsgXchange"),
    ("vsgImGui/vsgImGuiConfig.cmake", "vsgImGui"),
    ("sol2/sol2-config.cmake", "sol2"),
    ("ktx/KtxConfig.cmake", "KTX"),
)

HINT = """Установите их пакетами дистрибутива, например для Убунту/Debian:
  sudo apt install build-essential ninja-build pkg-config git cmake \\
      qt6-base-dev qt6-pdf-dev qt6-serialbus-dev qt6-l10n-tools qt6-tools-dev \\
      libvulkan-dev glslang-dev libopenal-dev liblua5.4-dev \\
      libassimp-dev libfreetype-dev zlib1g-dev libpng-dev \\
      libx11-dev libxcb1-dev libxkbcommon-x11-dev libwayland-dev \\
      libxrandr-dev libxcursor-dev libxi-dev libudev-dev \\
      libsfml-dev sol2-dev
VulkanSceneGraph, vsgXchange, vsgImGui и KTX в репозиториях Убунту нет —
цель deps собирает их из исходников."""


def version_tuple(text: str) -> tuple[int, ...]:
    """Разбирает строку версии в кортеж чисел для сравнения."""
    parts = re.findall(r"\d+", text)
    return tuple(int(part) for part in parts)


def cmake_version(cmake: str) -> str:
    """Возвращает версию cmake или пустую строку, если её не удалось узнать."""
    try:
        output = subprocess.run(
            [cmake, "--version"], capture_output=True, text=True, check=True
        ).stdout
    except (OSError, subprocess.CalledProcessError):
        return ""
    first = output.splitlines()[0] if output.splitlines() else ""
    match = re.search(r"version\s+(\S+)", first)
    return match.group(1) if match else ""


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--deps-prefix", required=True, help="префикс собранных зависимостей")
    parser.add_argument("--cmake-min", default="3.29", help="минимальная версия cmake")
    parser.add_argument("--sfml-version", default="", help="версия SFML из scripts/versions.env")
    args = parser.parse_args()

    deps_prefix = Path(args.deps_prefix)
    missing = 0

    print(f"==> Проверка инструментов и библиотек (префикс зависимостей: {deps_prefix})")

    for cmd in REQUIRED_COMMANDS:
        path = shutil.which(cmd)
        if path:
            print(f"  [  OK  ] {cmd}: {path}")
        else:
            print(f"  [НЕТ   ] {cmd}")
            missing = 1

    cmake_path = shutil.which("cmake")
    if cmake_path:
        version = cmake_version(cmake_path)
        if version and version_tuple(version) >= version_tuple(args.cmake_min):
            print(f"  [  OK  ] cmake {version} (>= {args.cmake_min})")
        else:
            print(f"  [ВЕРСИЯ] cmake {version or 'неизвестна'}, требуется >= {args.cmake_min}")
            missing = 1

    def have_config(name: str) -> bool:
        return any((deps_prefix / directory / name).is_file() for directory in CONFIG_DIRS)

    def have_pkg_config(name: str) -> bool:
        if not shutil.which("pkg-config"):
            return False
        return subprocess.run(
            ["pkg-config", "--exists", name],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        ).returncode == 0

    if have_config("Qt6/Qt6Config.cmake"):
        print("  [  OK  ] Qt6")
        if not have_config("Qt6LinguistTools/Qt6LinguistToolsConfig.cmake"):
            print("  [НЕТ   ] Qt6LinguistTools (пакет qt6-tools-dev)")
            missing = 1
    else:
        print("  [НЕТ   ] Qt6 (qt6-base-dev)")
        missing = 1

    for config, label, package in (
        ("Qt6Pdf/Qt6PdfConfig.cmake", "Qt6Pdf", "qt6-pdf-dev"),
        ("Qt6SerialBus/Qt6SerialBusConfig.cmake", "Qt6SerialBus", "qt6-serialbus-dev"),
    ):
        if have_config(config):
            print(f"  [  OK  ] {label}")
        else:
            print(f"  [НЕТ   ] {label} ({package})")
            missing = 1

    for package, label in PKG_CONFIG_PACKAGES:
        if have_pkg_config(package):
            print(f"  [  OK  ] {label}")
        else:
            print(f"  [НЕТ   ] {label}")
            missing = 1

    # glslang нужен VulkanSceneGraph: без него vsg отключает ShaderCompiler
    # (VSG_SUPPORTS_ShaderCompiler) и собранные симулятор/вьюер падают с
    # «VulkanSceneGraph not compiled with GLSLang».
    if have_config("glslang/glslang-config.cmake"):
        print("  [  OK  ] glslang")
    else:
        print("  [НЕТ   ] glslang (пакет glslang-dev) — без него не собираются шейдеры")
        missing = 1

    # SFML 3.x: в Убунту 26.04 есть пакет libsfml-dev 3.0; если конфигурации
    # нет, зависимость собирается из исходников целью deps.
    if have_config("SFML/SFMLConfig.cmake"):
        print("  [  OK  ] SFML >= 3")
    else:
        print(f"  [НЕТ   ] SFML >= 3 (будет собран из исходников: {args.sfml_version})")

    for config, label in OPTIONAL_CONFIGS:
        if have_config(config):
            print(f"  [  OK  ] {label}")
        else:
            print(f"  [НЕТ   ] {label} (можно собрать: make deps)")

    if missing:
        print()
        print("Обнаружены отсутствующие системные зависимости.")
        print(HINT)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())