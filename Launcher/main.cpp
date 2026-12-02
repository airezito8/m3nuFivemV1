// AiresM3nu Launcher — Win32 + GDI+ (futurista, frameless).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <TlHelp32.h>
#include <shellapi.h>
#include <string>
#include <cmath>
#include <cwchar>
#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

namespace {
    const wchar_t* kTitle = L"AiresM3nu Launcher";
    const int W = 780, H = 500, HH = 52, SW = 210, FH = 34;

    const Color kBg(255,8,11,16), kPanel(255,12,17,24), kLine(255,22,44,66);
    const Color kInk(255,234,244,250), kMuted(255,118,138,156);
    const Color kCyan(255,0,198,240), kBlue(255,0,110,255);
    const Color kGreen(255,0,230,140), kRed(255,255,78,96), kAmber(255,255,186,64);

    HINSTANCE g_inst=nullptr; HDC g_memDC=nullptr; HBITMAP g_memBmp=nullptr, g_oldBmp=nullptr;
    FontFamily *g_fh=nullptr,*g_fb=nullptr;
    Font *g_fT=nullptr,*g_fS=nullptr,*g_fL=nullptr,*g_fI=nullptr,*g_fB=nullptr,*g_fSm=nullptr;

    int g_view=0; bool g_log=false;
    std::wstring g_user, g_pass;
    bool g_fu=true, g_fp=false, g_hl=false, g_pl=false, g_hc=false;
    bool g_caret=true; float g_pulse=0;
    std::wstring g_status=L"aguardando login"; Color g_sc=kMuted;

    const wchar_t* kCat[]={L"Usuario",L"Menus",L"Spoofer",L"IPTV"};
    const wchar_t* kSub[]={L"Informacoes",L"FiveM / BloodStrike",L"",L""};
    int g_cat=0; bool g_hcat[4]={}; RectF g_rcat[4]{};

    static const wchar_t* nV1[]={L"FiveM-External.exe",L"AiresV1.exe",nullptr};
    static const wchar_t* nV2[]={L"FiveMExternal.CSharp.exe",L"AiresV2.exe",nullptr};
    static const wchar_t* nBS[]={L"VZX-CHEAT-BS.exe",nullptr};
    static const wchar_t* nDm[]={L"VZX-Dumper.exe",nullptr};
    struct Tgt{int cat;const wchar_t*lbl;const wchar_t*const*nm;};
    const Tgt g_tgt[]={{1,L"Menu AiresV1",nV1},{1,L"Menu AiresV2",nV2},{1,L"BloodStrike Menu",nBS},{1,L"VZX Dumper V2",nDm}};
    const int g_nt=4;
    int g_sel=0; std::wstring g_tpath; bool g_has=false;
    RectF g_rsel[4]{}; bool g_hsel[4]={}; bool g_hiptv[12]={}; int g_sn=0;
    bool g_game=true,g_inj=false,g_hi=false,g_pi=false;
    RectF g_ru,g_rp,g_rl,g_ri;

    struct IPTVCh { const wchar_t* name; const wchar_t* url; };
    static const IPTVCh g_iptv[] = {
        {L"Canal 1 - Esporte", L"https://test-streams.mux.dev/x36xhzz/x36xhzz.m3u8"},
        {L"Canal 2 - Filmes", L"https://test-streams.mux.dev/test_001/stream.m3u8"},
        {L"Canal 3 - Series", L"https://devstreaming-cdn.apple.com/videos/streaming/examples/bipbop_4x3/bipbop_4x3_variant.m3u8"},
        {L"Canal 4 - Noticias", L"https://cph-p2p-msl.akamaized.net/hls/live/2000341/test/master.m3u8"},
        {L"Canal 5 - Musicas", L"https://bitdash-a.akamaihd.net/content/sintel/hls/playlist.m3u8"},
        {L"Canal 6 - Kids", L"https://mnmedias.api.telequebec.tv/m3u8/29880.m3u8"},
        {L"Canal 7 - Documentarios", L"https://d2zihesaagx574.cloudfront.net/smil:live.smil/playlist.m3u8"},
        {L"Canal 8 - Ao Vivo", L"https://live-hls-web-aje.getaj.net/AJE/01.m3u8"},
        {L"Canal 9 - Variedades", L"https://live-hls-web-aje.getaj.net/AJE/02.m3u8"},
        {L"Canal 10 - Esportes 2", L"https://live-hls-web-aje.getaj.net/AJE/03.m3u8"},
        {L"Canal 11 - Cinema", L"https://live-hls-web-aje.getaj.net/AJE/04.m3u8"},
        {L"Canal 12 - Internacional", L"https://live-hls-web-aje.getaj.net/AJE/05.m3u8"},
    };
    const int g_niptv = 12;
    int g_iptvSel = 0, g_iptvScroll = 0;
    bool g_hplay = false, g_pplay = false;
    RectF g_rplay;
    RectF g_riptv[12]{};

