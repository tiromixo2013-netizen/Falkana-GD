#!/usr/bin/env python3
"""Restore stock Cocos Android text-input callbacks in an ANGLE-integrated APK tree.

Only Java-side text/keyboard callbacks are copied from the matching retail APK.
Touch dispatch and ANGLE render-thread ownership remain controlled by the integrated build.
"""
import argparse
import pathlib
import re

METHODS = (
    "handleDeleteBackward()V",
    "handleInsertText(Ljava/lang/String;)V",
    "handleKeyDown(I)V",
    "handleTextClosed()V",
    "getContentText()Ljava/lang/String;",
)

def find_renderer(root: pathlib.Path) -> pathlib.Path:
    matches = list(root.rglob("Cocos2dxRenderer.smali"))
    if len(matches) != 1:
        raise SystemExit(f"Expected exactly one Cocos2dxRenderer.smali under {root}; found {len(matches)}")
    return matches[0]

def extract_method(source: str, signature: str) -> str:
    lines = source.splitlines()
    starts = [i for i, line in enumerate(lines) if line.startswith(".method ") and signature in line]
    if len(starts) != 1:
        raise SystemExit(f"Expected exactly one stock method {signature}; found {len(starts)}")
    start = starts[0]
    ends = [i for i in range(start + 1, len(lines)) if lines[i].strip() == ".end method"]
    if not ends:
        raise SystemExit(f"Missing .end method for {signature}")
    return "\n".join(lines[start:ends[0] + 1])

def replace_method(source: str, signature: str, replacement: str) -> str:
    lines = source.splitlines()
    starts = [i for i, line in enumerate(lines) if line.startswith(".method ") and signature in line]
    if len(starts) != 1:
        raise SystemExit(f"Expected exactly one integrated method {signature}; found {len(starts)}")
    start = starts[0]
    ends = [i for i in range(start + 1, len(lines)) if lines[i].strip() == ".end method"]
    if not ends:
        raise SystemExit(f"Missing integrated .end method for {signature}")
    return "\n".join(lines[:start] + replacement.splitlines() + lines[ends[0] + 1:]) + "\n"

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--stock-decoded", required=True)
    parser.add_argument("--integrated-decoded", required=True)
    args = parser.parse_args()
    stock_path = find_renderer(pathlib.Path(args.stock_decoded))
    integrated_path = find_renderer(pathlib.Path(args.integrated_decoded))
    stock = stock_path.read_text(encoding="utf-8")
    integrated = integrated_path.read_text(encoding="utf-8")
    for signature in METHODS:
        method = extract_method(stock, signature)
        integrated = replace_method(integrated, signature, method)
    integrated_path.write_text(integrated, encoding="utf-8")
    for signature in METHODS:
        if extract_method(integrated, signature) != extract_method(stock, signature):
            raise SystemExit(f"RESTORE_VERIFY_FAILED: {signature}")
    print("STOCK_COCOS_TEXT_CALLBACKS_RESTORED=PASS")
    print("RESTORED_METHODS=" + ",".join(METHODS))
    print("TOUCH_AND_RENDER_THREAD_PATCHES=UNCHANGED")

if __name__ == "__main__":
    main()
