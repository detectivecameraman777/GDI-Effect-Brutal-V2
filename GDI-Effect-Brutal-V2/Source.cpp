#include <Windows.h>
#include <cmath>
#include <cstdlib>
#include <ctime>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

static int W, H;
static constexpr UINT FRAME_MS = 16;
static double ax = 0.0, ay = 0.0, az = 0.0, tick = 0.0;

static COLORREF Rainbow(double p) {
    p = p - floor(p);
    double h = p * 6.0;
    int s = (int)h;
    double f = h - s;
    int r=0,g=0,b=0;
    switch (s) {
    case 0: r=255; g=(int)(255*f); break;
    case 1: r=(int)(255*(1-f)); g=255; break;
    case 2: g=255; b=(int)(255*f); break;
    case 3: g=(int)(255*(1-f)); b=255; break;
    case 4: r=(int)(255*f); b=255; break;
    default: r=255; b=(int)(255*(1-f)); break;
    }
    return RGB(r,g,b);
}

struct V3 { double x,y,z; };

static POINT Project(V3 p) {
    double cy=cos(ay), sy=sin(ay);
    double x=p.x*cy+p.z*sy;
    double z=-p.x*sy+p.z*cy;

    double cx=cos(ax), sx=sin(ax);
    double y=p.y*cx-z*sx;
    z=p.y*sx+z*cx;

    double cz=cos(az), sz=sin(az);
    double xx=x*cz-y*sz;
    double yy=x*sz+y*cz;

    double scale=260.0/(5.0+z);
    return {
        (LONG)(W/2+xx*scale),
        (LONG)(H/2+yy*scale)
    };
}

static void Line(HDC dc, POINT a, POINT b, COLORREF c, int width=5) {
    HPEN pen=CreatePen(PS_SOLID,width,c);
    HGDIOBJ old=SelectObject(dc,pen);
    MoveToEx(dc,a.x,a.y,nullptr);
    LineTo(dc,b.x,b.y);
    SelectObject(dc,old);
    DeleteObject(pen);
}

static void RainbowCircle(HDC dc) {
    const int n=96, r=170;
    int cx=W/2, cy=H/2;
    for(int i=0;i<n;i++) {
        double a=(double)i/n*6.28318530718;
        double b=(double)(i+1)/n*6.28318530718;
        POINT p1={(LONG)(cx+cos(a)*r),(LONG)(cy+sin(a)*r)};
        POINT p2={(LONG)(cx+cos(b)*r),(LONG)(cy+sin(b)*r)};
        Line(dc,p1,p2,Rainbow((double)i/n+tick*.01),5);
    }
}

static void Cube(HDC dc) {
    V3 v[8]={
        {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
        {-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}
    };
    POINT p[8];
    for(int i=0;i<8;i++) p[i]=Project(v[i]);

    const int e[12][2]={
        {0,1},{1,2},{2,3},{3,0},
        {4,5},{5,6},{6,7},{7,4},
        {0,4},{1,5},{2,6},{3,7}
    };
    for(int i=0;i<12;i++)
        Line(dc,p[e[i][0]],p[e[i][1]],Rainbow((double)i/12+tick*.008),7);
}

static void TriangleCube(HDC dc) {
    int cx=W/2, cy=H/2, s=170;
    POINT p[4]={
        {cx,cy-s},{cx+s,cy+s},{cx-s,cy+s},{cx,cy}
    };
    for(int i=0;i<3;i++)
        Line(dc,p[i],p[(i+1)%3],Rainbow((double)i/3+tick*.012),8);
    Line(dc,p[0],p[3],Rainbow(tick*.012+.5),6);
    Line(dc,p[1],p[3],Rainbow(tick*.012+.65),6);
    Line(dc,p[2],p[3],Rainbow(tick*.012+.8),6);
}

static void FlatCube(HDC dc) {
    int cx=W/2, cy=H/2, s=170;
    POINT p[4]={
        {cx-s,cy-s},{cx+s,cy-s},
        {cx+s,cy+s},{cx-s,cy+s}
    };
    for(int i=0;i<4;i++)
        Line(dc,p[i],p[(i+1)%4],Rainbow((double)i/4+tick*.012),10);
}

static void DrawEffect(HDC dc) {
    double phase=fmod(tick,400.0);
    if(phase<100) RainbowCircle(dc);
    else if(phase<200) Cube(dc);
    else if(phase<300) TriangleCube(dc);
    else FlatCube(dc);
}

static LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l) {
    switch(m) {
    case WM_CREATE:
        SetTimer(h,1,FRAME_MS,nullptr);
        ShowWindow(h,SW_SHOW);
        return 0;

    case WM_KEYDOWN:
        if(w==VK_ESCAPE) DestroyWindow(h);
        return 0;

    case WM_TIMER: {
        HDC dc=GetDC(h);
        if(dc) {
            int width=60+rand()%180;
            if(width>W) width=W;
            int x=rand()%(W-width+1);
            int y=rand()%30;
            int height=H-y;
            if(height>20)
                BitBlt(dc,x,y+4+rand()%22,width,height-4,dc,x,y,SRCCOPY);
            DrawEffect(dc);
            ReleaseDC(h,dc);
        }
        ax+=.035; ay+=.045; az+=.025; tick+=1.0;
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(h,&ps);
        EndPaint(h,&ps);
        return 0;
    }

    case WM_DESTROY:
        KillTimer(h,1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(h,m,w,l);
}

int APIENTRY WinMain(HINSTANCE inst,HINSTANCE,LPSTR,int) {
    W=GetSystemMetrics(SM_CXSCREEN);
    H=GetSystemMetrics(SM_CYSCREEN);
    srand((unsigned)GetTickCount());

    WNDCLASSA wc{};
    wc.lpfnWndProc=WndProc;
    wc.hInstance=inst;
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    wc.lpszClassName="GDIEffectBrutalV2";

    if(!RegisterClassA(&wc)) return 1;

    HWND h=CreateWindowExA(
        WS_EX_TOPMOST,wc.lpszClassName,
        "GDI Effect Brutal V2 - ESC to Exit",
        WS_POPUP,0,0,W,H,HWND_DESKTOP,nullptr,inst,nullptr);

    if(!h) return 1;

    ShowWindow(h,SW_SHOW);
    UpdateWindow(h);

    MSG msg{};
    while(GetMessageA(&msg,nullptr,0,0)>0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}