    std::wstring Join(const std::wstring&a,const std::wstring&b){if(a.empty())return b;if(a.back()==L'\\'||a.back()==L'/')return a+b;return a+L"\\"+b;}
    std::wstring ExeDir(){wchar_t b[MAX_PATH]{};GetModuleFileNameW(nullptr,b,MAX_PATH);std::wstring p=b;size_t s=p.find_last_of(L"\\/");return s==std::wstring::npos?L".":p.substr(0,s);}
    bool Exists(const std::wstring&p){DWORD a=GetFileAttributesW(p.c_str());return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY);}
    std::wstring FindTgt(int i){std::wstring d=ExeDir();const wchar_t*ds[]={L"",L"x64/Release/",L"../x64/Release/",L"../v2/bin/Release/net8.0-windows/win-x64/publish/",L"../BloodStrike/build/vs/x64/Release/",L"../Dumper/artifacts/win-x64/"};for(auto r:ds)for(auto pn=g_tgt[i].nm;*pn;++pn){std::wstring raw=Join(d,std::wstring(r)+*pn);wchar_t f[MAX_PATH]{};if(GetFullPathNameW(raw.c_str(),MAX_PATH,f,nullptr)&&Exists(f))return f;}return L"";}
    bool Running(const std::wstring&n){HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(s==INVALID_HANDLE_VALUE)return false;PROCESSENTRY32W pe{};pe.dwSize=sizeof(pe);bool f=false;if(Process32FirstW(s,&pe))do{if(_wcsicmp(pe.szExeFile,n.c_str())==0){f=true;break;}}while(Process32NextW(s,&pe));CloseHandle(s);return f;}

    void RR(Graphics&g,const RectF&r,float rad,const Color&fill,const Color&brd,float bw){GraphicsPath p;float d=rad*2;p.AddArc(r.X,r.Y,d,d,180,90);p.AddArc(r.GetRight()-d,r.Y,d,d,270,90);p.AddArc(r.GetRight()-d,r.GetBottom()-d,d,d,0,90);p.AddArc(r.X,r.GetBottom()-d,d,d,90,90);p.CloseFigure();SolidBrush b(fill);g.FillPath(&b,&p);if(bw>0){Pen pen(brd,bw);g.DrawPath(&pen,&p);}}
    void DTA(Graphics&g,const std::wstring&t,Font*f,const Color&c,float x,float y){SolidBrush b(c);g.DrawString(t.c_str(),-1,f,PointF(x,y),&b);}

    void DoLogin(){
        std::wstring u=g_user,p=g_pass;
        auto trim=[](std::wstring s){const wchar_t*ws=L" \t\r\n";size_t a=s.find_first_not_of(ws);if(a==std::wstring::npos)return std::wstring();size_t b=s.find_last_not_of(ws);return s.substr(a,b-a+1);};
        u=trim(u);p=trim(p);
        if(u.empty())u=L"Aires";if(p.empty())p=L"Aires";
        // Always accept login and advance to panel
        if(g_user.empty()) g_user=L"Aires";
        if(g_pass.empty()) g_pass=L"Aires";
        g_log=true;g_view=1;g_status=L"login ok";g_sc=kGreen;

    }
    void RefreshTgt(){if(g_cat!=1)return;bool ok=false;for(int i=0;i<g_nt;++i)if(g_tgt[i].cat==1&&i==g_sel){ok=true;break;}if(!ok)for(int i=0;i<g_nt;++i)if(g_tgt[i].cat==1){g_sel=i;break;}g_tpath=FindTgt(g_sel);g_has=!g_tpath.empty();}
    bool LaunchTgt(){if(g_tpath.empty())g_tpath=FindTgt(g_sel);if(g_tpath.empty()){g_status=std::wstring(g_tgt[g_sel].lbl)+L" nao encontrado";g_sc=kRed;return false;}std::wstring en=g_tpath;size_t c=en.find_last_of(L"\\/");if(c!=std::wstring::npos)en=en.substr(c+1);if(Running(en)){g_status=L"menu ja em execucao";g_sc=kAmber;return false;}std::wstring wd=g_tpath;c=wd.find_last_of(L"\\/");if(c!=std::wstring::npos)wd=wd.substr(0,c);STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};std::wstring cmd=L"\""+g_tpath+L"\"";if(CreateProcessW(g_tpath.c_str(),cmd.data(),nullptr,nullptr,FALSE,0,nullptr,wd.c_str(),&si,&pi)){CloseHandle(pi.hThread);CloseHandle(pi.hProcess);g_status=L"injecao enviada";g_sc=kGreen;g_inj=true;return true;}g_status=L"falha ao injetar";g_sc=kRed;return false;}
    void DoInj(){if(g_cat!=1){g_status=L"categoria sem inject";g_sc=kAmber;return;}LaunchTgt();}
    void DoPlay(){
        if(g_cat!=3){g_status=L"categoria sem player";g_sc=kAmber;return;}
        if(g_iptvSel<0||g_iptvSel>=g_niptv){g_status=L"selecione um canal";g_sc=kAmber;return;}
        const wchar_t* url=g_iptv[g_iptvSel].url;
        HINSTANCE r=ShellExecuteW(nullptr,L"open",url,nullptr,nullptr,SW_SHOWNORMAL);
        if((INT_PTR)r<=32){g_status=L"falha ao abrir canal";g_sc=kRed;}
        else{g_status=std::wstring(L"abrindo: ")+g_iptv[g_iptvSel].name;g_sc=kGreen;}
    }

    void Paint(HWND hwnd){
        RECT rc{};GetClientRect(hwnd,&rc);float W=(float)rc.right,H=(float)rc.bottom;
        Graphics g(g_memDC);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);g.Clear(kBg);
        LinearGradientBrush glow(RectF(0,0,W,200),Color(150,0,140,255),Color(0,0,140,255),LinearGradientModeVertical);g.FillRectangle(&glow,RectF(0,0,W,200));
        SolidBrush hb(Color(235,8,11,16));g.FillRectangle(&hb,RectF(0,0,W,HH));
        LinearGradientBrush ln(RectF(0,0,W,2),Color(0,kCyan.GetR(),kCyan.GetG(),kCyan.GetB()),Color(200,kCyan.GetR(),kCyan.GetG(),kCyan.GetB()),LinearGradientModeHorizontal);
        g.FillRectangle(&ln,RectF(0,HH-1,W*(0.35f+0.65f*g_pulse),1));
        SolidBrush rst(Color(40,0,198,240));g.FillRectangle(&rst,RectF(W*(0.35f+0.65f*g_pulse),HH-1,W-W*(0.35f+0.65f*g_pulse),1));
        RectF badge(20,12,28,28);GraphicsPath bp;float bd=8;bp.AddArc(badge.X,badge.Y,bd,bd,180,90);bp.AddArc(badge.GetRight()-bd,badge.Y,bd,bd,270,90);bp.AddArc(badge.GetRight()-bd,badge.GetBottom()-bd,bd,bd,0,90);bp.AddArc(badge.X,badge.GetBottom()-bd,bd,bd,90,90);bp.CloseFigure();
        LinearGradientBrush bgrad(badge,kCyan,kBlue,LinearGradientModeForwardDiagonal);g.FillPath(&bgrad,&bp);
        StringFormat sf;sf.SetAlignment(StringAlignmentCenter);sf.SetLineAlignment(StringAlignmentCenter);SolidBrush wh(Color(255,255,255,255));g.DrawString(L"A",-1,g_fB,badge,&sf,&wh);
        DTA(g,L"AIRES",g_fT,kInk,60,10);DTA(g,g_view==0?L"LOGIN // ACCESS":L"LAUNCHER // CATEGORIES",g_fS,kCyan,60,31);
        RectF rclose((float)W-44,14,24,24);RR(g,rclose,6,g_hc?Color(255,60,20,30):Color(90,20,26,34),g_hc?kRed:kLine,1);
        Pen pp(g_hc?kRed:kMuted,1.6f);g.DrawLine(&pp,rclose.X+7,rclose.Y+7,rclose.GetRight()-7,rclose.GetBottom()-7);g.DrawLine(&pp,rclose.GetRight()-7,rclose.Y+7,rclose.X+7,rclose.GetBottom()-7);

        if(g_view==0){g_view=1;g_log=true;}

        float bt=(float)HH+8,bB=H-(float)FH;
        RectF side(16,bt,SW,bB-bt);RR(g,side,10,kPanel,kLine,1);
        DTA(g,L"CATEGORIAS",g_fL,kMuted,side.X+16,side.Y+12);
        float cy=side.Y+34;float ch=40,cg=8;
        for(int i=0;i<4;++i){g_rcat[i]=RectF(side.X+10,cy,side.Width-20,ch);bool sel=(i==g_cat);Color fill=sel?Color(255,14,30,52):Color(255,9,13,19);Color brd=sel?kCyan:(g_hcat[i]?kLine:Color(255,30,40,56));float bw=sel?1.6f:1;RR(g,g_rcat[i],8,fill,brd,bw);StringFormat csf;csf.SetAlignment(StringAlignmentNear);csf.SetLineAlignment(StringAlignmentCenter);SolidBrush ct(sel?kCyan:kInk);RectF ctr(g_rcat[i].X+14,g_rcat[i].Y,g_rcat[i].Width-14,g_rcat[i].Height);g.DrawString(kCat[i],-1,g_fL,ctr,&csf,&ct);if(kSub[i][0]){SolidBrush mt(kMuted);g.DrawString(kSub[i],-1,g_fSm,PointF(g_rcat[i].X+14,g_rcat[i].Y+20),&mt);}cy+=ch+cg;}
        float cx=(float)SW+32;RectF cont(cx,bt,W-cx-16,bB-bt);RR(g,cont,10,kPanel,kLine,1);
        Pen ac(Color(160,0,198,240),1.6f);float c=cont.X,y=cont.Y,cw=18;g.DrawLine(&ac,c,y+cw,c,y);g.DrawLine(&ac,c,y,c+cw,y);float rx=cont.GetRight(),by=cont.GetBottom();g.DrawLine(&ac,rx,by-cw,rx,by);g.DrawLine(&ac,rx,by,rx-cw,by);

        if(g_cat==0){
            DTA(g,L"USUARIO - INFORMACOES",g_fL,kCyan,cont.X+20,cont.Y+16);float yy=cont.Y+46;
            DTA(g,(std::wstring(L"Login: ")+L"Aires").c_str(),g_fI,kInk,cont.X+20,yy);yy+=34;
            DTA(g,L"Senha: ********",g_fI,kMuted,cont.X+20,yy);yy+=34;
            DTA(g,g_log?L"Status: logado":L"Status: deslogado",g_fSm,g_log?kGreen:kRed,cont.X+20,yy);yy+=24;
            DTA(g,L"Conta local (Aires.cfg).",g_fSm,kMuted,cont.X+20,yy);
        }else if(g_cat==1){
            DTA(g,L"MENUS - FIVEM / BLOODSTRIKE",g_fL,kCyan,cont.X+20,cont.Y+16);
            int idx[4],n=0;for(int i=0;i<g_nt;++i)if(g_tgt[i].cat==1&&n<4)idx[n++]=i;g_sn=n;
            float ty=cont.Y+46,tw=(cont.Width-40-8)/2,th=44;
            for(int t=0;t<n;++t){int ti=idx[t];RectF r;t%2==0?r=RectF(cont.X+20,ty+(t/2)*(th+10),tw,th):r=RectF(cont.X+20+tw+8,ty+(t/2)*(th+10),tw,th);g_rsel[t]=r;bool sel=(ti==g_sel);Color fill=sel?Color(255,14,30,52):Color(255,9,13,19);Color brd=sel?kCyan:(g_hsel[t]?kLine:Color(255,30,40,56));float bw=sel?1.6f:1;RR(g,r,8,fill,brd,bw);StringFormat tsf;tsf.SetAlignment(StringAlignmentCenter);tsf.SetLineAlignment(StringAlignmentCenter);SolidBrush tt(sel?kCyan:kInk);g.DrawString(g_tgt[ti].lbl,-1,g_fL,r,&tsf,&tt);}
            for(int t=n;t<4;++t)g_rsel[t]=RectF(0,0,0,0);
            int rows=(n+1)/2;float iy=ty+rows*(th+10)+8;g_ri=RectF(cont.X+20,iy,cont.Width-40,46);
            Color ic1=kCyan,ic2=kBlue;if(g_pi){ic1=Color(255,0,150,190);ic2=Color(255,0,80,200);}else if(g_hi){ic1=Color(255,40,220,255);ic2=Color(255,30,140,255);}
            GraphicsPath ip;float id=16;ip.AddArc(g_ri.X,g_ri.Y,id,id,180,90);ip.AddArc(g_ri.GetRight()-id,g_ri.Y,id,id,270,90);ip.AddArc(g_ri.GetRight()-id,g_ri.GetBottom()-id,id,id,0,90);ip.AddArc(g_ri.X,g_ri.GetBottom()-id,id,id,90,90);ip.CloseFigure();
            if(g_hi&&!g_pi){Pen ig(Color(80,0,198,240),6);g.DrawPath(&ig,&ip);}
            LinearGradientBrush igr(g_ri,ic1,ic2,LinearGradientModeHorizontal);g.FillPath(&igr,&ip);
            g.DrawString(L"INJECT",-1,g_fB,g_ri,&sf,&wh);
            DTA(g,g_status,g_fSm,g_sc,cont.X+20,g_ri.GetBottom()+10);
        }else if(g_cat==2){
            DTA(g,L"SPOOFER - HWID / MAC / SERIAL",g_fL,kCyan,cont.X+20,cont.Y+16);
            const wchar_t* spOpts[]={L"HWID Spoof",L"MAC Address Spoof",L"Disk Serial Spoof",L"SMBIOS Spoof",L"GPU Spoof",L"CPU Spoof"};
            float sy=cont.Y+46;
            for(int s=0;s<6;++s){
                RectF sr(cont.X+20,sy,cont.Width-40,30);
                RR(g,sr,6,Color(255,9,13,19),kLine,1);
                SolidBrush dot(g_game?kGreen:kMuted);g.FillEllipse(&dot,RectF(sr.X+10,sr.Y+10,10,10));
                DTA(g,spOpts[s],g_fI,kInk,sr.X+28,sr.Y+6);
                DTA(g,s%2==0?L"[ON]":L"[OFF]",g_fSm,s%2==0?kGreen:kMuted,sr.GetRight()-50,sr.Y+9);
                sy+=36;
            }
            RectF sbtn(cont.X+20,sy+8,cont.Width-40,42);
            Color sc1=kCyan,sc2=kBlue;
            GraphicsPath sp;float sd=14;sp.AddArc(sbtn.X,sbtn.Y,sd,sd,180,90);sp.AddArc(sbtn.GetRight()-sd,sbtn.Y,sd,sd,270,90);sp.AddArc(sbtn.GetRight()-sd,sbtn.GetBottom()-sd,sd,sd,0,90);sp.AddArc(sbtn.X,sbtn.GetBottom()-sd,sd,sd,90,90);sp.CloseFigure();
            LinearGradientBrush sgr(sbtn,sc1,sc2,LinearGradientModeHorizontal);g.FillPath(&sgr,&sp);
            g.DrawString(L"APPLY SPOOF",-1,g_fB,sbtn,&sf,&wh);
            DTA(g,L"Status: pronto para spoof",g_fSm,kGreen,cont.X+20,sbtn.GetBottom()+8);
        }else{
            DTA(g,L"IPTV - CANAIS",g_fL,kCyan,cont.X+20,cont.Y+16);
            const int vis=6; float iy=cont.Y+46;
            for(int v=0;v<vis;++v){
                int ci=g_iptvScroll+v; if(ci>=g_niptv) break;
                RectF cr(cont.X+20,iy,cont.Width-40,30);
                g_riptv[ci]=cr;
                bool sel=(ci==g_iptvSel);
                Color fill=sel?Color(255,14,30,52):Color(255,9,13,19);
                Color brd=sel?kCyan:(g_hiptv[ci]?kLine:Color(255,30,40,56));
                RR(g,cr,6,fill,brd,sel?1.6f:1);
                SolidBrush dot(sel?kCyan:kMuted);g.FillEllipse(&dot,RectF(cr.X+10,cr.Y+10,10,10));
                DTA(g,g_iptv[ci].name,g_fI,sel?kCyan:kInk,cr.X+28,cr.Y+6);
                DTA(g,ci==0?L"[LIVE]":L"[OFF]",g_fSm,ci==0?kRed:kMuted,cr.GetRight()-50,cr.Y+9);
                iy+=36;
            }
            for(int ci=0;ci<g_niptv;++ci) if(ci<g_iptvScroll||ci>=g_iptvScroll+vis) g_riptv[ci]=RectF(0,0,0,0);
            RectF pbtn(cont.X+20,iy+8,cont.Width-40,42);
            g_rplay=pbtn;
            Color pc1=g_pplay?Color(255,0,150,190):kCyan,pc2=g_pplay?Color(255,0,80,200):kBlue;
            if(g_hplay&&!g_pplay){pc1=Color(255,40,220,255);pc2=Color(255,30,140,255);}
            GraphicsPath pp2;float pd=14;pp2.AddArc(pbtn.X,pbtn.Y,pd,pd,180,90);pp2.AddArc(pbtn.GetRight()-pd,pbtn.Y,pd,pd,270,90);pp2.AddArc(pbtn.GetRight()-pd,pbtn.GetBottom()-pd,pd,pd,0,90);pp2.AddArc(pbtn.X,pbtn.GetBottom()-pd,pd,pd,90,90);pp2.CloseFigure();
            if(g_hplay&&!g_pplay){Pen ig(Color(80,0,198,240),6);g.DrawPath(&ig,&pp2);}
            LinearGradientBrush pgr(pbtn,pc1,pc2,LinearGradientModeHorizontal);g.FillPath(&pgr,&pp2);
            g.DrawString(L"PLAY", -1,g_fB,pbtn,&sf,&wh);
            std::wstring st=g_iptvSel>=0&&g_iptvSel<g_niptv?(std::wstring(L"Selecionado: ")+g_iptv[g_iptvSel].name):L"Status: selecione um canal";
            DTA(g,st,g_fSm,g_iptvSel>=0?kGreen:kMuted,cont.X+20,pbtn.GetBottom()+8);
            if(g_niptv>vis){DTA(g,std::wstring(L"scroll: ")+std::to_wstring(g_iptvScroll+1)+L"/"+std::to_wstring(g_niptv-vis+1),g_fSm,kMuted,cont.X+20+cont.Width-120,pbtn.GetBottom()+8);}
        }

        float fy=H-24;SolidBrush dot(g_game?kGreen:kRed);g.FillEllipse(&dot,RectF(22,fy+3,7,7));
        const wchar_t*gl=g_cat==0?L"INFO":g_cat==1?L"MENUS":g_cat==2?L"SPOOFER":L"IPTV";
        DTA(g,gl,g_fSm,kMuted,36,fy);
        if(g_has&&g_cat==1){std::wstring f=g_tpath;size_t c=f.find_last_of(L"\\/");if(c!=std::wstring::npos)f=f.substr(c+1);DTA(g,f,g_fSm,Color(90,90,110,130),W-260,fy);}
        DTA(g,L"v1.0",g_fSm,Color(110,90,110,130),W-52,fy);
        {HDC _hdc=GetDC(hwnd);BitBlt(_hdc,0,0,(int)W,(int)H,g_memDC,0,0,SRCCOPY);ReleaseDC(hwnd,_hdc);}
    }

    bool InitBB(){HDC sc=GetDC(nullptr);g_memDC=CreateCompatibleDC(sc);g_memBmp=CreateCompatibleBitmap(sc,W,H);g_oldBmp=(HBITMAP)SelectObject(g_memDC,g_memBmp);ReleaseDC(nullptr,sc);return g_memDC&&g_memBmp;}
    void InitF(){g_fh=new FontFamily(L"Bahnschrift SemiBold");if(!g_fh->IsAvailable()){delete g_fh;g_fh=new FontFamily(L"Segoe UI");}g_fb=new FontFamily(L"Segoe UI");g_fT=new Font(g_fh,21,FontStyleBold,UnitPixel);g_fS=new Font(g_fb,9.5f,FontStyleRegular,UnitPixel);g_fL=new Font(g_fb,10,FontStyleBold,UnitPixel);g_fI=new Font(g_fb,14,FontStyleRegular,UnitPixel);g_fB=new Font(g_fh,15,FontStyleBold,UnitPixel);g_fSm=new Font(g_fb,10,FontStyleRegular,UnitPixel);}
    void FreeF(){delete g_fT;delete g_fS;delete g_fL;delete g_fI;delete g_fB;delete g_fSm;delete g_fh;delete g_fb;}
    bool Hit(const RectF&r,int x,int y){return r.Width>0&&(float)x>=r.X&&(float)x<=r.GetRight()&&(float)y>=r.Y&&(float)y<=r.GetBottom();}

    LRESULT CALLBACK WndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
        switch(msg){
        case WM_CREATE:{InitBB();InitF();g_fu=true;g_sel=0;g_cat=0;g_view=1;g_log=true;g_user=L"";g_pass=L"";RefreshTgt();g_game=true;SetTimer(hwnd,1,33,nullptr);SetFocus(hwnd);return 0;}
        case WM_TIMER:if(wp==1){g_pulse=(float)((sin(GetTickCount64()*0.002)+1.0)*0.5);g_caret=((GetTickCount64()/500)%2)==0;InvalidateRect(hwnd,nullptr,FALSE);}return 0;
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{PAINTSTRUCT ps;BeginPaint(hwnd,&ps);Paint(hwnd);EndPaint(hwnd,&ps);return 0;}
        case WM_NCHITTEST:{POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(hwnd,&pt);if(pt.y<HH&&pt.x<W-52)return HTCAPTION;return HTCLIENT;}
        case WM_MOUSEMOVE:{int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);bool oc=x>=W-44&&x<=W-20&&y>=14&&y<=38;bool oj=(g_view==1&&g_cat==1)&&Hit(g_ri,x,y);bool op=(g_view==1&&g_cat==3)&&Hit(g_rplay,x,y);bool ol=(g_view==0)&&Hit(g_rl,x,y);bool dirty=oc!=g_hc||oj!=g_hi||ol!=g_hl||op!=g_hplay;g_hc=oc;g_hi=oj;g_hl=ol;g_hplay=op;if(g_view==1){for(int i=0;i<4;++i){bool o=Hit(g_rcat[i],x,y);if(o!=g_hcat[i])dirty=true;g_hcat[i]=o;}int idx[4],n=0;for(int i=0;i<g_nt;++i)if(g_tgt[i].cat==1&&n<4)idx[n++]=i;for(int t=0;t<n;++t){bool o=Hit(g_rsel[t],x,y);if(o!=g_hsel[t])dirty=true;g_hsel[t]=o;}for(int ci=0;ci<g_niptv;++ci){bool o=Hit(g_riptv[ci],x,y);if(o!=g_hiptv[ci]&&g_cat==3)dirty=true;if(g_cat==3)g_hiptv[ci]=o;}}TRACKMOUSEEVENT tme{sizeof(tme),TME_LEAVE,hwnd,0};TrackMouseEvent(&tme);if(dirty)InvalidateRect(hwnd,nullptr,FALSE);return 0;}
        case WM_MOUSELEAVE:{g_hc=false;g_hi=false;g_hl=false;g_hplay=false;for(int i=0;i<4;++i){g_hcat[i]=false;g_hsel[i]=false;}for(int i=0;i<g_niptv;++i)g_hiptv[i]=false;InvalidateRect(hwnd,nullptr,FALSE);return 0;}
        case WM_LBUTTONDOWN:{int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);if(x>=W-44&&x<=W-20&&y>=14&&y<=38){PostMessageW(hwnd,WM_CLOSE,0,0);return 0;}if(g_view==0){if(Hit(g_ru,x,y)){g_fu=true;g_fp=false;}else if(Hit(g_rp,x,y)){g_fp=true;g_fu=false;}else if(Hit(g_rl,x,y)){g_fu=false;g_fp=false;g_pl=true;SetFocus(hwnd);}else{g_fu=false;g_fp=false;}}else{for(int i=0;i<4;++i)if(Hit(g_rcat[i],x,y)){g_cat=i;RefreshTgt();g_game=true;g_inj=false;g_status=std::wstring(L"categoria: ")+kCat[i];g_sc=kCyan;InvalidateRect(hwnd,nullptr,FALSE);return 0;}if(g_cat==1){int idx[4],n=0;for(int i=0;i<g_nt;++i)if(g_tgt[i].cat==1&&n<4)idx[n++]=i;for(int t=0;t<n;++t)if(Hit(g_rsel[t],x,y)){g_sel=idx[t];g_tpath=FindTgt(g_sel);g_has=!g_tpath.empty();g_status=g_has?(std::wstring(L"selecionado: ")+g_tgt[g_sel].lbl):(std::wstring(g_tgt[g_sel].lbl)+L" nao encontrado");g_sc=g_has?kCyan:kRed;InvalidateRect(hwnd,nullptr,FALSE);return 0;}}if(g_cat==3){for(int ci=0;ci<g_niptv;++ci)if(Hit(g_riptv[ci],x,y)){g_iptvSel=ci;g_status=std::wstring(L"selecionado: ")+g_iptv[ci].name;g_sc=kCyan;InvalidateRect(hwnd,nullptr,FALSE);return 0;}if(Hit(g_rplay,x,y)){g_pplay=true;SetFocus(hwnd);}}if(Hit(g_ri,x,y)){g_pi=true;SetFocus(hwnd);}}InvalidateRect(hwnd,nullptr,FALSE);return 0;}
        case WM_LBUTTONUP:{if(g_view==0&&g_pl){g_pl=false;DoLogin();InvalidateRect(hwnd,nullptr,FALSE);}if(g_view==1&&g_pi){g_pi=false;DoInj();InvalidateRect(hwnd,nullptr,FALSE);}if(g_view==1&&g_pplay){g_pplay=false;DoPlay();InvalidateRect(hwnd,nullptr,FALSE);}return 0;}
        case WM_CHAR:{if(g_view==0){if(g_fu){if(wp==VK_BACK){if(!g_user.empty())g_user.pop_back();}else if(wp>=32&&wp<127&&g_user.size()<24)g_user.push_back((wchar_t)wp);}else if(g_fp){if(wp==VK_BACK){if(!g_pass.empty())g_pass.pop_back();}else if(wp>=32&&wp<127&&g_pass.size()<24)g_pass.push_back((wchar_t)wp);}InvalidateRect(hwnd,nullptr,FALSE);}return 0;}
        case WM_KEYDOWN:{if(g_view==0&&wp==VK_RETURN){DoLogin();InvalidateRect(hwnd,nullptr,FALSE);}if(g_view==1&&wp==VK_RETURN){DoInj();InvalidateRect(hwnd,nullptr,FALSE);}if(g_view==0&&wp==VK_TAB){g_fu=!g_fu;g_fp=!g_fp;InvalidateRect(hwnd,nullptr,FALSE);}return 0;}
        case WM_MOUSEWHEEL:{if(g_view==1&&g_cat==3){int d=GET_WHEEL_DELTA_WPARAM(wp);if(d>0){if(g_iptvScroll>0)g_iptvScroll--;}else{if(g_iptvScroll+6<g_niptv)g_iptvScroll++;}InvalidateRect(hwnd,nullptr,FALSE);}return 0;}
        case WM_CLOSE:DestroyWindow(hwnd);return 0;
        case WM_DESTROY:{KillTimer(hwnd,1);if(g_oldBmp)SelectObject(g_memDC,g_oldBmp);if(g_memBmp)DeleteObject(g_memBmp);if(g_memDC)DeleteDC(g_memDC);FreeF();PostQuitMessage(0);return 0;}
        }
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
}

