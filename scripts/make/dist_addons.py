#!/usr/bin/env python3
"""Перенос собранных аддонов в дистрибутив.

Читает addons.manifest.json, который пишет addons.py, и копирует каталоги
modules/, cfg/ и data/ только тех аддонов, у которых install = true.
Аддон, который не собрался, в дистрибутив не попадает — это и есть фильтрация.

Вынесено из рецепта цели dist-addons: в Makefile такой код приходилось писать
однострочным python -c, потому что при .ONESHELL make снимает ровно один
ведущий таб и многострочные вставки ломались на отступах.
"""

from __future__ import annotations

import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path

# Каталоги аддона, которые переносятся в дистрибутив.
ADDON_KINDS = ("modules", "cfg", "data")


def copy_tree(source: Path, destination: Path) -> None:
    """Рекурсивно копирует содержимое каталога, сливая с существующим."""
    destination.mkdir(parents=True, exist_ok=True)
    subprocess.run(["cp", "-a", f"{source}/.", f"{destination}/"], check=True)


def count_files(directory: Path) -> int:
    """Считает файлы в каталоге (рекурсивно)."""
    return sum(1 for path in directory.rglob("*") if path.is_file())


def load_manifest(path: Path) -> dict:
    with path.open(encoding="utf-8") as handle:
        return json.load(handle)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--addons-dir", required=True, help="каталог с аддонами")
    parser.add_argument("--dist", required=True, help="каталог дистрибутива")
    parser.add_argument("--manifest", required=True, help="путь к addons.manifest.json")
    args = parser.parse_args()

    addons_dir = Path(args.addons_dir)
    dist = Path(args.dist)
    manifest_path = Path(args.manifest)

    print(f"==> Установка собранных аддонов в {dist}")

    if not manifest_path.is_file():
        print(
            f"    манифест {manifest_path} не найден: аддоны не собирались",
            file=sys.stderr,
        )
        return 0

    data = load_manifest(manifest_path)
    addons = data.get("addons", [])
    installed = 0
    skipped = 0

    for addon in addons:
        if not addon.get("install"):
            continue
        name = addon.get("name") or ""
        if not name:
            continue

        addon_dir = addons_dir / name
        if not addon_dir.is_dir():
            print(f"    {name}: каталог не найден — пропуск")
            skipped += 1
            continue

        copied = 0
        for kind in ADDON_KINDS:
            source = addon_dir / kind
            if not source.is_dir():
                continue
            copy_tree(source, dist / kind)
            copied += count_files(source)

        if copied > 0:
            print(f"    {name}: файлов перенесено — {copied}")
            installed += 1
        else:
            print(f"    {name}: файлов нет — пропуск")
            skipped += 1

    excluded = sum(1 for addon in addons if not addon.get("install"))
    print(
        f"==> Аддонов установлено: {installed}, пропущено: {skipped}, "
        f"не собрано (исключено): {excluded}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())