"""Offline native GUI smoke: launch our executable, click Query local DB,
read result, capture only its window, close. Never connect COM/enable online.
Python is only the test driver; the delivered application is native C.
"""
import ctypes as c
from ctypes import wintypes as w
from pathlib import Path
import subprocess
import sys
from PIL import Image
u=c.WinDLL('user32',use_last_error=True)
g=c.WinDLL('gdi32',use_last_error=True)
CALLBACK=c.WINFUNCTYPE(w.BOOL,w.HWND,w.LPARAM)
u.GetWindowThreadProcessId.argtypes=[w.HWND,c.POINTER(w.DWORD)]
u.EnumWindows.argtypes=[CALLBACK,w.LPARAM]
u.EnumChildWindows.argtypes=[w.HWND,CALLBACK,w.LPARAM]
u.GetWindowTextLengthW.argtypes=[w.HWND]
u.GetWindowTextW.argtypes=[w.HWND,w.LPWSTR,c.c_int]
u.SetWindowTextW.argtypes=[w.HWND,w.LPCWSTR]
u.GetDlgItem.argtypes=[w.HWND,c.c_int];u.GetDlgItem.restype=w.HWND
u.SendMessageTimeoutW.argtypes=[w.HWND,w.UINT,w.WPARAM,w.LPARAM,w.UINT,w.UINT,c.POINTER(c.c_size_t)]
u.GetWindowRect.argtypes=[w.HWND,c.POINTER(w.RECT)]
u.GetWindowDC.argtypes=[w.HWND];u.GetWindowDC.restype=w.HDC
u.ReleaseDC.argtypes=[w.HWND,w.HDC]
u.PrintWindow.argtypes=[w.HWND,w.HDC,w.UINT]
u.WaitForInputIdle.argtypes=[w.HANDLE,w.DWORD]
g.CreateCompatibleDC.argtypes=[w.HDC];g.CreateCompatibleDC.restype=w.HDC
g.CreateCompatibleBitmap.argtypes=[w.HDC,c.c_int,c.c_int];g.CreateCompatibleBitmap.restype=w.HBITMAP
g.SelectObject.argtypes=[w.HDC,w.HGDIOBJ];g.SelectObject.restype=w.HGDIOBJ
g.DeleteObject.argtypes=[w.HGDIOBJ];g.DeleteDC.argtypes=[w.HDC]
g.GetDIBits.argtypes=[w.HDC,w.HBITMAP,w.UINT,w.UINT,w.LPVOID,w.LPVOID,w.UINT]
class BIH(c.Structure):
    _fields_=[('size',w.DWORD),('width',w.LONG),('height',w.LONG),('planes',w.WORD),('bits',w.WORD),('compression',w.DWORD),('image_size',w.DWORD),('x',w.LONG),('y',w.LONG),('used',w.DWORD),('important',w.DWORD)]
def text(hwnd):
    # GetWindowText cross-process only reads cached captions; WM_GETTEXT is
    # marshalled by Windows and returns actual edit/static control contents.
    buf=c.create_unicode_buffer(65536)
    result=c.c_size_t()
    if not u.SendMessageTimeoutW(hwnd,0x000D,len(buf),c.addressof(buf),2,5000,c.byref(result)):
        return ''
    return buf.value
def send(hwnd,msg,wp=0,lp=0):
    result=c.c_size_t()
    assert u.SendMessageTimeoutW(hwnd,msg,wp,lp,2,5000,c.byref(result)),c.get_last_error()
    return result.value
root=Path(__file__).resolve().parents[1]
exe=root/'build/MinGW/Release/DoAn2026.exe'
process=subprocess.Popen([str(exe)],cwd=str(exe.parent))
window=None
try:
    assert u.WaitForInputIdle(w.HANDLE(int(process._handle)),10000)==0
    found=[]
    @CALLBACK
    def visit(hwnd,unused):
        pid=w.DWORD();u.GetWindowThreadProcessId(hwnd,c.byref(pid))
        if pid.value==process.pid and text(hwnd).startswith('Sensor host'):
            found.append(hwnd)
        return True
    u.EnumWindows(visit,0)
    assert len(found)==1,found
    window=found[0]
    edits=[]
    @CALLBACK
    def child(hwnd,unused):
        t=text(hwnd)
        if len(t)==24 and t[10:11]=='T' and t.endswith('Z'):
            edits.append(hwnd)
        return True
    u.EnumChildWindows(window,child,0)
    assert len(edits)==2
    first=c.create_unicode_buffer('2020-01-01T00:00:00.000Z')
    last=c.create_unicode_buffer('2099-01-01T00:00:00.000Z')
    send(edits[0],0x000C,0,c.addressof(first))
    send(edits[1],0x000C,0,c.addressof(last))
    send(window,0x0113,1,0)  # refresh offline DB/serial status
    assert text(edits[0])==first.value and text(edits[1])==last.value
    button=u.GetDlgItem(window,103);assert button
    send(window,0x0111,103,button)  # WM_COMMAND/BN_CLICKED for Query local DB only
    strings=[]
    @CALLBACK
    def inspect(hwnd,unused):
        strings.append(text(hwnd));return True
    u.EnumChildWindows(window,inspect,0)
    result=next((s for s in strings if 'Summary:' in s or 'summary' in s.lower()),'')
    assert 'UTC | device' in result,(result,strings)
    print('PASS: native C GUI opens; Query local DB displays summary and results header.')
    rect=w.RECT();assert u.GetWindowRect(window,c.byref(rect))
    width,height=rect.right-rect.left,rect.bottom-rect.top
    dc=u.GetWindowDC(window);mem=g.CreateCompatibleDC(dc);bitmap=g.CreateCompatibleBitmap(dc,width,height)
    old=g.SelectObject(mem,bitmap)
    try:
        assert u.PrintWindow(window,mem,2)
        info=BIH(c.sizeof(BIH),width,-height,1,32,0,width*height*4,0,0,0,0)
        pixels=c.create_string_buffer(width*height*4)
        assert g.GetDIBits(mem,bitmap,0,height,pixels,c.byref(info),0)==height
        Image.frombuffer('RGB',(width,height),pixels.raw,'raw','BGRX',0,1).save(root/'build/gui-smoke.png')
        print('Screenshot:',root/'build/gui-smoke.png')
    finally:
        g.SelectObject(mem,old);g.DeleteObject(bitmap);g.DeleteDC(mem);u.ReleaseDC(window,dc)
finally:
    if window:
        send(window,0x0010)  # WM_CLOSE; orderly worker drain
    try:
        code=process.wait(timeout=15)
    except subprocess.TimeoutExpired:
        process.terminate();process.wait()
        raise AssertionError('GUI did not close safely in 15 seconds')
    assert code==0,code
    print('PASS: GUI closes cleanly. No COM or online operations performed.')
