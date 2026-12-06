#!/usr/bin/env python3
"""Apply Falkana's minimal RHI callback hook to the pinned Axmol checkout.

The hook runs as a normal CallbackCommand after Renderer flushes earlier
commands, and exposes the active GraphicsContext/current RenderTarget to the
callback. It does not create a second context or submit an independent queue.
"""
from __future__ import annotations

import argparse
from pathlib import Path
import sys


HEADER_ANCHOR = "    void addCallbackCommand(std::function<void()> func, float globalZOrder = 0.0f);"
HEADER_INSERT = HEADER_ANCHOR + """

    // Executes at the same ordered callback point, after preceding render
    // commands are flushed, and exposes Axmol's active RHI context/target.
    void addRhiCallbackCommand(
        std::function<void(rhi::GraphicsContext&, rhi::RenderTarget*)> func,
        float globalZOrder = 0.0f);"""

CPP_ANCHOR = """void Renderer::addCallbackCommand(std::function<void()> func, float globalZOrder)
{
    auto cmd = nextCallbackCommand();
    cmd->init(globalZOrder);
    cmd->func = std::move(func);
    addCommand(cmd);
}"""
CPP_INSERT = CPP_ANCHOR + """

void Renderer::addRhiCallbackCommand(
    std::function<void(rhi::GraphicsContext&, rhi::RenderTarget*)> func,
    float globalZOrder)
{
    addCallbackCommand(
        [this, func = std::move(func)]() mutable {
            if (func && _context)
                func(*_context, _currentRT);
        },
        globalZOrder);
}"""


def patch_file(path: Path, anchor: str, replacement: str, symbol: str) -> None:
    data = path.read_text(encoding="utf-8")
    if symbol in data:
        return
    count = data.count(anchor)
    if count != 1:
        raise RuntimeError(f"{path}: expected one patch anchor, found {count}")
    path.write_text(data.replace(anchor, replacement, 1), encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--axmol-root", required=True, type=Path)
    args = parser.parse_args()
    root = args.axmol_root
    header = root / "axmol/renderer/Renderer.h"
    source = root / "axmol/renderer/Renderer.cpp"
    if not header.is_file() or not source.is_file():
        print(f"Axmol checkout not found under {root}", file=sys.stderr)
        return 2
    try:
        patch_file(header, HEADER_ANCHOR, HEADER_INSERT, "addRhiCallbackCommand")
        patch_file(source, CPP_ANCHOR, CPP_INSERT, "Renderer::addRhiCallbackCommand")
    except Exception as exc:
        print(f"Axmol RHI callback patch failed: {exc}", file=sys.stderr)
        return 1
    print("Applied Axmol ordered RHI callback hook.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
