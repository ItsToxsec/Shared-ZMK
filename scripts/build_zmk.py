#!/usr/bin/env python3
"""Build both halves and settings reset using the keyboard's own Zephyr workspace."""
import pathlib
import shutil
import shlex
import subprocess
import sys
import tempfile
import yaml

ROOT = pathlib.Path(__file__).resolve().parents[1]
ALLOWED = {"urchin", "ferris-sweep", "skeletyl"}

def run(argv, cwd):
    print("+", shlex.join(str(a) for a in argv), flush=True)
    subprocess.run([str(a) for a in argv], cwd=cwd, check=True)

def main(name):
    if name not in ALLOWED:
        raise SystemExit(f"Unsupported ZMK profile: {name}")
    profile = ROOT / "keyboards" / name
    dest = ROOT / "artifacts" / name
    dest.mkdir(parents=True, exist_ok=True)
    matrix = yaml.safe_load((profile / "build.yaml").read_text())["include"]
    with tempfile.TemporaryDirectory(prefix=f"shared-{name}-") as tmp:
        base = pathlib.Path(tmp)
        config = base / "config"
        shutil.copytree(profile / "config", config)
        run(["west", "init", "-l", str(config)], base)
        run(["west", "update"], base)
        run(["west", "zephyr-export"], base)
        for entry in matrix:
            artifact = entry["artifact-name"]
            build = base / "builds" / artifact
            args = ["west", "build", "-s", "zmk/app", "-d", str(build),
                    "-b", entry["board"]]
            if entry.get("snippet"):
                args.extend(["-S", entry["snippet"]])
            args.extend(["--", "-DZMK_CONFIG=" + str(config), "-DSHIELD=" + entry["shield"]])
            if (profile / "zephyr" / "module.yml").exists():
                args.append("-DZMK_EXTRA_MODULES=" + str(profile))
            if "central" in entry:
                args.extend(["-DCONFIG_ZMK_SPLIT=y",
                             "-DCONFIG_ZMK_SPLIT_ROLE_CENTRAL=" + ("y" if entry["central"] else "n")])
            if "central" in entry:
                args.append("-DCONFIG_ZMK_BATTERY_REPORTING=y")
            if entry.get("central"):
                args.extend(["-DCONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING=y",
                             "-DCONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_PROXY=y"])
            args.extend(shlex.split(entry.get("cmake-args", "")))
            run(args, base)
            resolved = (build / "zephyr" / ".config").read_text()
            if "central" in entry:
                if ("CONFIG_ZMK_SPLIT_ROLE_CENTRAL=y" in resolved) != entry["central"]:
                    raise RuntimeError(f"{artifact}: wrong split role")
                if entry["central"] and "CONFIG_BT=y" not in resolved:
                    raise RuntimeError(f"{artifact}: Bluetooth is disabled")
                if entry["central"]:
                    for option in ("ZMK_BATTERY_REPORTING", "ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING",
                                   "ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_PROXY"):
                        if f"CONFIG_{option}=y" not in resolved:
                            raise RuntimeError(f"{artifact}: battery service option {option} is disabled")
            output = build / "zephyr" / "zmk.uf2"
            if not output.is_file() or output.stat().st_size == 0:
                raise RuntimeError(f"{artifact}: UF2 not produced")
            shutil.copy2(output, dest / (artifact + ".uf2"))
            shutil.copy2(build / "zephyr" / ".config", dest / (artifact + ".config"))
            shutil.copy2(build / "zephyr" / "zephyr.dts", dest / (artifact + ".dts"))

if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: build_zmk.py <urchin|ferris-sweep|skeletyl>")
    main(sys.argv[1])
