// Standalone key overlay. Icons (c) Deer / Cakeeh and layout from TETR.IO PLUS (c) UniQMG, MIT.
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <algorithm>
using std::min; using std::max;
#include <gdiplus.h>
#include <string>
#include <vector>
using namespace Gdiplus;

// same grid as the original: 6 columns x 2 rows
struct Key { const wchar_t *ini, *def; int col, row; std::vector<int> vks; Image *up, *down; bool on; };
static Key keys[] = {
  {L"left",      L"Left,Num4",  0,1}, {L"right",     L"Right,Num6", 2,1},
  {L"softdrop",  L"Down,V",     1,0}, {L"harddrop",  L"Space",      1,1},
  {L"rotatecw",  L"X,Up",       3,0}, {L"rotateccw", L"Z,LCtrl",    4,0},
  {L"zone",      L"A",          5,0}, {L"hold",      L"C,LShift",   3,1},
};
static const int FIRST_ID[] = {1,3,5,7,9,11,13,15};
static Image *grip;
static std::wstring ini;
static int X=40, Y=40, W=300, H=96;
static bool locked=false, keepAspect=true, showZone=true;
static HWND overlay, editor;

static Image* load(int id) {
  HRSRC r = FindResourceW(0, MAKEINTRESOURCEW(id), (LPCWSTR)RT_RCDATA);
  DWORD n = SizeofResource(0, r);
  HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, n);
  memcpy(GlobalLock(mem), LockResource(LoadResource(0, r)), n);
  GlobalUnlock(mem);
  IStream *s; CreateStreamOnHGlobal(mem, TRUE, &s);
  return Image::FromStream(s);
}

static int vkOf(std::wstring s) {
  static const struct { const wchar_t *n; int v; } t[] = {
    {L"left",VK_LEFT},{L"right",VK_RIGHT},{L"up",VK_UP},{L"down",VK_DOWN},{L"space",VK_SPACE},
    {L"lshift",VK_LSHIFT},{L"rshift",VK_RSHIFT},{L"lctrl",VK_LCONTROL},{L"rctrl",VK_RCONTROL},
    {L"lalt",VK_LMENU},{L"ralt",VK_RMENU},{L"enter",VK_RETURN},{L"tab",VK_TAB},{L"capslock",VK_CAPITAL},
    {L"lmb",VK_LBUTTON},{L"rmb",VK_RBUTTON},{L"semicolon",VK_OEM_1},{L"comma",VK_OEM_COMMA},
    {L"period",VK_OEM_PERIOD},{L"slash",VK_OEM_2}};
  for (auto &e : t) if (!_wcsicmp(s.c_str(), e.n)) return e.v;
  if (s.size()==1 && iswalnum(s[0])) return towupper(s[0]);
  if (s.size()==4 && !_wcsnicmp(s.c_str(), L"num", 3) && iswdigit(s[3])) return VK_NUMPAD0 + s[3]-L'0';
  if (!_wcsnicmp(s.c_str(), L"vk", 2) && s.size()>2) { int v=_wtoi(s.c_str()+2); return v>0&&v<255 ? v : 0; }
  return 0;
}

static std::wstring nameOf(int v) {
  static const wchar_t *n[] = {L"Left",L"Right",L"Up",L"Down",L"Space",L"LShift",L"RShift",L"LCtrl",L"RCtrl",
    L"LAlt",L"RAlt",L"Enter",L"Tab",L"CapsLock",L"LMB",L"RMB",L"Semicolon",L"Comma",L"Period",L"Slash"};
  for (auto x : n) if (vkOf(x)==v) return x;
  if ((v>='0'&&v<='9') || (v>='A'&&v<='Z')) return std::wstring(1,(wchar_t)v);
  if (v>=VK_NUMPAD0 && v<=VK_NUMPAD9) return L"Num" + std::to_wstring(v-VK_NUMPAD0);
  return L"vk" + std::to_wstring(v);
}

static std::wstring listOf(const Key &k) {
  std::wstring r;
  for (int v : k.vks) r += (r.empty()?L"":L",") + nameOf(v);
  return r;
}

