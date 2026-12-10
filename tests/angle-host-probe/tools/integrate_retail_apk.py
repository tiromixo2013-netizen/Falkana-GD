#!/usr/bin/env python3
import argparse
import os
import pathlib
import re
import subprocess
import zipfile

def locate(root, suffix):
    found = [p for p in pathlib.Path(root).rglob(pathlib.Path(suffix).name) if p.as_posix().endswith(suffix)]
    if len(found) != 1:
        raise SystemExit(f"Expected one {suffix}, found {len(found)}")
    return found[0]

def replace_method(path, signature, body):
    lines = path.read_text(encoding="utf-8").splitlines()
    start = next((i for i, line in enumerate(lines) if line.startswith(".method ") and signature in line), None)
    if start is None:
        raise SystemExit(f"Missing method {signature}")
    end = next((i for i in range(start + 1, len(lines)) if lines[i].strip() == ".end method"), None)
    if end is None:
        raise SystemExit(f"Missing method end {signature}")
    lines[start + 1:end] = body.strip("\n").splitlines()
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")

def guard_void_method(path, signature):
    lines = path.read_text(encoding="utf-8").splitlines()
    start = next((i for i, line in enumerate(lines) if line.startswith(".method ") and signature in line), None)
    if start is None:
        raise SystemExit(f"Missing method {signature}")
    end = next((i for i in range(start + 1, len(lines)) if lines[i].strip() == ".end method"), None)
    if end is None:
        raise SystemExit(f"Missing method end {signature}")
    body = lines[start + 1:end]
    locals_index = next((i for i, line in enumerate(body) if line.strip().startswith(".locals ")), None)
    if locals_index is None:
        raise SystemExit(f"Expected .locals directive for guarded method {signature}")
    local_count = int(body[locals_index].strip().split()[1])
    body[locals_index] = f"    .locals {local_count + 1}"
    reg = f"v{local_count}"
    label = f":falkana_angle_skip_{abs(hash(signature)) & 0xffff:x}"
    first_instruction = next((i for i, line in enumerate(body) if line.strip() and not line.lstrip().startswith((".", ":", "#"))), len(body))
    guarded = body[:first_instruction] + [
        f"    invoke-static {{}}, Lorg/falkana/angleprobe/FalkanaAngleBridge;->isAngleRequested()Z",
        f"    move-result {reg}",
        f"    if-nez {reg}, {label}",
    ] + body[first_instruction:] + [label, "    return-void"]
    lines[start + 1:end] = guarded
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def guard_object_method(path, signature):
    lines = path.read_text(encoding="utf-8").splitlines()
    start = next((i for i, line in enumerate(lines) if line.startswith(".method ") and signature in line), None)
    if start is None:
        raise SystemExit(f"Missing method {signature}")
    end = next((i for i in range(start + 1, len(lines)) if lines[i].strip() == ".end method"), None)
    if end is None:
        raise SystemExit(f"Missing method end {signature}")
    body = lines[start + 1:end]
    locals_index = next((i for i, line in enumerate(body) if line.strip().startswith(".locals ")), None)
    if locals_index is None:
        raise SystemExit(f"Expected .locals directive for guarded method {signature}")
    local_count = int(body[locals_index].strip().split()[1])
    body[locals_index] = f"    .locals {local_count + 1}"
    reg = f"v{local_count}"
    label = f":falkana_angle_skip_{abs(hash(signature)) & 0xffff:x}"
    first_instruction = next((i for i, line in enumerate(body) if line.strip() and not line.lstrip().startswith((".", ":", "#"))), len(body))
    guarded = body[:first_instruction] + [
        f"    invoke-static {{}}, Lorg/falkana/angleprobe/FalkanaAngleBridge;->isAngleRequested()Z",
        f"    move-result {reg}",
        f"    if-nez {reg}, {label}",
    ] + body[first_instruction:] + [label, f'    const-string {reg}, ""', f"    return-object {reg}"]
    lines[start + 1:end] = guarded
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--decoded", required=True)
    parser.add_argument("--host-apk", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args()
    decoded = pathlib.Path(args.decoded)
    host_apk = pathlib.Path(args.host_apk)
    output = pathlib.Path(args.output)
    if not decoded.is_dir() or not host_apk.is_file():
        raise SystemExit("Missing decoded retail tree or host APK")

    geometry = locate(decoded, "com/robtopx/geometryjump/GeometryJump.smali")
    activity = locate(decoded, "org/cocos2dx/lib/Cocos2dxActivity.smali")
    renderer = locate(decoded, "org/cocos2dx/lib/Cocos2dxRenderer.smali")

    # Proxy first, then the original Cocos DSO: the 84 GLES imports bind to our proxy.
    g = geometry.read_text(encoding="utf-8")
    pattern = re.compile(r'(?m)^(\s*)const-string v0, "cocos2dcpp"\n\s*invoke-static \{v0\}, Ljava/lang/System;->loadLibrary\(Ljava/lang/String;\)V')
    replacement = (
        '    const-string v0, "angle_host_probe"\n'
        '    invoke-static {v0}, Ljava/lang/System;->loadLibrary(Ljava/lang/String;)V\n'
        '    const-string v0, "cocos2dcpp"\n'
        '    invoke-static {v0}, Ljava/lang/System;->loadLibrary(Ljava/lang/String;)V'
    )
    g, count = pattern.subn(replacement, g, count=1)
    if count != 1:
        raise SystemExit("Could not patch GeometryJump native load order")
    g = g.replace(
        '    invoke-super {p0}, Lorg/cocos2dx/lib/Cocos2dxActivity;->onDestroy()V\n\n    .line 63',
        '    invoke-super {p0}, Lorg/cocos2dx/lib/Cocos2dxActivity;->onDestroy()V\n'
        '    invoke-static {}, Lorg/falkana/angleprobe/FalkanaAngleBridge;->stopAngle()V\n\n    .line 63', 1)
    geometry.write_text(g, encoding="utf-8")

    a = activity.read_text(encoding="utf-8")
    init_marker = ".method public init()V\n    .locals 10"
    if init_marker not in a:
        raise SystemExit("Cocos2dxActivity.init locals layout changed")
    a = a.replace(init_marker, ".method public init()V\n    .locals 13", 1)
    view_marker = (
        '    iput-object v0, p0, Lorg/cocos2dx/lib/Cocos2dxActivity;->mGLSurfaceView:Lorg/cocos2dx/lib/Cocos2dxGLSurfaceView;\n\n'
        '    .line 189\n'
        '    invoke-virtual {v2, v0}, Landroid/widget/FrameLayout;->addView(Landroid/view/View;)V'
    )
    view_add = view_marker + (
        '\n\n    new-instance v10, Lorg/falkana/angleprobe/FalkanaAngleSurfaceView;\n'
        '    invoke-direct {v10, p0}, Lorg/falkana/angleprobe/FalkanaAngleSurfaceView;-><init>(Landroid/content/Context;)V\n'
        '    new-instance v11, Landroid/widget/FrameLayout$LayoutParams;\n'
        '    const/4 v12, -0x1\n'
        '    invoke-direct {v11, v12, v12}, Landroid/widget/FrameLayout$LayoutParams;-><init>(II)V\n'
        '    invoke-virtual {v2, v10, v11}, Landroid/widget/FrameLayout;->addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V'
    )
    if view_marker not in a:
        raise SystemExit("Cocos2dxActivity overlay insertion point changed")
    a = a.replace(view_marker, view_add, 1)
    pause = '    invoke-static {}, Lorg/cocos2dx/lib/Cocos2dxHelper;->onPause()V'
    resume = '    invoke-static {}, Lorg/cocos2dx/lib/Cocos2dxHelper;->onResume()V'
    if pause not in a or resume not in a:
        raise SystemExit("Cocos2dxActivity pause/resume methods changed")
    a = a.replace(pause, pause + '\n    invoke-static {}, Lorg/falkana/angleprobe/FalkanaAngleBridge;->pauseAngle()V', 1)
    a = a.replace(resume, resume + '\n    invoke-static {}, Lorg/falkana/angleprobe/FalkanaAngleBridge;->resumeAngle()V', 1)
    activity.write_text(a, encoding="utf-8")

    # Keep the original Java view/thread alive for input plumbing, but prevent
    # it from calling Cocos GL methods on the system EGL context.
    void_methods = [
        "handleActionCancel([I[F[FD)V", "handleActionDown(IFFD)V",
        "handleActionMove([I[F[FD)V", "handleActionUp(IFFD)V",
        "handleDeleteBackward()V", "handleInsertText(Ljava/lang/String;)V",
        "handleKeyDown(I)V", "handleOnPause()V", "handleOnResume()V",
        "handleTextClosed()V", "onDrawFrame(Ljavax/microedition/khronos/opengles/GL10;)V",
        "onSurfaceCreated(Ljavax/microedition/khronos/opengles/GL10;Ljavax/microedition/khronos/egl/EGLConfig;)V"
    ]
    for signature in void_methods:
        guard_void_method(renderer, signature)
    guard_object_method(renderer, "getContentText()Ljava/lang/String;")

    lib_dir = decoded / "lib" / "arm64-v8a"
    lib_dir.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(host_apk, "r") as host:
        names = host.namelist()
        host_dex_names = sorted(
            [name for name in names if re.fullmatch(r"classes(\d*)\.dex", name)],
            key=lambda name: int(re.fullmatch(r"classes(\d*)\.dex", name).group(1) or "1")
        )
        host_dex_payloads = [(name, host.read(name)) for name in host_dex_names]
        if not host_dex_payloads:
            raise SystemExit("Host APK contains no DEX files")
        combined_dex = b"".join(payload for _, payload in host_dex_payloads)
        if b"Lorg/falkana/angleprobe/FalkanaAngleBridge;" not in combined_dex or b"Lorg/falkana/angleprobe/FalkanaAngleSurfaceView;" not in combined_dex:
            raise SystemExit("Host DEX is missing the retail ANGLE bridge classes")
        so_names = [name for name in names if name.startswith("lib/arm64-v8a/") and name.endswith(".so")]
        for name in so_names:
            (lib_dir / pathlib.Path(name).name).write_bytes(host.read(name))
    required = ["libGLESv2.so", "libGLESv2_angle.so", "libEGL_angle.so",
                "libangle_host_probe.so", "libcocos2dcpp.so", "libfmod.so"]
    missing = [name for name in required if not (lib_dir / name).is_file()]
    if missing:
        raise SystemExit("Missing native libraries: " + ", ".join(missing))

    unsigned = output.with_name(output.stem + "-apktool-unsigned.apk")
    aapt2 = pathlib.Path(os.environ["ANDROID_HOME"]) / "build-tools" / "35.0.0" / "aapt2"
    if not aapt2.is_file():
        raise SystemExit(f"Android SDK aapt2 not found: {aapt2}")
    version = subprocess.run(["apktool", "--version"], check=True, capture_output=True, text=True).stdout.strip()
    if version.startswith("3."):
        build_command = ["apktool", "b", str(decoded), "-f", "-o", str(unsigned)]
    else:
        build_command = ["apktool", "b", str(decoded), "--use-aapt2", "-a", str(aapt2), "-f", "-o", str(unsigned)]
    subprocess.run(build_command, check=True)
    with zipfile.ZipFile(unsigned, "r") as source:
        numbers = []
        for name in source.namelist():
            match = re.fullmatch(r"classes(\d*)\.dex", name)
            if match:
                numbers.append(int(match.group(1) or "1"))
        next_number = max(numbers or [1]) + 1
        added_dex_names = []
        with zipfile.ZipFile(output, "w") as target:
            for info in source.infolist():
                target.writestr(info, source.read(info.filename))
            for host_name, payload in host_dex_payloads:
                dex_name = f"classes{next_number}.dex"
                target.writestr(dex_name, payload, compress_type=zipfile.ZIP_STORED)
                added_dex_names.append(dex_name)
                next_number += 1
    with zipfile.ZipFile(output, "r") as final_apk:
        final_dex = b"".join(final_apk.read(name) for name in final_apk.namelist()
                             if re.fullmatch(r"classes\d*\.dex", name))
    if b"Lorg/falkana/angleprobe/FalkanaAngleBridge;" not in final_dex or b"Lorg/falkana/angleprobe/FalkanaAngleSurfaceView;" not in final_dex:
        raise SystemExit("Integrated APK is missing the ANGLE bridge DEX classes")
    print(f"RETAIL_APK_REBUILT=PASS added={','.join(added_dex_names)} native_libs={len(so_names)}")
    print(f"RETAIL_APK_UNSIGNED_WITH_BRIDGE={output}")

if __name__ == "__main__":
    main()
