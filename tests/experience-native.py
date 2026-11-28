#!/usr/bin/python3
"""Real Plasma/KIO menus, inline naming and same-directory paste, private bus only."""
import json, os, subprocess, time, zipfile, atexit
from urllib.parse import unquote,urlparse
from pathlib import Path
if os.environ.get('WINIX_DESKTOP_ISOLATED_QA') != '1':
    raise SystemExit('Use tests/run-nested.py with WINIX_DESKTOP_QA_SUITE=experience')
root=Path(__file__).resolve().parents[1]
qa=Path(os.environ['WINIX_DESKTOP_QA_DIR'])
desktop=qa/'Desktop'
command=['qdbus6','org.kde.plasmashell','/WinixDesktop','org.kde.plasmashell.WinixDesktop.DesktopPlugin.']
def call(method,*args):
    return subprocess.check_output([*command[:-1],command[-1]+method,*map(str,args)],text=True,timeout=20).strip()
def state():return json.loads(call('experienceState'))
def wait(predicate,label,timeout=12):
    deadline=time.monotonic()+timeout
    while time.monotonic()<deadline:
        if predicate():return
        time.sleep(.1)
    (qa/'failure-state.json').write_text(json.dumps(state(),indent=2))
    (qa/'failure-desktop.json').write_text(call('desktopViewState')+'\n')
    (qa/'failure-dialogs.json').write_text(call('dialogs')+'\n')
    debug=qa/'kwin-debug.js'
    debug.write_text('print("WINIX_WINDOWS " + JSON.stringify(workspace.stackingOrder.map(w => ({caption:w.caption,resourceClass:String(w.resourceClass),desktop:w.desktopWindow,visible:w.readyForPainting,minimized:w.minimized,geometry:w.frameGeometry}))));')
    script=subprocess.check_output(['qdbus6','org.kde.KWin','/Scripting','org.kde.kwin.Scripting.loadScript',str(debug),'winix-debug'],text=True).strip()
    subprocess.run(['qdbus6','org.kde.KWin','/Scripting/Script'+script,'org.kde.kwin.Script.run'],check=False)
    raise AssertionError(label)