static void save() {
  auto put=[](const wchar_t *k, int v){ WritePrivateProfileStringW(L"window", k, std::to_wstring(v).c_str(), ini.c_str()); };
  put(L"x",X); put(L"y",Y); put(L"w",W); put(L"h",H); put(L"aspect",keepAspect); put(L"showzone",showZone);
}

static void readConfig() {
  if (GetFileAttributesW(ini.c_str()) == INVALID_FILE_ATTRIBUTES) {
    for (auto &k : keys) WritePrivateProfileStringW(L"keys", k.ini, k.def, ini.c_str());
    save();
  }
  for (auto &k : keys) {
    wchar_t buf[256]; GetPrivateProfileStringW(L"keys", k.ini, k.def, buf, 256, ini.c_str());
    k.vks.clear();
    std::wstring all = std::wstring(buf) + L",", cur;
    for (wchar_t c : all) {
      if (c==L',') { int v = vkOf(cur); if (v) k.vks.push_back(v); cur.clear(); }
      else if (c!=L' ') cur += c;
    }
  }
  auto get=[](const wchar_t *k, int d){ return (int)GetPrivateProfileIntW(L"window", k, d, ini.c_str()); };
  X=get(L"x",40); Y=get(L"y",40); W=max(150,get(L"w",300)); H=max(48,get(L"h",96));
  showZone=get(L"showzone",1)!=0; keepAspect=get(L"aspect",1)!=0; if (keepAspect) H=W*8/25;
}

static void draw(HWND hw) {
  BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB}};
  void *bits; HDC screen = GetDC(0), dc = CreateCompatibleDC(screen);
  HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, 0, 0);
  HGDIOBJ old = SelectObject(dc, bmp);
  {
    Bitmap surface(W, H, W*4, PixelFormat32bppPARGB, (BYTE*)bits);
    Graphics g(&surface);
    g.Clear(Color(locked ? 0 : 1, 0, 0, 0)); // alpha 1 keeps gaps draggable
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    REAL cw = W/6.0f, ch = H/2.0f;
    for (auto &k : keys)
      if (showZone || &k != &keys[6]) g.DrawImage(k.on ? k.down : k.up, RectF(k.col*cw+1, k.row*ch+1, cw-2, ch-2));
    if (!locked) g.DrawImage(grip, RectF(W-14.0f, H-14.0f, 12, 12));
  }
  POINT pos={X,Y}, src={0,0}; SIZE sz={W,H};
  BLENDFUNCTION bf={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
  UpdateLayeredWindow(hw, screen, &pos, &sz, dc, &src, 0, &bf, ULW_ALPHA);
  SelectObject(dc, old); DeleteObject(bmp); DeleteDC(dc); ReleaseDC(0, screen);
}

static void setLocked(HWND hw, bool v) {
  locked = v;
  LONG ex = GetWindowLongW(hw, GWL_EXSTYLE);
  SetWindowLongW(hw, GWL_EXSTYLE, v ? ex|WS_EX_TRANSPARENT : ex&~WS_EX_TRANSPARENT);
  draw(hw);
}