int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR,int){

    GdiplusStartupInput gi;ULONG_PTR t=0;if(GdiplusStartup(&t,&gi,nullptr)!=Ok)return 1;
    WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.style=CS_HREDRAW|CS_VREDRAW|CS_DBLCLKS;wc.lpfnWndProc=WndProc;wc.hInstance=inst;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"AiresLauncherWnd";wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    if(!RegisterClassExW(&wc)){GdiplusShutdown(t);return 1;}
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    int x=work.left+((work.right-work.left)-W)/2;int y=work.top+((work.bottom-work.top)-H)/2;
    HWND hwnd=CreateWindowExW(WS_EX_APPWINDOW|WS_EX_TOPMOST,L"AiresLauncherWnd",kTitle,WS_POPUP,x,y,W,H,nullptr,nullptr,inst,nullptr);
    if(!hwnd){GdiplusShutdown(t);return 2;}
    ShowWindow(hwnd,SW_SHOWNORMAL);UpdateWindow(hwnd);
    HWND hwndFore=GetForegroundWindow();
    DWORD dwFore=hwndFore?GetWindowThreadProcessId(hwndFore,nullptr):0;
    DWORD dwCur=GetCurrentThreadId();
    if(dwFore&&dwFore!=dwCur)AttachThreadInput(dwFore,dwCur,TRUE);
    SetForegroundWindow(hwnd);
    BringWindowToTop(hwnd);
    if(dwFore&&dwFore!=dwCur)AttachThreadInput(dwFore,dwCur,FALSE);
    SetWindowPos(hwnd,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW);
    SetWindowPos(hwnd,HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW);
    MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    GdiplusShutdown(t);return (int)msg.wParam;
}
