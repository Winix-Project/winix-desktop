#!/usr/bin/python3
"""Exercise the opt-in diagnostics against the actual desktop plugin.

The plugin must be active in Plasma with WINIX_DESKTOP_DIAGNOSTICS=1.
Creates uniquely named disposable desktop items and restores the clipboard.
"""
import json
from pathlib import Path
import subprocess
import time
import uuid
import zipfile
import os

if os.environ.get("WINIX_DESKTOP_ISOLATED_QA")!="1":
    raise SystemExit("Run tests/run-nested.py to use an isolated desktop session.")

root=Path(__file__).resolve().parents[1]
qa=Path(os.environ.get("WINIX_DESKTOP_QA_DIR",str(root/"work/qa/native")))
qa.mkdir(parents=True,exist_ok=True)
interface="org.kde.plasmashell.WinixDesktop.DesktopPlugin"
def call(method,*args):
    return subprocess.check_output(["qdbus6","org.kde.plasmashell","/WinixDesktop",interface+"."+method,*map(str,args)],text=True,timeout=8).strip()
def clipboard(method,*args):
    return subprocess.check_output(["qdbus6","org.winix.Desktop.QAClipboard","/Clipboard", "org.winix.Desktop.QAClipboard."+method,*map(str,args)],text=True,timeout=8).strip()
def inventory():
    return json.loads(call("inspect"))
def wait_for(predicate,label):
    deadline=time.monotonic()+12
    while time.monotonic()<deadline:
        if predicate():return
        time.sleep(.1)
    (qa/'failed-legacy-check.json').write_text(json.dumps({'check':label,'dialogs':json.loads(call('dialogs')),'experience':json.loads(call('experienceState')),'desktop':json.loads(call('desktopViewState'))},indent=2))
    raise AssertionError(label)
def enabled(id):
    return next(a["enabled"] for a in inventory() if a["id"]==id)