input_process=subprocess.Popen([str(root/'work/qa/input/wayland-input'),'pipe'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
atexit.register(input_process.terminate)
def input_events(*tokens):
    input_process.stdin.write(' '.join(tokens)+'\n');input_process.stdin.flush()
    assert input_process.stdout.readline().strip()=='OK'
def key(code):input_events(f'kd:{code}',f'ku:{code}')
def click(x,y,button=272):input_events(f'move:{x-2}:{y-2}',f'move:{x}:{y}',f'down:{button}',f'up:{button}','wait:150')
def open_new(index):
    call('closeMenu')
    click(1100,600,273)
    wait(lambda:state().get('menuVisible'),'background menu')
    choices=[a for a in state()['menu'] if not a['separator'] and a['enabled'] and a['visible']]
    row=next(i for i,a in enumerate(choices) if a['id']=='new')
    rows=choices[row]['children']
    (qa/('new-menu-'+str(index)+'.json')).write_text(json.dumps(choices[row],indent=2))
    key(102)
    for _ in range(row):key(108)
    key(106)
    wait(lambda:state().get('newVisible'),'New submenu')
    row=sum(not a['separator'] and a['enabled'] and a['visible'] for a in rows[:index])
    key(102)
    for _ in range(row):key(108)
    key(28)
results=[]
for name in ['one.txt','two.txt']:(desktop/name).write_text(name+'\n')
for name in ['folder-one','folder-two']:(desktop/name).mkdir(exist_ok=True)
(desktop/'link').symlink_to(desktop/'one.txt')
(desktop/'org.winix.Desktop.ThisPC.desktop').write_text('[Desktop Entry]\nType=Application\nName=This PC\nExec=true --open-this-pc\nIcon=computer\n')
(desktop/'org.winix.Desktop.ThisPC.desktop').chmod(0o755)
(desktop/'bin.desktop').write_text('[Desktop Entry]\nType=Link\nName=Recycle Bin\nURL=trash:/\nIcon=user-trash\n')
(qa/'initial-desktop.json').write_text(call('desktopViewState')+'\n')
wait(lambda:json.loads(call('desktopViewState')).get('modelRows',0)>=7,'fixtures listed',timeout=45)
for names,surface in [(['one.txt'],'A2'),(['one.txt','two.txt'],'A5'),(['folder-one'],'A3'),(['folder-one','folder-two'],'A6'),(['one.txt','folder-one'],'A7'),(['link'],'A4'),(['org.winix.Desktop.ThisPC.desktop'],'B12'),(['bin.desktop'],'A2')]:
    assert call('selectTestItems','|'.join(names))=='true',names
    wait(lambda:state().get('surfaceDetected')==surface,'native selection '+str(names))
    listing=json.loads(call('desktopViewState'))
    (qa/('before-'+surface+'.json')).write_text(json.dumps({'requested':names,'desktop':listing,'experience':state()},indent=2))
    display=next(item['name'] for item in listing['items'] if unquote(urlparse(item['url']).path).split('/')[-1]==names[0])
    point=listing['geometry'][display]
    click(point['globalX'],point['globalY'],273)
    wait(lambda:state().get('menuVisible') and state().get('surface')==surface,'item menu opened '+str(names))
    value=state()
    assert value['surface']==surface,value
    menu=value['menu']; assert any(a['text'].replace('&','')=='Properties' for a in menu),value
    assert all(not a['showIcon'] for a in menu)
    for submenu in menu:
        for action in submenu.get('children',[]):
            if action['id']=='openwith':assert action['showIcon'] and action['hasIcon'],action
    (qa/(surface+'-menu.json')).write_text(json.dumps(value,indent=2))
    assert call('capture',qa/(surface+'-menu.png'),'')=='true'
    call('closeMenu');time.sleep(.15)
results.append('Native file/folder/symlink/mixed/This PC/Recycle Bin menus classified, styled and opened.')
assert call('selectTestItems','folder-one')=='true'
click(1100,600,273)
wait(lambda:state().get('menuVisible') and state().get('surface')=='A1','native desktop background menu')
assert state().get('selectedCount')==0,'Blank-area context menu must clear the previous folder selection'
call('closeMenu');time.sleep(.15)
if os.environ.get('WINIX_DESKTOP_QA_MENUS_ONLY')=='1':
    (qa/'results.json').write_text(json.dumps(results,indent=2)+'\n')
    raise SystemExit(0)
call('selectTestItems','')
click(800,500)
for index,default,final in [(0,'New folder','named-folder'),(2,'New Text Document.txt','named-text.txt'),(3,'New Word Document.docx','named-word.docx'),(4,'New PowerPoint Presentation.pptx','named-slides.pptx'),(5,'New Excel Worksheet.xlsx','named-sheet.xlsx')]:
    if index==0:open_new(index)
    else:assert call('startTestCreation',index)=='true'
    wait(lambda:(desktop/default).exists(),'created default '+default)
    wait(lambda:state().get('editorVisible'),'inline editor '+default)
    if index==0:wait(lambda:state().get('textFocus') and state().get('windowActive'),'automatic keyboard focus '+default)
    else:
        point=state();click(point['editorX'],point['editorY'])
    assert json.loads(call('dialogs'))==[],call('dialogs')
    call('capture',qa/('rename-'+str(index)+'.png'),'desktop')
    if index==0:
        point=state();click(point['editorX'],point['editorY'],273)
        wait(lambda:state().get('surface')=='A14' and state().get('menuVisible'),'native name text menu')
        call('capture',qa/'A14-menu.png','')
        assert call('triggerItemCommand','copy')=='true'
        wait(lambda:call('testClipboardText')=='New folder','name editor Copy command')
    assert call('setTestEditorText',final)=='true'
    key(28)
    wait(lambda:(desktop/final).exists(),'rename committed '+final)
    wait(lambda:not state().get('editorVisible'),'editor closed')
    assert not (desktop/default).exists()
    input_events('wait:500')
for filename in ['named-word.docx','named-slides.pptx','named-sheet.xlsx']:
    with zipfile.ZipFile(desktop/filename) as archive:assert archive.testzip() is None
results.append('Folder, text and all Office formats create without dialogs and commit native inline rename.')
assert call('startTestCreation',2)=='true'
wait(lambda:state().get('editorVisible'),'Escape fixture')
point=state();click(point['editorX'],point['editorY'])
key(1)
wait(lambda:not state().get('editorVisible'),'Escape closes editor')
assert (desktop/'New Text Document.txt').exists()
results.append('Escape preserves the already-created default item.')
click(800,500)
assert call('selectTestItems','one.txt|two.txt')=='true'
key(60)
wait(lambda:any(d['class']=='KIO::RenameFileDialog' for d in json.loads(call('dialogs'))),'batch rename dialog for multiple selection')
assert not state().get('editorVisible')
call('capture',qa/'batch-rename.png','dialog')
input_events('kd:29','kd:30','ku:30','ku:29')
for code in [48,30,20,46,35,12]:key(code)
input_events('kd:42','kd:4','ku:4','ku:42')
(qa/'batch-rename-input.json').write_text(call('dialogs')+'\n')
call('capture',qa/'batch-rename-input.png','dialog')
key(28)
wait(lambda:len(list(desktop.glob('batch-*.txt')))==2,'batch rename completed')
batch_files=sorted(desktop.glob('batch-*.txt'))
# KF6 releases differ in their native zero-padding default (1 versus 01).
assert sorted(int(path.stem.removeprefix('batch-')) for path in batch_files)==[1,2]
assert sorted(path.read_text() for path in batch_files)==['one.txt\n','two.txt\n']
assert not (desktop/'one.txt').exists() and not (desktop/'two.txt').exists()
# Restore fixture names for the following menu and drag tests.
batch_names=[path.name for path in batch_files]
for path in batch_files:path.rename(desktop/path.read_text().strip())
wait(lambda:all(item['name'] not in batch_names for item in json.loads(call('desktopViewState'))['items']),'restored batch fixtures listed')
assert call('selectTestItems','one.txt|two.txt')=='true'
assert call('showItemMenu')=='true'
wait(lambda:state().get('menuVisible'),'multiple-item Rename menu')
assert call('triggerItemCommand','rename')=='true'
wait(lambda:any(d['class']=='KIO::RenameFileDialog' for d in json.loads(call('dialogs'))),'batch rename from context menu')
assert not state().get('editorVisible')
key(1)
wait(lambda:not json.loads(call('dialogs')),'batch dialog canceled')
assert (desktop/'one.txt').read_text()=='one.txt\n' and (desktop/'two.txt').read_text()=='two.txt\n'
results.append('F2 and context-menu Rename use KDE batch rename; committed and canceled cases preserve contents.')
call('selectTestItems','one.txt')
call('capture',qa/'full-item-selection.png','desktop')
input_events('move:1000:500','down:272','move:800:350','move:250:25','wait:200')
wait(lambda:state().get('rubberBand') and state().get('selectedCount',0)>0,'native rectangle selection')
call('capture',qa/'rubber-selection.png','desktop')
input_events('up:272','wait:300')
wait(lambda:not state().get('rubberBand'),'native rectangle release')
results.append('Full item highlights and the native multi-selection rectangle retain actual selection/release behavior.')
listing=json.loads(call('desktopViewState'));point=listing['geometry']['one.txt']
input_events(f"move:{point['globalX']}:{point['globalY']}",'kd:56','down:272','up:272','wait:50','down:272','up:272','ku:56')
wait(lambda:bool(json.loads(call('dialogs'))),'Alt double-click Properties')
call('capture',qa/'alt-properties.png','dialog')
key(1)
wait(lambda:not json.loads(call('dialogs')),'close native Properties')
results.append('Alt + actual left double-click opens the clicked file Properties dialog.')
helper=subprocess.Popen([str(Path(os.environ['WINIX_DESKTOP_QA_BUILD'])/'clipboard-helper')],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
def clipboard(method,*args):
    return subprocess.check_output(['qdbus6','org.winix.Desktop.QAClipboard','/Clipboard','org.winix.Desktop.QAClipboard.'+method,*map(str,args)],text=True,timeout=8).strip()
try:
    time.sleep(.6)
    subprocess.run(['qdbus6','org.winix.Desktop.QAClipboard','/Clipboard','org.winix.Desktop.QAClipboard.seed',str(desktop/'one.txt')],check=True)
    time.sleep(.3)
    for filename in ['one - Copy.txt','one - Copy (2).txt']:
        assert call('activate','paste')=='true'
        wait(lambda:(desktop/filename).is_file() and (desktop/filename).read_bytes()==(desktop/'one.txt').read_bytes(),
             'same-folder paste contents '+filename)
        assert (desktop/filename).read_text()==(desktop/'one.txt').read_text()
        assert json.loads(call('dialogs'))==[]
    results.append('Two same-folder pastes use - Copy / - Copy (2), preserve contents and show no conflict dialog.')
    # Native callbacks for added commands, with actual filesystem/clipboard effects.
    assert call('selectTestItems','one.txt')=='true'
    assert call('showItemMenu')=='true'
    wait(lambda:state().get('menuVisible'),'copy-path menu')
    assert call('triggerItemCommand','copy path')=='true'
    wait(lambda:clipboard('text')=='"'+str(desktop/'one.txt')+'"','path clipboard')
    assert call('showItemMenu')=='true'
    wait(lambda:state().get('menuVisible'),'shortcut menu')
    assert call('triggerItemCommand','shortcut')=='true'
    wait(lambda:(desktop/'one.txt.desktop').exists(),'desktop shortcut created')
    assert (desktop/'one.txt').as_uri() in (desktop/'one.txt.desktop').read_text()
    assert (desktop/'one.txt').read_text()=='one.txt\n'
    results.append('Copy as path and Create shortcut invoke real clipboard/KIO effects and retain the source.')
    # External drags exercise FolderModel -> native DropJob -> this plugin, without
    # replacing the native transfer callbacks or constructing a fake QMenu.
    for operation in ['copy here','create shortcuts here','link here','move here','cancel']:
        wait(lambda:clipboard('dragActive')=='false','previous native drag completed')
        fixture=qa/('drop-'+operation.replace(' ','-')+'.txt');fixture.write_text('drop fixture '+operation+'\n')
        # Native Plasma can place the last copied icon at the drop location.
        # Find blank desktop space afresh; dropping on that new file tests a
        # different native action and must not be mistaken for a failed menu.
        def empty_drop_point():
            listing=json.loads(call('desktopViewState'))
            return next(((x,y) for y in [650,550,450,250] for x in [1150,950,750,450,250,100]
                         if not (480<x<800 and 260<y<490)
                         and all(abs(x-item['globalX'])>140 or abs(y-item['globalY'])>110
                                 for item in listing['geometry'].values())),None)
        wait(lambda:empty_drop_point() is not None,'empty desktop drop target after native layout settles')
        destination=empty_drop_point()
        listing=json.loads(call('desktopViewState'))
        (qa/('drag-target-'+operation.replace(' ','-')+'.json')).write_text(json.dumps({'point':destination,'geometry':listing['geometry']},indent=2))
        clipboard('showDragSource',fixture);time.sleep(.3)
        token='WINIX_DRAG_'+operation.replace(' ','_')
        scriptfile=qa/('point-'+operation.replace(' ','-')+'.js')
        # Return the compositor's coordinates over our private test bus. Fedora
        # may suppress script print output or route it to the journal.
        scriptfile.write_text('const w=workspace.stackingOrder.find(w => w.caption === "Winix Desktop QA source"); if(w)callDBus("org.winix.Desktop.QAClipboard","/Clipboard","org.winix.Desktop.QAClipboard","setDragWindowPoint",JSON.stringify({token:"'+token+'",point:[w.frameGeometry.x+w.frameGeometry.width/2,w.frameGeometry.y+w.frameGeometry.height/2]}));')
        scriptid=subprocess.check_output(['qdbus6','org.kde.KWin','/Scripting','org.kde.kwin.Scripting.loadScript',str(scriptfile),token],text=True).strip()
        subprocess.run(['qdbus6','org.kde.KWin','/Scripting/Script'+scriptid,'org.kde.kwin.Script.run'],check=True)
        wait(lambda:bool(json.loads(clipboard('dragWindowPoint',token))),'native compositor drag source coordinates')
        point=json.loads(clipboard('dragWindowPoint',token))
        # Activate the ordinary source window with a real click before dragging.
        # Do not depend on a distribution's inactive-window click/raise policy.
        input_events(f'move:{point[0]}:{point[1]}','down:272','up:272','wait:250')
        wait(lambda:clipboard('dragSourceActive')=='true','drag source activated')
        # Cross the drag threshold while still inside the source widget before
        # moving onto Plasma; a single large jump can miss source mouseMove.
        input_events(f'move:{point[0]-2}:{point[1]-2}',f'move:{point[0]}:{point[1]}','wait:150','down:272','wait:100',f'move:{point[0]+20}:{point[1]}','wait:150','move:800:550','wait:150',f'move:{destination[0]}:{destination[1]}','wait:500','up:272','wait:300')
        (qa/('drag-input-'+operation.replace(' ','-')+'.json')).write_text(clipboard('dragDiagnostics')+'\n')
        wait(lambda:state().get('surface')=='F1' and state().get('menuVisible'),'native drop menu '+operation)
        value=state();(qa/('drop-'+operation.replace(' ','-')+'.json')).write_text(json.dumps(value,indent=2))
        call('capture',qa/('drop-'+operation.replace(' ','-')+'.png'),'')
        choices=[a for a in value['menu'] if not a['separator'] and a['enabled'] and a['visible']]
        target=next(i for i,a in enumerate(choices) if a['text'].replace('&','').split('\t')[0].casefold()=={'create shortcuts here':'create shortcut here'}.get(operation,operation))
        key(102)
        for _ in range(target):key(108)
        key(28)
        dest=desktop/fixture.name
        if operation=='create shortcuts here':
            dest=desktop/(fixture.name+'.desktop');wait(dest.exists,'drop shortcut');assert fixture.as_uri() in dest.read_text()
        elif operation=='cancel':
            time.sleep(.3);assert not dest.exists()
        else:
            wait(lambda:dest.is_file() and dest.read_text()=='drop fixture '+operation+'\n','native drop contents '+operation)
            assert dest.read_text()=='drop fixture '+operation+'\n'
            assert dest.is_symlink()==(operation=='link here')
        assert fixture.exists()==(operation!='move here')
        # Keep one mapped source surface for the whole series. Remapping between
        # drops races the compositor's show animation/input region in System mode.
        input_events('wait:500')
    clipboard('hideDragSource')
    results.append('Real external drags: Copy Here, Move Here, Create shortcut here, symbolic Link Here and Cancel.')
finally:
    helper.terminate();helper.wait(timeout=5)
fixture=desktop/'restore-me.txt';fixture.write_text('restore exact contents\n')
wait(lambda:call('selectTestItems',fixture.name)=='true','trash fixture listed')
assert call('showItemMenu')=='true'
wait(lambda:state().get('menuVisible'),'trash command menu')
assert call('triggerItemCommand','movetotrash')=='true'
time.sleep(.3)
if json.loads(call('dialogs')):key(28)
wait(lambda:not fixture.exists(),'native move to Trash')
assert call('setTestDirectory','trash:/')=='true'
wait(lambda:any(item['name']==fixture.name for item in json.loads(call('desktopViewState')).get('items',[])),'native Trash listing')
call('inspect');assert call('showMenu',1100,600)=='true'
wait(lambda:state().get('menuVisible'),'Trash background')
assert state()['surface']=='A11'
assert not any(a['id']=='new' for a in state()['menu'])
call('capture',qa/'A11-menu.png','');call('closeMenu')
trash_item=next(item for item in json.loads(call('desktopViewState'))['items'] if item['name']==fixture.name)
trash_name=unquote(urlparse(trash_item['url']).path).split('/')[-1]
assert call('selectTestItems',trash_name)=='true';assert call('showItemMenu')=='true'
wait(lambda:state().get('menuVisible'),'Trash item menu')
assert state()['surface']=='A12';call('capture',qa/'A12-menu.png','')
assert call('triggerItemCommand','restore')=='true'
wait(lambda:fixture.is_file() and fixture.read_text()=='restore exact contents\n','native Restore completion')
assert fixture.read_text()=='restore exact contents\n'
assert call('setTestDirectory','desktop:/')=='true'
wait(lambda:any(item['name']==fixture.name for item in json.loads(call('desktopViewState')).get('items',[])),'return to desktop')
results.append('Actual Trash and Restore preserve contents; Trash item/background menus use A12/A11 and omit creation.')
(qa/'results.json').write_text(json.dumps(results,indent=2)+'\n')
print('\n'.join(results))