static int capRow=-1; static bool capAdd, armed;
static bool anyDown(int *which) {
  for (int v=1; v<255; v++) {
    if (v==VK_SHIFT||v==VK_CONTROL||v==VK_MENU) continue; // use left/right versions
    if (GetAsyncKeyState(v)&0x8000) { if (which) *which=v; return true; }
  }
  return false;
}
static void refresh() {
  for (int i=0;i<8;i++) {
    std::wstring t = i==capRow ? L"Press a key (Esc cancels)" : listOf(keys[i]);
    if (t.empty()) t=L"(none)";
    SetDlgItemTextW(editor, 100+i, t.c_str());
  }
}
static void draw(HWND);
static LRESULT CALLBACK editProc(HWND hw, UINT m, WPARAM wp, LPARAM lp) {
  if (m==WM_COMMAND) {
    int id=LOWORD(wp), i=id%100;
    if (id==400) { showZone=IsDlgButtonChecked(hw,400)==BST_CHECKED; save(); draw(overlay); }
    if (id>=100 && id<400 && i<8) {
      SetFocus(hw);
      if (id>=300) { keys[i].vks.clear(); capRow=-1; WritePrivateProfileStringW(L"keys",keys[i].ini,L"",ini.c_str()); }
      else { capRow=i; capAdd=id>=200; armed=false; SetTimer(hw,2,10,0); }
      refresh();
    }
    return 0;
  }
  if (m==WM_TIMER && capRow>=0) {
    int v=0;
    if (GetForegroundWindow()!=hw) { capRow=-1; refresh(); }
    else if (!armed) armed=!anyDown(0); // wait for the click to be released
    else if (anyDown(&v) && v!=VK_LBUTTON && v!=VK_RBUTTON) {
      Key &k=keys[capRow];
      if (v!=VK_ESCAPE) {
        if (!capAdd) k.vks.clear();
        if (std::find(k.vks.begin(),k.vks.end(),v)==k.vks.end()) k.vks.push_back(v);
        WritePrivateProfileStringW(L"keys",k.ini,listOf(k).c_str(),ini.c_str());
      }
      capRow=-1; refresh();
    }
    return 0;
  }
  if (m==WM_DESTROY) { editor=0; capRow=-1; return 0; }
  return DefWindowProcW(hw,m,wp,lp);
}

static void openEditor(HINSTANCE inst) {
  if (editor) { SetForegroundWindow(editor); return; }
  HDC dc=GetDC(0); int dpi=GetDeviceCaps(dc,LOGPIXELSX); ReleaseDC(0,dc);
  auto px=[dpi](int v){ return MulDiv(v,dpi,96); };
  RECT r={0,0,px(500),px(8*34+50)};
  DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU;
  AdjustWindowRectEx(&r,style,FALSE,WS_EX_TOPMOST);
  editor=CreateWindowExW(WS_EX_TOPMOST,L"KeyOSDEdit",L"TE:C KeyOSD - keys",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,0,0,inst,0);
  static const wchar_t *names[]={L"Move left",L"Move right",L"Soft drop",L"Hard drop",L"Rotate clockwise",L"Rotate counterclockwise",L"Zone",L"Hold"};
  auto add=[&](const wchar_t *cls,const wchar_t *text,int x,int y,int w,int id){
    HWND c=CreateWindowW(cls,text,WS_CHILD|WS_VISIBLE,px(x),px(y),px(w),px(26),editor,(HMENU)(INT_PTR)id,inst,0);
    SendMessageW(c,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);
  };
  for (int i=0;i<8;i++) {
    int y=12+i*34;
    add(L"STATIC",names[i],12,y+5,140,0);
    add(L"BUTTON",L"",156,y,210,100+i);
    add(L"BUTTON",L"Add key",372,y,62,200+i);
    add(L"BUTTON",L"Clear",438,y,52,300+i);
  }
  add(L"BUTTON",L"Show Zone button on the overlay",12,12+8*34,300,400);
  HWND box=GetDlgItem(editor,400);
  SetWindowLongW(box,GWL_STYLE,GetWindowLongW(box,GWL_STYLE)|BS_AUTOCHECKBOX);
  CheckDlgButton(editor,400,showZone?BST_CHECKED:BST_UNCHECKED);
  refresh(); ShowWindow(editor,SW_SHOW);
}

