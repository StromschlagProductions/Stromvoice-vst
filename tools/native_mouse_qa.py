"""Drive the real native JUCE window with OS input from a separate process, never onClick callbacks."""
import ctypes as C,json,os,pathlib,subprocess,sys,time
exe,folder,scale=pathlib.Path(sys.argv[1]).resolve(),pathlib.Path(sys.argv[2]).resolve(),int(sys.argv[3]);folder.mkdir(parents=True,exist_ok=True)
for p in folder.iterdir():
    if p.is_file():p.unlink()
trace=[];checks=0

def state():
    try:return json.loads((folder/'state.json').read_text(encoding='utf-8-sig'))
    except (OSError,ValueError):return None

def wait_for(predicate,description,seconds=5):
    global checks
    end=time.monotonic()+seconds
    while time.monotonic()<end:
        s=state()
        if s and predicate(s):
            checks+=1;trace.append({'check':description,'state':s});return s
        time.sleep(.04)
    raise AssertionError((description,state()))

if sys.platform=='win32':
    user=C.windll.user32
    def move(x,y):user.SetCursorPos(x,y)
    def button(down):user.mouse_event(0x0002 if down else 0x0004,0,0,0,0)
    def key_event(symbol,down):user.keybd_event(symbol,0,0 if down else 2,0)
    def keycode(c):return 13 if c=='\r' else user.VkKeyScanW(ord(c))&255
    ctrl=0x11
else:
    x=C.CDLL('libX11.so.6');t=C.CDLL('libXtst.so.6')
    x.XOpenDisplay.argtypes=[C.c_char_p];x.XOpenDisplay.restype=C.c_void_p;display=x.XOpenDisplay(None);assert display
    x.XSync.argtypes=[C.c_void_p,C.c_int];x.XKeysymToKeycode.argtypes=[C.c_void_p,C.c_ulong];x.XKeysymToKeycode.restype=C.c_uint
    t.XTestFakeMotionEvent.argtypes=[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_ulong]
    t.XTestFakeButtonEvent.argtypes=[C.c_void_p,C.c_uint,C.c_int,C.c_ulong]
    t.XTestFakeKeyEvent.argtypes=[C.c_void_p,C.c_uint,C.c_int,C.c_ulong]
    def move(px,py):t.XTestFakeMotionEvent(display,-1,px,py,0);x.XSync(display,0)
    def button(down):t.XTestFakeButtonEvent(display,1,int(down),0);x.XSync(display,0)
    def key_event(code,down):t.XTestFakeKeyEvent(display,code,int(down),0);x.XSync(display,0)
    def keycode(c):return x.XKeysymToKeycode(display,0xff0d if c=='\r' else ord(c))
    ctrl=x.XKeysymToKeycode(display,0xffe3)

def click(name=None):
    s=state();p=s['controls'][name] if name else {'x':s['focus_x'],'y':s['focus_y']}
    move(p['x'],p['y']);time.sleep(.12);button(True);time.sleep(.10);button(False)
    expected='UP '+(name or '')
    wait_for(lambda s:s.get('last_mouse_event')==expected,'OS release delivered to '+(name or 'window'))
    time.sleep(.10)

def enter(name,text):
    click(name)
    wait_for(lambda s:s['controls'][name]['editing'],'real mouse opened '+name+' editor')
    key_event(ctrl,True);key_event(keycode('a'),True);time.sleep(.05);key_event(keycode('a'),False);key_event(ctrl,False);time.sleep(.08)
    for c in text+'\r':
        k=keycode(c);key_event(k,True);time.sleep(.05);key_event(k,False);time.sleep(.05)
    wait_for(lambda s:not s['controls'][name]['editing'],'Enter closed '+name+' editor')
    time.sleep(.25)

with (folder/'host.txt').open('w',encoding='utf-8') as log:
    host=subprocess.Popen([str(exe),str(folder),str(scale)],stdout=log,stderr=log)
    try:
        wait_for(lambda s:s.get('ready') and len(s['controls'])==7,'native editor is ready',10)
        wait_for(lambda s:s['broadcast']==0,'Broadcast factory OFF')
        click('Broadcast');wait_for(lambda s:s['broadcast']==1,'real click Broadcast ON')
        click('Broadcast');wait_for(lambda s:s['broadcast']==0,'real click Broadcast OFF')
        click();time.sleep(.2)
        (folder/'capture-before').touch()
        click('Input Gain plus');wait_for(lambda s:abs(s['input']-.5)<.001,'short INPUT plus click = +0.5dB')
        click('Input Gain minus');wait_for(lambda s:abs(s['input'])<.001,'short INPUT minus click = -0.5dB')
        click('Output Gain minus');wait_for(lambda s:abs(s['output']+.5)<.001,'short OUTPUT minus click = -0.5dB')
        click('Output Gain plus');wait_for(lambda s:abs(s['output'])<.001,'short OUTPUT plus click = +0.5dB')
        p=state()['controls']['Input Gain plus'];move(p['x'],p['y']);time.sleep(.08);button(True)
        wait_for(lambda s:s['input']>=3,'holding repeats real clicks',4);button(False);wait_for(lambda s:s.get('last_mouse_event')=='UP Input Gain plus','held OS release delivered');time.sleep(.25)
        held=state()['input'];time.sleep(.3);wait_for(lambda s:abs(s['input']-held)<.001,'release stops repeat')
        enter('Input Gain value','6.25');wait_for(lambda s:abs(s['input']-6.25)<.001,'typed INPUT preserves0.01dB precision')
        enter('Output Gain value','-2,75');wait_for(lambda s:abs(s['output']+2.75)<.001,'typed OUTPUT supports comma decimal')
        (folder/'capture-after').touch();time.sleep(.2)
        assert (folder/'mouse-after.png').exists()
        (folder/'results.json').write_text(json.dumps({'actual_os_input':True,'checks':checks,'requested_scale':scale,'trace':trace},indent=2)+'\n')
        print('PASS',checks,'actual OS mouse/key checks; requested scale',scale,flush=True)
    finally:
        button(False);key_event(ctrl,False)
        (folder/'stop').touch()
        try:host.wait(timeout=5)
        except subprocess.TimeoutExpired:host.terminate();host.wait(timeout=5)
