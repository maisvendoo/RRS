#!/usr/bin/env python3
"""Выкладка дистрибутива после cmake --install.

cmake --install кладёт в dist только SDK, lua-модули и маршруты: install(TARGETS)
для bin/ и lib/ проект не объявляет, а EXECUTABLE_OUTPUT_PATH/LIBRARY_OUTPUT_PATH
заданы относительными путями («../../bin», «../../lib»), поэтому артефакты
ложатся в корень исходников. Скрипт переносит их в dist, создаёт каталоги
времени выполнения и копирует маршруты.

Вынесено из рецепта цели dist: там было около сорока строк shell с циклом,
условиями и подключением routes-copy.sh.
"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

# Каталоги артефактов, которые переносятся в дистрибутив.
# fonts/ и themes/ обязательны: FileSystem разрешает их как <корень>/fonts
# и <корень>/themes, а GUI (vsgImGui, Qt) без них пишет
# «Could not load font file!» и падает.
ARTIFACT_DIRS = ("bin", "lib", "modules", "plugins", "cfg", "data", "fonts", "themes")

# Каталоги времени выполнения, которые на Windows создаёт windeploy.bat:
# logs/ (журналы) и screenshots/ (снимки экрана по F12). Каталог снимков
# обязателен заранее: ScreenshotWriter пишет файл без mkpath().
RUNTIME_DIRS = ("logs", "screenshots")


def copy_tree(source: Path, destination: Path) -> None:
    """Рекурсивно копирует содержимое каталога, сливая с существующим.

    Используется cp -a, а не shutil.copytree: на дистрибутиве в 3,5 ГБ
    (десятки тысяч файлов, символические ссылки) cp заметно быстрее и
    сохраняет права, владельца и метки времени без дополнительных флагов.
    """
    destination.mkdir(parents=True, exist_ok=True)
    subprocess.run(["cp", "-a", f"{source}/.", f"{destination}/"], check=True)


def copy_routes(root: Path, source: Path, destination: Path, spec: str) -> None:
    """Переносит маршруты функцией rrs_copy_routes из scripts/routes-copy.sh."""
    script = root / "scripts" / "routes-copy.sh"
    if not script.is_file():
        print(f"ВНИМАНИЕ: {script} не найден, маршруты не скопированы.", file=sys.stderr)
        return
    # Функция определена в bash-файле, поэтому вызывается через bash.
    command = f'. "$1"; rrs_copy_routes "$2" "$3" "$4"'
    subprocess.run(
        ["bash", "-c", command, "_", str(script), str(source), str(destination), spec],
        check=True,
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True, help="корень исходников RRS")
    parser.add_argument("--dist", required=True, help="каталог дистрибутива")
    parser.add_argument("--deps-prefix", required=True, help="префикс собранных зависимостей")
    parser.add_argument("--routes-src", required=True, help="каталог маршрутов в исходниках")
    parser.add_argument("--routes", default="all", help="список маршрутов, all или none")
    args = parser.parse_args()

    root = Path(args.root)
    dist = Path(args.dist)
    deps_prefix = Path(args.deps_prefix)

    for name in ARTIFACT_DIRS:
        source = root / name
        if source.is_dir():
            copy_tree(source, dist / name)
            print(f"Артефакты: {name} -> {dist / name}")

    for name in RUNTIME_DIRS:
        (dist / name).mkdir(parents=True, exist_ok=True)
    print(f"Каталоги времени выполнения: {', '.join(RUNTIME_DIRS)}")

    readme = root / "docs" / "DIST_LINUX_README.md"
    if readme.is_file():
        destination = dist / "README.md"
        shutil.copy2(readme, destination)
        print(f"README: docs/DIST_LINUX_README.md -> {destination}")

    # RPATH бинарников — $ORIGIN/../lib, поэтому нужны и библиотеки зависимостей.
    deps_lib = deps_prefix / "lib"
    if deps_lib.is_dir():
        copy_tree(deps_lib, dist / "lib")
        print(f"Библиотеки зависимостей: {deps_lib} -> {dist / 'lib'}")

    # Маршруты нужны рядом с bin/ (лаунчер и симулятор ищут их в <корень>/routes).
    copy_routes(root, Path(args.routes_src), dist / "routes", args.routes)

    print()
    print(f"==> Готово: дистрибутив в {dist}")
    return 0


if __name__ == "__main__":
    sys.exit(main())