static LRESULT CALLBACK proc(HWND hw, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case WM_TIMER: {
      if (capRow>=0) return 0;
      bool changed=false;
      for (auto &k : keys) {
        bool on=false;
        for (int v : k.vks) if (GetAsyncKeyState(v) & 0x8000) on=true;
        if (on != k.on) { k.on=on; changed=true; }
      }
      if (changed) draw(hw);
      return 0; }
    case WM_NCHITTEST: {
      RECT r; GetWindowRect(hw,&r);
      if (GET_X_LPARAM(lp) > r.right-18 && GET_Y_LPARAM(lp) > r.bottom-18) return HTBOTTOMRIGHT;
      return HTCAPTION; }
    case WM_SIZING: {
      RECT *r=(RECT*)lp;
      if (keepAspect) {
        int w=max((int)(r->right-r->left), (int)(r->bottom-r->top)*25/8);
        r->right=r->left+w; r->bottom=r->top+w*8/25;
      }
      return TRUE; }
    case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize={150,48}; return 0;
    case WM_WINDOWPOSCHANGED: {
      WINDOWPOS *p=(WINDOWPOS*)lp; RECT r; GetWindowRect(hw,&r);
      if (!IsIconic(hw)) { X=r.left; Y=r.top; W=r.right-r.left; H=r.bottom-r.top; draw(hw); }
      return 0; }
    case WM_EXITSIZEMOVE: save(); return 0;
    case WM_APP: setLocked(hw,false); return 0;
    case WM_HOTKEY: setLocked(hw, !locked); return 0;
    case WM_NCRBUTTONUP: {
      HMENU menu=CreatePopupMenu();
      AppendMenuW(menu,0,1,L"Change keys...");
      AppendMenuW(menu,keepAspect?MF_CHECKED:0,5,L"Keep aspect ratio"); AppendMenuW(menu,0,6,L"Reset size");
      AppendMenuW(menu,0,3,L"Lock (click-through)\tCtrl+Alt+L"); AppendMenuW(menu,0,4,L"Quit");
      SetForegroundWindow(hw);
      int c=TrackPopupMenu(menu,TPM_RETURNCMD,GET_X_LPARAM(lp),GET_Y_LPARAM(lp),0,hw,0);
      DestroyMenu(menu);
      if (c==1) openEditor((HINSTANCE)GetWindowLongPtrW(hw,GWLP_HINSTANCE));
      if (c==5 || c==6) {
        if (c==5) keepAspect=!keepAspect; else W=300;
        int h = c==6 ? 96 : keepAspect ? W*8/25 : H;
        SetWindowPos(hw,0,0,0,W,h,SWP_NOMOVE|SWP_NOZORDER); save();
      }
      if (c==3 && MessageBoxW(hw,L"Clicks will pass through the overlay.\n\nTo unlock: press Ctrl+Alt+L, or open KeyOSD.exe again.",L"Lock overlay",MB_OKCANCEL|MB_TOPMOST)==IDOK) setLocked(hw,true);
      if (c==4) DestroyWindow(hw);
      return 0; }
    case WM_DESTROY: save(); PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(hw,m,wp,lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
  if (HWND other=FindWindowW(L"KeyOSD",0)) { PostMessageW(other,WM_APP,0,0); return 0; }
  SetProcessDPIAware();
  ULONG_PTR token; GdiplusStartupInput in; GdiplusStartup(&token,&in,0);
  wchar_t path[MAX_PATH]; GetModuleFileNameW(0,path,MAX_PATH);
  ini = path; ini = ini.substr(0, ini.find_last_of(L'\\')+1) + L"keyosd.ini";
  for (int i=0;i<8;i++) { keys[i].up=load(FIRST_ID[i]); keys[i].down=load(FIRST_ID[i]+1); }
  grip=load(17);
  readConfig();
  WNDCLASSW wc={}; wc.lpfnWndProc=proc; wc.hInstance=inst; wc.lpszClassName=L"KeyOSD";
  wc.hCursor=LoadCursor(0,IDC_ARROW); wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1)); RegisterClassW(&wc);
  WNDCLASSW ec={}; ec.lpfnWndProc=editProc; ec.hInstance=inst; ec.lpszClassName=L"KeyOSDEdit";
  ec.hCursor=wc.hCursor; ec.hIcon=wc.hIcon; ec.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); RegisterClassW(&ec);
  HWND hw=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOPMOST, L"KeyOSD", L"TE:C KeyOSD", WS_POPUP, X,Y,W,H, 0,0,inst,0);
  overlay=hw; ShowWindow(hw,SW_SHOW); draw(hw);
  RegisterHotKey(hw,1,MOD_CONTROL|MOD_ALT,'L');
  SetTimer(hw,1,8,0);
  MSG msg; while (GetMessageW(&msg,0,0,0)>0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
  return 0;
}