def view_state():return json.loads(call("desktopViewState"))
def view_action(id):return next(a for a in inventory()[0]["children"] if a["id"]==id)
# The isolated runner writes this exact XDG desktop path. Use the fixture
# directly instead of requiring a second distribution helper in a minimal SDK.
desktop=qa/"Desktop"
token="Winix-Desktop-QA-"+uuid.uuid4().hex[:10]
source=qa/(token+"-paste.txt")
destination=desktop/source.name
source.write_text("Independent Winix Desktop native paste verification.\n")
created=[]
results=[]
helper=subprocess.Popen([str(Path(os.environ.get("WINIX_DESKTOP_QA_BUILD",str(root/"work/build")))/"clipboard-helper")],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
time.sleep(.5)
try:
    call("closeMenu")
    rows=inventory()
    (qa/"inventory.json").write_text(json.dumps(rows,indent=2)+"\n")
    assert [a["id"] if not a["separator"] else "|" for a in rows]==[
        "view","sort","refresh","|","paste","undo","terminal","|","new","|","display","personalise","|","edit"]
    assert sum(a["showIcon"] for a in rows)==2
    assert "Sort By" not in [a["text"] for a in rows[0]["children"]]
    view=rows[0]["children"]
    expected=["view.size."+str(i) for i in range(7)]+["|","view.arrange.horizontal","view.arrange.vertical","|","view.align.left","view.align.right","|","view.previews","view.locked","view.icons"]
    assert ["|" if a["separator"] else a["id"] for a in view]==expected
    assert not any("children" in a for a in view)
    assert all(a["showIcon"] and a["hasIcon"] for a in rows[8]["children"] if not a["separator"])
    new_items = [a for a in rows[8]["children"] if not a["separator"]]
    assert new_items[0]["iconName"] == "folder"
    assert new_items[1]["iconName"] == "text-plain"
    # Native templates retain theme icons; the three Office templates use bundled art.
    assert [a["text"] for a in new_items[2:5]] == ["Word Document (.docx)", "PowerPoint Presentation (.pptx)", "Excel Worksheet (.xlsx)"]
    assert all(not a["iconName"] for a in new_items[2:5])
    wait_for(lambda:view_state()["supported"],"native Folder View bridge")
    if not view_action("view.icons")["checked"]:assert call("activate","view.icons")=="true"
    for size in range(7):
        assert call("activate","view.size."+str(size))=="true"
        wait_for(lambda:view_state()["iconSize"]==size,"real icon size "+str(size))
    assert call("activate","view.size.3")=="true"
    for mode,arrangement,flow in [("vertical",1,"FlowTopToBottom"),("horizontal",0,"FlowLeftToRight")]:
        before_alignment=view_state()["alignment"]
        assert call("activate","view.arrange."+mode)=="true"
        wait_for(lambda:view_state()["arrangement"]==arrangement,"real arrangement "+mode)
        assert view_state()["alignment"]==before_alignment
        assert view_state()["view.flow"]==flow
        assert view_action("view.arrange."+mode)["checked"]
        for side,direction in [("right",1),("left",0)]:
            assert call("activate","view.align."+side)=="true"
            wait_for(lambda:view_state()["alignment"]==direction,"real alignment "+side)
            assert view_state()["arrangement"]==arrangement and view_state()["view.flow"]==flow
            assert view_state()["view.layoutDirection"]==("RightToLeft" if direction else "LeftToRight")
            assert view_action("view.align."+side)["checked"]
    for id,key in [("view.previews","previews"),("view.locked","locked")]:
        before=view_action(id)["checked"]
        for desired in [not before,before]:
            assert call("activate",id)=="true"
            wait_for(lambda:view_action(id)["checked"]==desired,"native toggle "+id)
            wait_for(lambda:view_state()[key]==desired,"persisted native toggle "+key)
    results.append("All seven native icon sizes, horizontal/vertical arrangement with independent left/right alignment, previews and lock callbacks passed.")
    clipboard("seed",source)
    subprocess.run(["qdbus6","org.kde.KWin","/KWin","org.kde.KWin.showDesktop","true"],check=True)
    subprocess.run([str(root/"work/qa/input/wayland-input"),"700","250","273"],check=True)
    wait_for(lambda:enabled("paste"),"native Paste enabled")
    assert call("activate","paste")=="true"
    wait_for(destination.exists,"native paste result")
    assert destination.read_bytes()==source.read_bytes()
    wait_for(lambda:enabled("undo"),"native Undo enabled")
    assert call("activate","undo")=="true"
    wait_for(lambda: not destination.exists() or (call("confirmTestItem",destination.name)=="true" and not destination.exists()),"native paste undone")
    assert source.exists()
    results.append("Native copy/paste, enabled states and Undo passed; source retained.")
    clipboard("restore")
    helper.wait(timeout=5)
    for index,suffix,member in [(0,"",None),(2,".txt",None),(3,".docx","word/document.xml"),
                                (4,".pptx","ppt/presentation.xml"),(5,".xlsx","xl/workbook.xml")]:
        name=token+str(index)+suffix
        path=desktop/name
        assert not path.exists()
        before_creation=set(desktop.iterdir())
        created.append(path)
        inventory()
        assert call("createTestItem",index,name)=="true"
        wait_for(path.exists,"native New created "+name)
        if index==0:assert path.is_dir()
        elif member:
            with zipfile.ZipFile(path) as archive:assert member in archive.namelist()
        else:assert path.is_file()
        if json.loads(call('experienceState'))['inlineNaming']:
            wait_for(lambda:'Rename' in json.loads(call('experienceState'))['undoText'],'native rename Undo recorded')
        wait_for(lambda:enabled("undo"),"New undo enabled")
        assert call("activate","undo")=="true"
        wait_for(lambda:not path.exists() or (call("confirmTestItem",name)=="true" and not path.exists()),"New undo "+name)
        # Inline naming records creation and the subsequent native rename as
        # distinct KDE jobs. Undo rename first, then undo the default creation.
        defaults=set(desktop.iterdir())-before_creation
        if defaults:
            assert len(defaults)==1,defaults
            assert call("activate","undo")=="true"
            wait_for(lambda:all(not p.exists() or (call("confirmTestItem",p.name)=="true" and not p.exists()) for p in defaults),"New default creation undo "+name)
        results.append("Native New and Undo passed: "+("folder" if index==0 else suffix))
    visibility_files=[desktop/(token+"-visibility-"+str(i)+".txt") for i in range(3)]
    for i,path in enumerate(visibility_files):path.write_text("Visible fixture "+str(i));created.append(path)
    wait_for(lambda:view_state().get("modelRows",0)==len(visibility_files),"desktop fixtures listed")
    before=view_state()
    call("closeMenu")
    assert call("capture",qa/"desktop-icons-shown.png","desktop")=="true"
    assert call("activate","view.icons")=="true"
    wait_for(lambda:not view_state()["view.visible"],"desktop icons hidden")
    hidden=view_state()
    assert hidden["modelRows"]==before["modelRows"]
    assert [hidden[k] for k in ["filterMode","filterPattern","filterMimeTypes"]]==[before[k] for k in ["filterMode","filterPattern","filterMimeTypes"]]
    assert all(p.read_text()=="Visible fixture "+str(i) for i,p in enumerate(visibility_files))
    assert call("capture",qa/"desktop-icons-hidden.png","desktop")=="true"
    subprocess.run([str(root/"work/qa/input/wayland-input"),"700","250","273"],check=True)
    wait_for(lambda:view_state()["menuVisible"],"native context menu remains accessible with icons hidden")
    call("closeMenu")
    assert call("activate","view.icons")=="true"
    wait_for(lambda:view_state()["view.visible"],"desktop icons restored")
    results.append("Show Desktop Icons hides/restores the actual view, retaining model rows, filters and file contents.")
    for i in range(6):assert call("showMenu",700,250)=="true"
    for id in ["","view","sort","new"]:
        assert call("capture",qa/("menu-"+(id or "root")+".png"),id)=="true"
    call("closeMenu")
    assert call("activate","view.icons")=="true" # leave hidden for restart-persistence check
    subprocess.run(["qdbus6","org.kde.KWin","/KWin","org.kde.KWin.showDesktop","false"],check=True)
    (qa/"results.json").write_text(json.dumps(results,indent=2)+"\n")
    print("\n".join(results))
except Exception:
    (qa/"failed-view-state.json").write_text(call("desktopViewState")+"\n")
    (qa/"failed-dialogs.json").write_text(call("dialogs")+"\n")
    call("capture",qa/"failed-dialog.png","dialog")
    (qa/"partial-results.json").write_text(json.dumps(results,indent=2)+"\n")
    raise
finally:
    if helper.poll() is None:
        clipboard("restore")
        helper.wait(timeout=5)
    call("closeMenu")
    for path in [destination,*created]:
        if path.is_dir():path.rmdir()
        else:path.unlink(missing_ok=True)
