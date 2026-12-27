#!/usr/bin/env python3
"""Merge the decoded Hexa mod into the decoded original Subway Surfers APK.

This operates on apktool's smali/resource trees.  It deliberately does not
claim to validate IL2CPP behavior; it only performs the APK integration.
"""

import argparse
import re
import shutil
import sys
from pathlib import Path


SMALI_CLASS = re.compile(r"smali_classes(\d+)$")


def smali_index(path):
    if path.name == "smali":
        return 1
    match = SMALI_CLASS.fullmatch(path.name)
    return int(match.group(1)) if match else None


def smali_roots(root):
    roots = []
    if not root.is_dir():
        return roots
    for child in root.iterdir():
        index = smali_index(child) if child.is_dir() else None
        if index is not None:
            roots.append((index, child))
    return [path for _, path in sorted(roots)]


def copy_mod_classes(base, mod):
    base_roots = smali_roots(base)
    mod_roots = smali_roots(mod)
    if not mod_roots:
        raise RuntimeError("The mod APK has no decodable smali classes")

    used = {smali_index(path) for path in base_roots}
    next_index = max(used, default=0) + 1
    copied = []
    for source in mod_roots:
        while next_index in used:
            next_index += 1
        if next_index == 1:
            destination = base / "smali"
        else:
            destination = base / f"smali_classes{next_index}"
        if destination.exists():
            raise RuntimeError(f"Refusing to overwrite existing smali root: {destination}")
        shutil.copytree(source, destination)
        copied.append(destination)
        used.add(next_index)
        next_index += 1

    required = (
        "com/android/support/Main.smali",
        "com/android/support/Menu.smali",
        "com/android/support/Preferences.smali",
        "com/android/support/Launcher.smali",
    )
    for relative in required:
        if not any((root / relative).is_file() for root in copied):
            raise RuntimeError(f"Mod class was not merged: {relative}")
    return copied


def copy_mod_files(base, mod):
    copied = []
    for relative_root in ("lib", "assets"):
        source_root = mod / relative_root
        if not source_root.is_dir():
            continue
        for source in source_root.rglob("*"):
            if not source.is_file():
                continue
            relative = source.relative_to(source_root)
            destination = base / relative_root / relative
            if destination.exists():
                if destination.read_bytes() != source.read_bytes():
                    raise RuntimeError(f"Refusing to overwrite original file: {destination}")
                continue
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, destination)
            copied.append(destination)
    return copied


def patch_manifest(base):
    path = base / "AndroidManifest.xml"
    text = path.read_text(encoding="utf-8")
    if "android.permission.SYSTEM_ALERT_WINDOW" not in text:
        permission = '    <uses-permission android:name="android.permission.SYSTEM_ALERT_WINDOW" />\n'
        text = text.replace("    <application", permission + "    <application", 1)
    if "com.android.support.Launcher" not in text:
        service = (
            '        <service android:name="com.android.support.Launcher" '
            'android:enabled="true" android:exported="false" '
            'android:stopWithTask="true" />\n'
        )
        match = re.search(r"(?m)^    </application>", text)
        if not match:
            raise RuntimeError("Could not find the application closing tag")
        text = text[:match.start()] + service + text[match.start():]
    path.write_text(text, encoding="utf-8")


def patch_launcher(base):
    candidates = list(base.glob("smali*/com/sybogames/chili/multidex/ChiliMultidexSupportActivity.smali"))
    if len(candidates) != 1:
        raise RuntimeError(f"Expected one launcher smali file, found {len(candidates)}")
    path = candidates[0]
    text = path.read_text(encoding="utf-8")
    # Use the permission-checking entry point for the original game launcher.
    # StartWithoutPermission directly adds an Activity window during onCreate,
    # which is both too early and bypasses the overlay permission flow.
    call = "Lcom/android/support/Main;->Start(Landroid/content/Context;)V"
    legacy_call = "Lcom/android/support/Main;->StartWithoutPermission(Landroid/content/Context;)V"
    if call in text:
        return path
    if legacy_call in text:
        text = text.replace(legacy_call, call)
        path.write_text(text, encoding="utf-8")
        return path

    method = re.search(
        r"(?ms)^\.method[^\n]*\bonCreate\(Landroid/os/Bundle;\)V[^\n]*\n"
        r"(.*?)^\.end method[^\n]*$",
        text,
    )
    if not method:
        raise RuntimeError("Could not find ChiliMultidexSupportActivity.onCreate(Bundle)")
    body = method.group(1)
    returns = list(re.finditer(r"(?m)^([ \t]*)return-void[ \t]*$", body))
    if not returns:
        raise RuntimeError("Launcher onCreate has no return-void insertion point")
    # Insert at the normal end of onCreate, after the game's own initialization.
    insertion = returns[-1]
    indent = insertion.group(1) or "    "
    statement = f"{indent}invoke-static {{p0}}, {call}\n"
    position = method.start(1) + insertion.start()
    text = text[:position] + statement + text[position:]
    path.write_text(text, encoding="utf-8")
    return path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--base", required=True, type=Path)
    parser.add_argument("--mod", required=True, type=Path)
    args = parser.parse_args()
    if not args.base.is_dir() or not args.mod.is_dir():
        raise RuntimeError("Both decoded APK directories must exist")

    classes = copy_mod_classes(args.base, args.mod)
    files = copy_mod_files(args.base, args.mod)
    patch_manifest(args.base)
    launcher = patch_launcher(args.base)
    print("Merged mod smali roots:", ", ".join(str(path) for path in classes))
    print("Copied mod lib/assets files:", len(files))
    print("Patched launcher:", launcher)
    print("APK integration patch completed; runtime behavior is not validated.")


if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        print(f"APK patch failed: {error}", file=sys.stderr)
        sys.exit(1)
