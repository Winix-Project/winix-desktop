#!/usr/bin/python3
"""Regress native folder previews and item tooltips using isolated Wayland input."""
import json, os, subprocess, time
import shutil
from pathlib import Path

if os.environ.get('WINIX_DESKTOP_ISOLATED_QA') != '1':
    raise SystemExit('Use tests/run-nested.py with WINIX_DESKTOP_QA_SUITE=no-popups')
root=Path(__file__).resolve().parents[1]
qa=Path(os.environ['WINIX_DESKTOP_QA_DIR'])
desktop=qa/'Desktop'
command=['qdbus6','org.kde.plasmashell','/WinixDesktop','org.kde.plasmashell.WinixDesktop.DesktopPlugin.']
def call(method,*args):
    return subprocess.check_output([*command[:-1],command[-1]+method,*map(str,args)],text=True,timeout=8).strip()
def state():return json.loads(call('experienceState'))
def wait(predicate,label):
    for _ in range(100):
        if predicate():return
        time.sleep(.1)
    (qa/'failure.json').write_text(json.dumps(state(),indent=2))
    raise AssertionError(label)
input_process=subprocess.Popen([str(root/'work/qa/input/wayland-input'),'pipe'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
def events(*tokens):
    input_process.stdin.write(' '.join(tokens)+'\n');input_process.stdin.flush()
    assert input_process.stdout.readline().strip()=='OK'
def row(name):return next((v for v in state()['hoverButtons'] if v['name']==name),None)
try:
    for name in ['folder-one','folder-two']:(desktop/name).mkdir(exist_ok=True)
    (desktop/'one.txt').write_text('preserve native selection\n')
    long_names=['New Word Document with a deliberately long truncated name.docx',
                'New Excel Worksheet with a deliberately long truncated name.xlsx']
    for name,template in zip(long_names,['blank.docx','blank.xlsx']):
        shutil.copy2(root/'resources/templates'/template,desktop/name)
    (desktop/'shortcut.desktop').write_text('[Desktop Entry]\nType=Link\nName=Shortcut\nURL=file:///tmp\nIcon=folder\n')
    wait(lambda:len(json.loads(call('desktopViewState')).get('geometry',{}))>=6,'fixtures listed')
    results=[]
    for name in ['folder-one','folder-two']:
        point=json.loads(call('desktopViewState'))['geometry'][name]
        for _ in range(3):
            events('move:1100:600',f"move:{point['globalX']}:{point['globalY']}",'wait:350')
            wait(lambda:row(name) and row(name)['present'],'native lazy arrow created for '+name)
            value=row(name)
            assert not value['visible'] and not value['enabled'] and not value['popup'],value
        call('capture',qa/(name+'-hover.png'),'desktop')
        # Press/release the former arrow corner. It must behave like the normal
        # item area and cannot acquire a green button or open a folder preview.
        events(f"move:{int(value['x'])}:{int(value['y'])}",'down:272','wait:200')
        call('capture',qa/(name+'-pressed.png'),'desktop')
        assert not row(name)['visible'] and not row(name)['enabled']
        events('up:272','wait:300')
        assert not any(v['popup'] for v in state()['hoverButtons'])
        assert state()['selectedCount']==1,state()['selectedCount']
        results.append(name+': repeated hover and press/release show no arrow, no active hit target and no preview; ordinary selection works.')
    for index,name in enumerate(['one.txt',*long_names,'folder-one','Shortcut']):
        point=json.loads(call('desktopViewState'))['geometry'][name]
        for cycle in range(2):
            events('move:1100:600','wait:150',f"move:{point['globalX']}:{point['globalY']}",'wait:1600')
            value=row(name)
            assert value['toolTipPresent'] and value['containsMouse'],value
            assert not value['toolTipActive'] and not value['popup'],value
            if name in long_names:assert value['labelTruncated'],value
        call('capture',qa/('item-'+str(index)+'-no-tooltip.png'),'desktop')
        results.append(name+': repeated real hover beyond the tooltip delay has no tooltip; native hover tracking remains enabled.')
    assert call('showItemMenu')=='true'
    wait(lambda:state()['menuVisible'],'ordinary item context menu')
    call('closeMenu')
    assert (desktop/'one.txt').read_text()=='preserve native selection\n'
    (qa/'results.json').write_text(json.dumps(results+['Normal context menu and file contents retained.'],indent=2)+'\n')
finally:
    input_process.terminate();input_process.wait(timeout=5)
