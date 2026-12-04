#!/usr/bin/env python3
"""Observe two real GTK windows on a private, headless Wayland compositor."""
import ctypes
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import sys
import tempfile


PROBE = """\
local gui = babet.gui
assert(gui.init {applicationId = arg[1]})
assert(gui.init(nil))
local main = assert(gui.window {title = "Notes"})
local dialog = assert(gui.window {title = "Properties"})
assert(dialog:setTransientFor(main))
assert(dialog:setIconName("document-edit-symbolic"))
assert(main:show())
assert(dialog:show())
assert(gui.timeout(300, function()
    assert(dialog:close())
    assert(main:close())
    assert(gui.quit())
end))
assert(gui.run())
"""


def check(weston, command, app_id, directory):
    env = dict(os.environ, XDG_RUNTIME_DIR=str(directory))
    asan = ":".join(filter(None, (env.get("ASAN_OPTIONS"), "detect_leaks=0")))
    # Each client gets its own Weston and an inherited, already connected
    # socket. This never opens a window in the developer's desktop session.
    with tempfile.TemporaryFile() as log:
        server_socket, client_socket = socket.socketpair()
        with server_socket, client_socket:
            server = subprocess.Popen(
                [weston, "--no-config", "--backend=headless-backend.so", "--shell=kiosk-shell.so"],
                env=dict(env, WAYLAND_SERVER_SOCKET=str(server_socket.fileno()), WAYLAND_DEBUG="server"),
                pass_fds=(server_socket.fileno(),), stdout=log, stderr=log,
            )
            server_socket.close()
            try:
                client = subprocess.run(
                    [*command, app_id], capture_output=True, text=True, timeout=20,
                    env=dict(env, WAYLAND_SOCKET=str(client_socket.fileno()), GDK_BACKEND="wayland",
                             GSK_RENDERER="cairo", GTK_A11Y="none", G_DEBUG="fatal-criticals",
                             ASAN_OPTIONS=asan),
                    pass_fds=(client_socket.fileno(),),
                )
                client_socket.close()
                server.wait(timeout=5)
            finally:
                if server.poll() is None:
                    server.kill()
                    server.wait()
        log.seek(0)
        trace = log.read().decode("utf-8", "replace")
    if client.returncode or server.returncode:
        raise RuntimeError(f"Wayland probe failed\n{client.stderr}\n{trace[-3000:]}")
    requests = re.findall(r'xdg_toplevel[@#](\d+)\.set_app_id\("([^"]*)"\)', trace)
    if len({surface for surface, name in requests if name == app_id}) != 2:
        raise AssertionError(f"expected {app_id} on both toplevels, got {requests}")


def main():
    binary = Path(sys.argv[1]).resolve()
    weston = shutil.which("weston")
    if not weston:
        print("[SKIP] Wayland application ID: Weston is unavailable")
        return
    try:
        ctypes.CDLL("libgtk-4.so.1").gdk_wayland_display_get_type
    except (OSError, AttributeError):
        print("[SKIP] Wayland application ID: GTK 4 Wayland backend is unavailable")
        return
    with tempfile.TemporaryDirectory() as tmp:
        directory = Path(tmp)
        project = directory / "project"
        project.mkdir()
        (project / "main.lua").write_text(PROBE, encoding="utf-8")
        app = directory / "notes"
        subprocess.run([binary, "--create-exe", project, app], check=True)
        check(weston, [binary, project], "org.example.First", directory)
        check(weston, [app], "org.example.Second", directory)
    print("[PASS] Wayland compositor received each Lua application's ID on both windows")


if __name__ == "__main__":
    main()
