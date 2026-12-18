#!/usr/bin/env python3
"""Apply the dashboard to the pinned HID Remapper checkout; fail on source drift."""
from pathlib import Path
import shutil
import sys

ROOT = Path(__file__).resolve().parents[1]
app = Path(sys.argv[1]).resolve() / "firmware-bluetooth"
overlay = ROOT / "receiver" / "oled"

def replace_once(path, before, after):
    text = path.read_text()
    if text.count(before) != 1:
        raise SystemExit(f"{path}: expected exactly one occurrence of {before!r}")
    path.write_text(text.replace(before, after, 1))

def append(path, extra):
    path.write_text(path.read_text() + "\n" + extra)

shutil.copyfile(overlay / "screen.c", app / "src" / "shared_screen.c")
append(app / "CMakeLists.txt", "target_sources(app PRIVATE src/shared_screen.c)\n")
append(app / "boards" / "nice_nano.overlay", (overlay / "oled.overlay").read_text())
append(app / "boards" / "nice_nano.conf", (overlay / "oled.conf").read_text())
main = app / "src" / "main.cc"
replace_once(main, 'LOG_MODULE_REGISTER(remapper, LOG_LEVEL_DBG);',
    'extern "C" void shared_screen_ready(struct bt_conn *conn);\n'
    'extern "C" void shared_screen_disconnected(struct bt_conn *conn);\n\n'
    'LOG_MODULE_REGISTER(remapper, LOG_LEVEL_DBG);')
replace_once(main, 'static void disconnected(struct bt_conn* conn, uint8_t reason) {',
    'static void disconnected(struct bt_conn* conn, uint8_t reason) {\n'
    '    shared_screen_disconnected(conn);')
replace_once(main, '        CHK(bt_hogp_map_read(item.hogp, hogp_map_read_cb, 0, K_NO_WAIT));',
    '        CHK(bt_hogp_map_read(item.hogp, hogp_map_read_cb, 0, K_NO_WAIT));\n'
    '        shared_screen_ready(bt_hogp_conn(item.hogp));')
