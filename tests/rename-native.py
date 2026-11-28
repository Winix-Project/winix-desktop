#!/usr/bin/python3
"""Check the actual desktop name editor in a disposable KWin/Plasma session."""
import json, os, subprocess, time
from pathlib import Path

if os.environ.get('WINIX_DESKTOP_ISOLATED_QA') != '1':
    raise SystemExit('Use tests/run-nested.py with WINIX_DESKTOP_QA_SUITE=rename')
root=Path(__file__).resolve().parents[1]
qa=Path(os.environ['WINIX_DESKTOP_QA_DIR']);desktop=qa/'Desktop'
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
def key(code):events(f'kd:{code}',f'ku:{code}')
def check(value):
    m=value['renameMetrics'];frame=m['root'];doc=m['document'];lines=m['lines']
    assert [m[k] for k in ('leftPadding','rightPadding','topPadding','bottomPadding')]==[1,1,1,1],m
    assert m['font']==m['labelFont'],m
    assert m['renderType'] in (1,'NativeRendering'),m # NativeRendering, as in QWidget's name editor.
    assert m['background']==[0,0,frame[2],frame[3]],m
    assert abs(frame[3]-(doc[1]+2))<1.01,m
    assert all(line['width']<=frame[2]-2+1 for line in lines),m
    bottom=max(line['y']+line['height'] for line in lines)
    assert -1 <= frame[3]-2-bottom < 2,m
    label=m['label']
    assert abs(frame[0]-(label[0]-1))<1.01 and abs(frame[1]-(label[1]-1))<1.01,m
    assert abs(frame[2]-(label[2]+2))<1.01,m
    assert lines,m
    return frame[2]
try:
    names=['todo.txt','im file with name and also.txt','New Folder2']
    for name in names:
        if name=='New Folder2':(desktop/name).mkdir(exist_ok=True)
        else:(desktop/name).write_text('preserved rename contents\n')
    wait(lambda:len(json.loads(call('desktopViewState')).get('geometry',{}))>=3,'fixtures listed')
    baseline=os.environ.get('WINIX_DESKTOP_QA_BASELINE')=='1'
    system=os.environ.get('WINIX_DESKTOP_QA_SYSTEM')=='1'
    results=[];receipts=[]
    for size in ([3] if baseline or system else [0,3,6]):
        assert call('activate','view.size.'+str(size))=='true'
        for side in (['left'] if baseline or system else ['left','right']):
            assert call('activate','view.align.'+side)=='true'
            for name in names:
                events('move:1100:600','down:272','up:272')
                assert call('selectTestItems',name)=='true'
                key(60)
                wait(lambda:state().get('editorVisible'),'F2 opens editor')
                wait(lambda:state().get('textFocus'),'editor focus')
                value=state();m=value['renameMetrics'];width=m['root'][2]
                assert m['selectedText']==(name[:-4] if name.endswith('.txt') else name),m
                if not baseline and not system:check(value)
                if system:assert [m[k] for k in ('leftPadding','rightPadding','topPadding','bottomPadding')]==[6,m['rightPadding'],6,6],m
                capture=f'rename-{size}-{side}-{names.index(name)}.png'
                call('capture',qa/capture,'desktop')
                value['capture']=capture
                receipts.append(value)
                for text in ['f'*110+'.txt','short.txt','ملف عربي طويل لاختبار التفاف النص والكلماتالطويلةدونمسافات.txt']:
                    assert call('setTestEditorText',text)=='true'
                    time.sleep(.1)
                    value=state()
                    if not baseline and not system:assert check(value)==width,value
                    receipts.append(value)
                key(1);wait(lambda:not state().get('editorVisible'),'Escape closes editor')
                assert (desktop/name).exists()
                if name.endswith('.txt'):assert (desktop/name).read_text()=='preserved rename contents\n'
            results.append(f'Native icon size {size}, alignment {side}: '+('baseline recorded' if baseline else 'native System naming checked' if system else 'compact frame/text geometry, fixed width, bulk edits and shrink checked')+', basename selection, Arabic and Escape.')
    # Commit through the original KIO handler, and type a real key after selection.
    events('move:1100:600','down:272','up:272')
    assert call('selectTestItems','todo.txt')=='true';key(60)
    wait(lambda:state().get('textFocus'),'commit editor focus')
    key(30) # a replaces selected basename; native .txt extension stays.
    wait(lambda:state()['editorText']=='a.txt','keyboard replacement retains extension')
    key(28);wait(lambda:(desktop/'a.txt').exists(),'KIO rename commits')
    assert (desktop/'a.txt').read_text()=='preserved rename contents\n'
    results.append('Actual keyboard input replaces only the basename; Enter commits through KIO with unchanged contents.')
    assert call('selectTestItems','New Folder2')=='true'
    assert call('showItemMenu')=='true'
    wait(lambda:state().get('menuVisible'),'folder context menu')
    assert call('triggerItemCommand','rename')=='true'
    wait(lambda:state().get('editorVisible'),'context-menu Rename')
    if not baseline and not system:check(state())
    key(1);wait(lambda:not state().get('editorVisible'),'cancel context Rename')
    assert call('startTestCreation',0)=='true'
    wait(lambda:state().get('editorVisible'),'new-folder name editor')
    if not baseline and not system:check(state())
    key(1);wait(lambda:not state().get('editorVisible'),'cancel new folder naming')
    assert (desktop/'New folder').is_dir()
    results.append('Context-menu Rename and new-folder naming use the same editor; Escape preserves both folders.')
    (qa/'rename-states.json').write_text(json.dumps(receipts,ensure_ascii=False,indent=2)+'\n')
    (qa/'results.json').write_text(json.dumps(results,indent=2)+'\n')
finally:
    input_process.terminate();input_process.wait(timeout=5)
