#!/usr/bin/env python3
"""Route retail Cocos touch callbacks onto the ANGLE render thread.

The stock GLSurfaceView queues these callbacks on its own EGL thread. Falkana's
ANGLE integration renders on a dedicated native thread, so calling Cocos touch
handlers directly can issue GL resource deletion without ANGLE's current context.
This patch only changes the four touch JNI callback methods to enqueue events
through FalkanaAngleBridge.nativeQueueTouch().
"""
import argparse
import pathlib
import re


BRIDGE = "Lorg/falkana/angleprobe/FalkanaAngleBridge;->nativeQueueTouch(I[I[F[FD)V"

METHODS = {
    "handleActionDown(IFFD)V": f""".method public handleActionDown(IFFD)V
    .locals 6

    const/4 v0, 0x1
    new-array v1, v0, [I
    new-array v2, v0, [F
    new-array v3, v0, [F

    const/4 v0, 0x0
    aput p1, v1, v0
    aput p2, v2, v0
    aput p3, v3, v0

    move-wide v4, p4
    invoke-static/range {{v0 .. v5}}, {BRIDGE}

    return-void
.end method""",
    "handleActionUp(IFFD)V": f""".method public handleActionUp(IFFD)V
    .locals 6

    const/4 v0, 0x1
    new-array v1, v0, [I
    new-array v2, v0, [F
    new-array v3, v0, [F

    const/4 v0, 0x0
    aput p1, v1, v0
    aput p2, v2, v0
    aput p3, v3, v0

    const/4 v0, 0x1
    move-wide v4, p4
    invoke-static/range {{v0 .. v5}}, {BRIDGE}

    return-void
.end method""",
    "handleActionMove([I[F[FD)V": f""".method public handleActionMove([I[F[FD)V
    .locals 6

    const/4 v0, 0x2
    move-object v1, p1
    move-object v2, p2
    move-object v3, p3
    move-wide v4, p4
    invoke-static/range {{v0 .. v5}}, {BRIDGE}

    return-void
.end method""",
    "handleActionCancel([I[F[FD)V": f""".method public handleActionCancel([I[F[FD)V
    .locals 6

    const/4 v0, 0x3
    move-object v1, p1
    move-object v2, p2
    move-object v3, p3
    move-wide v4, p4
    invoke-static/range {{v0 .. v5}}, {BRIDGE}

    return-void
.end method""",
}


def replace_method(source: str, signature: str, replacement: str) -> str:
    lines = source.splitlines()
    starts = [i for i, line in enumerate(lines)
              if line.startswith(".method ") and signature in line]
    if len(starts) != 1:
        raise SystemExit(f"Expected one method {signature}; found {len(starts)}")
    start = starts[0]
    ends = [i for i in range(start + 1, len(lines))
            if lines[i].strip() == ".end method"]
    if not ends:
        raise SystemExit(f"Missing .end method for {signature}")
    end = ends[0]
    return "\n".join(lines[:start] + replacement.splitlines() + lines[end + 1:]) + "\n"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--renderer-smali", required=True)
    args = parser.parse_args()
    path = pathlib.Path(args.renderer_smali)
    source = path.read_text(encoding="utf-8")
    for signature, replacement in METHODS.items():
        source = replace_method(source, signature, replacement)
    if source.count("FalkanaAngleBridge;->nativeQueueTouch(I[I[F[FD)V") != 4:
        raise SystemExit("Expected exactly four queued ANGLE touch callbacks")
    def body(sig):
        lines = source.splitlines()
        start = next(i for i, line in enumerate(lines) if line.startswith(".method ") and sig in line)
        end = next(i for i in range(start + 1, len(lines)) if lines[i].strip() == ".end method")
        return "\n".join(lines[start:end + 1])
    down = body("handleActionDown(IFFD)V")
    up = body("handleActionUp(IFFD)V")
    if (not re.search(r"const/4 v0, 0x1\\s+new-array v1, v0, \\[I", down)
            or not re.search(r"const/4 v0, 0x1\\s+new-array v1, v0, \\[I", up)
            or "const/4 v0, 0x0" not in down
            or "const/4 v0, 0x1" not in up):
        raise SystemExit("TOUCH_ACTION_OR_ARRAY_MAPPING_INVALID: DOWN/UP action and one-pointer arrays must be valid")
    path.write_text(source, encoding="utf-8")
    print("TOUCH_CALLBACKS_QUEUED_TO_ANGLE_THREAD=PASS")
    print("PATCHED_METHODS=" + ",".join(METHODS))


if __name__ == "__main__":
    main()
