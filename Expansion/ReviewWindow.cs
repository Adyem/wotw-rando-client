using System;
using System.Runtime.InteropServices;
public static class ReviewWindow {
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd,out uint pid);
    public static uint Foreground(){uint pid; GetWindowThreadProcessId(GetForegroundWindow(),out pid);return pid;}
    [DllImport("user32.dll")] static extern void keybd_event(byte key,byte scan,uint flags,UIntPtr extra);
    public static void ContinueGame(uint game) {
        if(Foreground()!=game)throw new InvalidOperationException("Keep the isolated game focused.");
        keybd_event(13,28,0,UIntPtr.Zero);
        try {System.Threading.Thread.Sleep(85);} finally {keybd_event(13,28,2,UIntPtr.Zero);}
    }
    public static void Toggle(){
        keybd_event(18,0,0,UIntPtr.Zero);
        try {keybd_event(120,0,0,UIntPtr.Zero); System.Threading.Thread.Sleep(75);}
        finally {keybd_event(120,0,2,UIntPtr.Zero);keybd_event(18,0,2,UIntPtr.Zero);}
    }
}