#!/usr/bin/python3
"""Check Explorer exclusions against real Folder View menus on a private bus."""
import json
import atexit
import os
import shutil
from pathlib import Path
import subprocess
import struct
import time
from urllib.parse import unquote, urlparse
import zipfile
import zlib

if os.environ.get("WINIX_DESKTOP_ISOLATED_QA") != "1":
    raise SystemExit("Use tests/run-nested.py with WINIX_DESKTOP_QA_SUITE=menus")
qa = Path(os.environ["WINIX_DESKTOP_QA_DIR"])
desktop = qa / "Desktop"
prefix = "org.kde.plasmashell.WinixDesktop.DesktopPlugin."
managed_names = ["org.winix.Desktop." + name + ".desktop" for name in ["ThisPC", "Home", "Trash", "Settings"]]
input_process = subprocess.Popen([str(Path(__file__).resolve().parents[1] / "work/qa/input/wayland-input"), "pipe"],
                                 stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
atexit.register(input_process.terminate)
def input_events(*tokens):
    input_process.stdin.write(" ".join(tokens) + "\n");input_process.stdin.flush()
    assert input_process.stdout.readline().strip() == "OK"


def call(method, *args):
    return subprocess.check_output(
        ["qdbus6", "org.kde.plasmashell", "/WinixDesktop", prefix + method, *map(str, args)],
        text=True, timeout=8).strip()


def state():
    return json.loads(call("experienceState"))


def wait(predicate, label, timeout=12):
    deadline=time.monotonic()+timeout
    while time.monotonic()<deadline:
        if predicate():
            return
        time.sleep(.1)
    (qa / "failure-state.json").write_text(json.dumps(state(), indent=2))
    (qa / "failure-desktop.json").write_text(call("desktopViewState")+"\n")
    call("capture",qa/"failure-desktop.png","desktop")
    raise AssertionError(label)


def label(action):
    return action["text"].split("\t")[0].replace("&", "").strip()


def open_menu(names, surface, receipt, native_input=False):
    managed = bool(names) and set(names) <= set(managed_names)
    wait(lambda: call("selectTestItems", "|".join(names)) == "true", receipt + " listed",timeout=45)
    if native_input:
        # A model reset can precede Qt Quick's next rendered frame. Grab that
        # frame before querying incubated delegates in the headless compositor.
        call("capture",qa/(receipt+"-layout.png"),"desktop")
        point={}
        def locate_delegate():
            listing=json.loads(call("desktopViewState"))
            display=next((item["name"] for item in listing["items"] if unquote(urlparse(item["url"]).path).split("/")[-1]==names[0]),None)
            point.clear();point.update(listing.get("geometry",{}).get(display,{}))
            return bool(point)
        wait(locate_delegate,receipt+" native delegate ready")
        input_events(f"move:{int(point['globalX'])}:{int(point['globalY'])}","down:273","up:273","wait:150")
    else:
        assert call("showItemMenu") == "true", receipt
    wait(lambda: state().get("menuVisible"), receipt + " opened")
    value = state()
    (qa / (receipt + ".json")).write_text(json.dumps(value, indent=2))
    if os.environ.get("WINIX_DESKTOP_QA_VISUAL_PROBE"):
        input_events("move:1270:5", "wait:60")
        assert call("captureTestMenuTree", qa / "desktop" / receipt) == "true", receipt
    assert value["surface"] == surface, (receipt, value["surface"])
    visible = [a for a in value["menu"] if a["visible"] and not a["separator"]]
    labels = [label(a) for a in visible]
    assert "Properties" == labels[-1], (receipt, labels)
    assert not set(labels) & {"Activities", "Move to New Folder…", "Move to New Folder",
                             "Start a Slideshow", "Start a Slideshow with selected images",
                             "Create New", "New", "Copy To", "Move To"}, (receipt, labels)
    if surface in ["A2", "A5", "A7"]:
        assert not set(labels) & {"Paste", "Open in Terminal"}, (receipt, labels)
    if surface == "A6":
        assert "Paste" not in labels, (receipt, labels)
    if surface == "A4":
        assert "Create shortcut" not in labels, (receipt, labels)
    if surface == "A12":
        assert set(labels) <= {"Restore", "Copy", "Cut", "Delete Permanently", "Copy as path", "Properties"}, (receipt, labels)
        assert "Restore" in labels and "Delete Permanently" in labels, (receipt, labels)
    elif managed:
        assert "Hide" in labels and "Rename" in labels, (receipt, labels)
        assert not set(labels) & {"Open with", "Copy", "Cut", "Duplicate Here", "Compress", "Move to Recycle Bin",
                                 "Delete", "Delete Permanently", "Share", "Assign Tags", "Copy as path", "Shortcut properties"}, (receipt, labels)
        assert sum(label(a) == "Hide" for a in visible) == 1, (receipt, labels)
        assert next(a for a in visible if label(a) == "Hide")["enabled"], receipt
    else:
        assert "Hide" not in labels, (receipt, labels)
        for command in ["Copy", "Cut", "Rename", "Move to Recycle Bin", "Delete Permanently", "Copy as path"]:
            assert command in labels, (receipt, command, labels)
    if surface in ["B12", "C4"]:
        assert not set(labels) & {"Open with", "Compress", "Share", "Assign Tags", "Open as Administrator",
                                 "Duplicate Here", "Create shortcut", "Copy To", "Move To"}, (receipt, labels)
    if not managed and surface in ["A2", "A3", "A4", "A5", "A6", "A7"]:
        assert labels.index("Copy") < labels.index("Cut") < labels.index("Rename"), (receipt, labels)
        if "Compress" in labels:
            assert labels.index("Rename") < labels.index("Compress") < labels.index("Move to Recycle Bin"), (receipt, labels)
        assert "Duplicate Here" in labels, (receipt, labels)
        if surface != "A4":
            assert "Create shortcut" in labels, (receipt, labels)
    return value, visible, labels


for name in ["one.txt", "two.txt", "unknown.fixture", "readonly.txt"]:
    (desktop / name).write_text(name + "\n")
(desktop / "readonly.txt").chmod(0o444)
(desktop / "binary.fixture").write_bytes(b"\x00\x01\x02\xff" * 128)
(desktop / "executable.sh").write_text("#!/bin/sh\nprintf 'fixture\\n'\n")
(desktop / "executable.sh").chmod(0o755)
for name in ["folder-one", "folder-two", "readonly-folder"]:
    (desktop / name).mkdir()
(desktop / "readonly-folder").chmod(0o555)
(desktop / "link-file").symlink_to(desktop / "one.txt")
(desktop / "link-folder").symlink_to(desktop / "folder-one", target_is_directory=True)
(desktop / "link-folder-two").symlink_to(desktop / "folder-two", target_is_directory=True)
(desktop / "link-missing").symlink_to(desktop / "missing-target")
def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
(desktop / "image.png").write_bytes(b"\x89PNG\r\n\x1a\n"
    + chunk(b"IHDR", struct.pack(">IIBBBBB", 1, 1, 8, 6, 0, 0, 0))
    + chunk(b"IDAT", zlib.compress(b"\x00\x7f\x7f\x7f\xff")) + chunk(b"IEND", b""))
(desktop / "image-two.png").write_bytes((desktop / "image.png").read_bytes())
with zipfile.ZipFile(desktop / "archive.zip", "w") as archive:
    archive.writestr("contents.txt", "archive fixture\n")
for name, target in [("file.desktop", (desktop / "one.txt").as_uri()),
                     ("folder.desktop", (desktop / "folder-one").as_uri()),
                     ("url.desktop", "https://example.invalid/"), ("bin.desktop", "trash:/"),
                     (managed_names[1], Path.home().as_uri()), (managed_names[2], "trash:/")]:
    (desktop / name).write_text("[Desktop Entry]\nType=Link\nName=" + name + "\nURL=" + target + "\nIcon=folder\n")
for name, command in [("launcher.desktop", "true"), (managed_names[0], "true --open-this-pc"), (managed_names[3], "systemsettings")]:
    (desktop / name).write_text("[Desktop Entry]\nType=Application\nName=" + name + "\nExec=" + command + "\nIcon=computer\n")
    (desktop / name).chmod(0o755)
cases = [
    ("file", ["one.txt"], "A2"), ("unknown", ["unknown.fixture"], "A2"),
    ("binary", ["binary.fixture"], "A2"), ("executable", ["executable.sh"], "A2"),
    ("image", ["image.png"], "A2"), ("archive", ["archive.zip"], "A2"),
    ("readonly", ["readonly.txt"], "A2"), ("launcher", ["launcher.desktop"], "A2"),
    ("folder", ["folder-one"], "A3"), ("readonly-folder", ["readonly-folder"], "A3"), ("link-file", ["link-file"], "A4"),
    ("link-folder", ["link-folder"], "A4"), ("link-missing", ["link-missing"], "A4"),
    ("file-shortcut", ["file.desktop"], "A2"), ("folder-shortcut", ["folder.desktop"], "A2"),
    ("url-shortcut", ["url.desktop"], "A2"), ("files", ["one.txt", "two.txt"], "A5"),
    ("images", ["image.png", "image-two.png"], "A5"), ("heterogeneous", ["one.txt", "image.png"], "A5"),
    ("folders", ["folder-one", "folder-two"], "A6"),
    ("link-folders", ["link-folder", "link-folder-two"], "A6"),
    ("mixed", ["one.txt", "folder-one"], "A7"),
    ("mixed-shortcuts", ["file.desktop", "folder-one"], "A7"),
    ("this-pc", [managed_names[0]], "B12"), ("recycle-bin", ["bin.desktop"], "A2"),
    ("managed-home", [managed_names[1]], "A4"), ("managed-bin", [managed_names[2]], "C4"),
    ("managed-settings", [managed_names[3]], "A2"), ("managed-all", managed_names, "A5"),
    ("managed-and-file", [managed_names[1], "one.txt"], "A5")]
results = []
helper = None
try:
    for clipboard in [False, True]:
        if clipboard:
            helper = subprocess.Popen([str(Path(os.environ["WINIX_DESKTOP_QA_BUILD"]) / "clipboard-helper")],
                                      stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            def seed():
                result = subprocess.run(["qdbus6", "org.winix.Desktop.QAClipboard", "/Clipboard",
                    "org.winix.Desktop.QAClipboard.seed", str(desktop / "one.txt")], capture_output=True, text=True)
                return result.returncode == 0 and result.stdout.strip() == "true"
            wait(seed, "clipboard owner")
            time.sleep(.3)
        for name, names, surface in cases:
            receipt = name + ("-clipboard" if clipboard else "-empty")
            value, actions, labels = open_menu(names, surface, receipt)
            if name in ["folder", "link-folder"]:
                assert ("Paste" in labels) == clipboard, (receipt, labels)
            if name == "readonly-folder":
                assert "Paste" not in labels, (receipt, labels)
            if name in ["file", "folder", "link-file", "files", "folders", "mixed"] and clipboard:
                assert call("capture", qa / (receipt + ".png"), "") == "true"
            if set(names) <= set(managed_names) and clipboard:
                assert call("capture", qa / (receipt + ".png"), "") == "true"
            call("closeMenu")
            results.append(receipt + ": native classification, exclusions, order and retained operations passed.")
        if os.environ.get("WINIX_DESKTOP_QA_VISUAL_PROBE"):
            assert call("selectTestItems", "") == "true"
            call("inspect")
            assert call("showMenu", 40, 40) == "true"
            wait(lambda: state().get("menuVisible"), "desktop background")
            assert call("captureTestMenuTree", qa / "desktop" / ("background-clipboard" if clipboard else "background-empty")) == "true"
            call("closeMenu")
            manifest = qa / ("reference-clipboard.json" if clipboard else "reference-empty.json")
            manifest.write_text(json.dumps([{"name": name + ("-clipboard" if clipboard else "-empty"),
                "urls": [(desktop / filename).as_uri() for filename in names]} for name, names, surface in cases]
                + [{"name": "background-clipboard" if clipboard else "background-empty", "urls": []}]))
            reference_config = qa / "reference-config"
            reference_config.mkdir(exist_ok=True)
            source_config = Path(os.environ["WINIX_DESKTOP_QA_REFERENCE_CONFIG"])
            for name in ["winixexplorerrc", "kdeglobals", "mimeapps.list", "kservicemenurc"]:
                if name != "winixexplorerrc" and (qa / "config" / name).exists():
                    shutil.copy2(qa / "config" / name, reference_config / name)
                elif (source_config / name).exists():
                    shutil.copy2(source_config / name, reference_config / name)
            colors = reference_config / "winixexplorer-appearancerc"
            colors.write_text("[Appearance]\nMode=" + ("System" if os.environ.get("WINIX_DESKTOP_QA_SYSTEM") == "1" else "Dark") + "\n")
            env = dict(os.environ, XDG_CONFIG_HOME=str(reference_config), XDG_CACHE_HOME=str(qa / "reference-cache"), WINIX_COLOR_CONFIG=str(colors),
                QT_PLUGIN_PATH=os.environ["WINIX_DESKTOP_QA_REFERENCE_PLUGINS"])
            # Different app configurations must not rebuild the same sycoca DB
            # concurrently; that briefly produces empty application offers.
            subprocess.run(["kbuildsycoca6", "--noincremental"], env=env, check=True, timeout=30)
            subprocess.run([os.environ["WINIX_DESKTOP_QA_VISUAL_PROBE"], str(manifest), str(qa / "explorer"),
                str(desktop)], env=env, check=True, timeout=90)
    if os.environ.get("WINIX_DESKTOP_QA_VISUAL_PROBE"):
        # Exercise the new folder-window and tab commands in this private bus.
        profile = qa / "data/winixexplorer-dev/config"
        profile.mkdir(parents=True, exist_ok=True)
        shutil.copy2(reference_config / "winixexplorerrc", profile / "winixexplorerrc")
        def managers():
            listed = subprocess.check_output(["qdbus6", "org.freedesktop.DBus", "/", "org.freedesktop.DBus.ListNames"], text=True)
            return [name for name in listed.splitlines() if name.startswith(("org.winix.winixexplorer-", "org.winix.winixexplorer.kdbus-"))]
        open_menu(["folder-one"], "A3", "navigate-window")
        assert call("triggerItemCommand", "open window") == "true"
        wait(lambda: bool(managers()), "native file-manager window")
        manager = managers()[0]
        def opened(path):
            answer = subprocess.run(["qdbus6", manager, "/winixexplorer/WinixExplorer_1",
                "org.winix.Explorer.MainWindow.isUrlOpen", path.as_uri()], capture_output=True, text=True)
            return answer.returncode == 0 and answer.stdout.strip() == "true"
        wait(lambda: opened(desktop / "folder-one"), "new window opened selected folder")
        open_menu(["folder-two"], "A3", "navigate-tab")
        assert call("triggerItemCommand", "open tab") == "true"
        wait(lambda: opened(desktop / "folder-two"), "new tab opened in existing native window")
        assert managers() == [manager]
        subprocess.run(["qdbus6", manager, "/winixexplorer/WinixExplorer_1", "org.winix.Explorer.MainWindow.quit"], check=True)
        wait(lambda: not managers(), "private file-manager window closed")
        results.append("Open in New Window and Open in New Tab opened the selected folders in the actual native file manager.")
        subprocess.run(["qdbus6", "org.winix.Desktop.QAClipboard", "/Clipboard", "org.winix.Desktop.QAClipboard.setText", "paste fixture"], check=True)
        open_menu(["one.txt"], "A2", "before-rename")
        assert call("triggerItemCommand", "rename") == "true"
        wait(lambda: state().get("editorVisible"), "native rename editor")
        assert call("testEditorMenu", "true") == "true"
        wait(lambda: state().get("surface") == "A14" and state().get("menuVisible"), "rename menu")
        assert call("captureTestMenuTree", qa / "desktop" / "rename") == "true"
        call("closeMenu");assert call("testEditorMenu", "false") == "true"
        for name, filename in [("drop-file", "one.txt"), ("drop-folder", "folder-two")]:
            assert call("showTestDropMenu", desktop / filename, desktop / "folder-one") == "true"
            wait(lambda: state().get("surface") == "F1" and state().get("menuVisible"), name)
            assert call("captureTestMenuTree", qa / "desktop" / name) == "true"
            assert call("triggerItemCommand", "cancel") == "true"
        manifest = qa / "reference-edit-drop.json"
        manifest.write_text(json.dumps([{"name": "rename", "kind": "rename", "urls": [(desktop / "one.txt").as_uri()]},
            *[{"name": name, "kind": "drop", "urls": [(desktop / filename).as_uri()], "destination": (desktop / "folder-one").as_uri()}
              for name, filename in [("drop-file", "one.txt"), ("drop-folder", "folder-two")]]]))
        subprocess.run([os.environ["WINIX_DESKTOP_QA_VISUAL_PROBE"], str(manifest), str(qa / "explorer"), str(desktop)], env=env, check=True, timeout=30)
        subprocess.run(["qdbus6", "org.winix.Desktop.QAClipboard", "/Clipboard", "org.winix.Desktop.QAClipboard.seed", str(desktop / "one.txt")], check=True)
        time.sleep(.2)
    # Exercise the retained single-folder Paste callback after removing Paste
    # from all multiple selections. It must target the selected folder.
    open_menu(["folder-one"], "A3", "folder-paste")
    assert call("triggerItemCommand", "paste") == "true"
    wait(lambda: (desktop / "folder-one/one.txt").exists(), "paste into selected folder")
    assert (desktop / "folder-one/one.txt").read_bytes() == (desktop / "one.txt").read_bytes()
    assert not (desktop / "one - Copy.txt").exists()
    results.append("The retained single-folder Paste copied through KIO into that folder and preserved source bytes.")
    # Use the actual native move-to-Trash action, then inspect all five Trash
    # selection shapes. Every action must address the trashed items.
    for name in ["trash-one.txt", "trash-two.txt"]:
        (desktop / name).write_text("restore contents\n")
    for name in ["trash-folder-one", "trash-folder-two"]:
        (desktop / name).mkdir()
    trashed = ["trash-one.txt", "trash-two.txt", "trash-folder-one", "trash-folder-two"]
    open_menu(trashed, "A7", "before-trash")
    assert call("triggerItemCommand", "movetotrash") == "true"
    wait(lambda: all(not (desktop / name).exists() for name in trashed), "native move to Trash")
    assert call("setTestDirectory", "trash:/") == "true"
    wait(lambda: len(json.loads(call("desktopViewState")).get("items", [])) >= 4, "Trash listing")
    listed = json.loads(call("desktopViewState"))["items"]
    names = {item["name"]: unquote(urlparse(item["url"]).path).split("/")[-1] for item in listed}
    trash_reference = []
    for receipt, selection in [("trash-file", trashed[:1]), ("trash-folder", trashed[2:3]),
                               ("trash-files", trashed[:2]), ("trash-folders", trashed[2:]),
                               ("trash-mixed", [trashed[0], trashed[2]])]:
        open_menu([names[name] for name in selection], "A12", receipt)
        call("closeMenu")
        trash_reference.append({"name": receipt, "urls": [next(item["url"] for item in listed if item["name"] == name) for name in selection]})
        results.append(receipt + ": Restore/clipboard/permanent-delete-only profile passed.")
    if os.environ.get("WINIX_DESKTOP_QA_VISUAL_PROBE"):
        manifest = qa / "reference-trash.json"
        manifest.write_text(json.dumps(trash_reference))
        subprocess.run([os.environ["WINIX_DESKTOP_QA_VISUAL_PROBE"], str(manifest), str(qa / "explorer"), "trash:/"], env=env, check=True, timeout=90)
    open_menu([names[trashed[0]]], "A12", "trash-cut", native_input=True)
    trash_name = names[trashed[0]]
    # KIO prefixes the worker URL with its trash ID; the on-disk info name omits it.
    info_name = trash_name.split("-", 1)[1] if trash_name.split("-", 1)[0].isdigit() else trash_name
    cut_info = qa / "data/Trash/info" / (info_name + ".trashinfo")
    assert cut_info.exists()
    point=state()["menuPoints"]["cut"]
    input_events(f"move:{point[0]}:{point[1]}","down:272","up:272","wait:200")
    wait(lambda:not state().get("menuVisible"),"native Cut clicked")
    clipboard_state = subprocess.check_output(["qdbus6", "org.winix.Desktop.QAClipboard", "/Clipboard", "org.winix.Desktop.QAClipboard.state"], text=True)
    (qa / "trash-cut-clipboard.json").write_text(clipboard_state)
    assert json.loads(clipboard_state)["cut"] == "1", clipboard_state
    # Native KIO publishes local URLs for other applications and preserves
    # virtual worker URLs in KDE's MIME format. Check the KDE interpretation;
    # the following real paste must also remove the corresponding trashinfo.
    assert all(url.startswith("trash:/") for url in json.loads(clipboard_state)["kdeUrls"]), clipboard_state
    assert call("setTestDirectory", "desktop:/") == "true"
    open_menu(["folder-one"], "A3", "trash-cut-paste", native_input=True)
    point=state()["menuPoints"]["paste"]
    input_events(f"move:{point[0]}:{point[1]}","down:272","up:272","wait:200")
    (qa / "trash-paste-state.json").write_text(json.dumps(state(), indent=2))
    (qa / "trash-paste-clipboard.json").write_text(subprocess.check_output(["qdbus6", "org.winix.Desktop.QAClipboard", "/Clipboard", "org.winix.Desktop.QAClipboard.state"], text=True))
    wait(lambda: (desktop / "folder-one" / trashed[0]).is_file() and
         (desktop / "folder-one" / trashed[0]).read_text()=="restore contents\n", "cut from Trash through native KIO Paste")
    assert (desktop / "folder-one" / trashed[0]).read_text() == "restore contents\n"
    assert not (qa / "data/Trash/files" / info_name).exists(), "Cut/Paste must move, rather than copy, the native source"
    wait(lambda: not cut_info.exists(), "Cut/Paste removed the native Trash metadata")
    names.pop(trashed.pop(0))
    assert call("setTestDirectory", "trash:/") == "true"
    wait(lambda: all(item["name"] != info_name for item in json.loads(call("desktopViewState"))["items"]), "moved item no longer listed in Trash")
    results.append("Trash Cut/Paste moved the item through native KIO and preserved its contents.")
    open_menu(list(names.values()), "A12", "restore-all")
    assert call("triggerItemCommand", "restore") == "true"
    wait(lambda: all((desktop / name).exists() for name in trashed), "native Restore")
    assert (desktop / "trash-two.txt").read_text() == "restore contents\n"
    results.append("Native Restore recovered the full selection and original file contents.")
    assert call("setTestDirectory", "desktop:/") == "true"
    # Hide must use KDE's permanent removal, with cancellation, rather than
    # unlinking a link target or adding the shortcut to the Recycle Bin.
    subprocess.run(["kwriteconfig6", "--file", "kiorc", "--group", "Confirmations", "--key", "ConfirmDelete", "true"], check=True)
    def dialogs():
        return json.loads(call("dialogs"))
    sentinel = Path.home() / "preserve-home.txt"
    sentinel.write_text("Home target must survive Hide.\n")
    trash = qa / "data/Trash"
    def trash_manifest():
        return {str(path.relative_to(trash)): path.read_bytes().hex() for path in trash.rglob("*") if path.is_file()}
    trash_before = trash_manifest()
    for name, surface in zip(managed_names, ["B12", "A4", "C4", "A2"]):
        original = (desktop / name).read_bytes()
        open_menu([name], surface, "hide-cancel-" + name)
        assert call("triggerItemCommand", "hide") == "true"
        wait(lambda: bool(dialogs()), "native Hide confirmation")
        (qa / ("confirm-" + name + ".json")).write_text(json.dumps(dialogs(), indent=2))
        input_events("kd:1", "ku:1")
        wait(lambda: not dialogs(), "Hide canceled")
        assert (desktop / name).read_bytes() == original
        open_menu([name], surface, "hide-confirm-" + name)
        assert call("triggerItemCommand", "hide") == "true"
        wait(lambda: bool(dialogs()), "second native Hide confirmation")
        time.sleep(.5)  # Let the compositor place and expose the new dialog.
        assert call("capture", qa / ("confirm-" + name + ".png"), "dialog") == "true"
        assert any(button["text"].replace("&", "") == "Delete Permanently"
                   for dialog in dialogs() for button in dialog["buttons"])
        input_events("kd:28", "ku:28")  # Activate the focused native Delete Permanently button.
        wait(lambda: not (desktop / name).exists(), "Hide permanently removes shortcut " + name)
        wait(lambda: not dialogs(), "Hide confirmation closed")
        assert sentinel.read_text() == "Home target must survive Hide.\n"
        assert (desktop / "one.txt").read_text() == "one.txt\n"
        assert trash_manifest() == trash_before, "Hide must bypass the Recycle Bin"
        results.append(name + ": Hide cancellation preserves bytes; confirmation permanently removes only the shortcut.")
    input_process.terminate();input_process.wait(timeout=5)
finally:
    if helper:
        helper.terminate()
        helper.wait(timeout=5)
(qa / "results.json").write_text(json.dumps(results, indent=2) + "\n")
print("Passed:", len(results), "menu/callback checks")
