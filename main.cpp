#include <SFML/Graphics.hpp>
#include "algorithms.h"
#include <string>
#include <sstream>
#include <iomanip>
#include <windows.h>


//  WINDOW SIZE 
const int WIN_W = 2000;
const int WIN_H = 1480;

// Resolution-independence scale factors (designed at 1440 x 860)
const float SX = WIN_W / 1440.f;
const float SY = WIN_H / 860.f;

// Derived layout — all positions scale automatically
const float LP_X  = 12.f  * SX;
const float LP_W  = 308.f * SX;
const float RP_X  = 328.f * SX;
const float BAR_H = 56.f  * SY;

// CPU screen Y positions
const float C_IB_Y1 = 118.f * SY;
const float C_IB_Y2 = 182.f * SY;
const float C_BTN_Y = 228.f * SY;
const float C_TBL_Y = 270.f * SY;
const float C_ALG_Y = 498.f * SY;
const float C_Q_Y   = 543.f * SY;
const float C_RUN_Y = 665.f * SY;

// Memory screen Y positions
const float M_FC_Y  = 118.f * SY;
const float M_REF_Y = 192.f * SY;
const float M_ALG_Y = 282.f * SY;
const float M_RUN_Y = 648.f * SY;
const float M_CLR_Y = 700.f * SY;

// Common scaled sizes
const float IB_W   = 80.f  * SX;
const float IB_H   = 34.f  * SY;
const float BTN_H  = 34.f  * SY;
const float RUN_H  = 44.f  * SY;
const float TBL_RH = 22.f  * SY;
const float ALG_BH = 32.f  * SY;


//  COLOUR PALETTE

sf::Color C_BG   (247, 243, 240);
sf::Color C_PANEL(255, 252, 250);
sf::Color C_BAR  (147,  71,  97);
sf::Color C_ACC  (173,  92, 113);
sf::Color C_GRN  ( 83, 125,  93);
sf::Color C_PNK  (188, 124, 124);
sf::Color C_PUR  (116,  69, 119);
sf::Color C_BLU  ( 91, 192, 248);
sf::Color C_LBLU (141, 203, 230);
sf::Color C_GRN2 (115, 148, 107);
sf::Color C_DARK ( 42,  32,  38);
sf::Color C_GREY (145, 135, 140);
sf::Color C_WHT  (255, 255, 255);

sf::Color C_CPU_TINT(147,  71,  97, 18);
sf::Color C_MEM_TINT( 91, 192, 248, 18);

sf::Color PCOL[10] = {
    {173, 92,113}, { 91,192,248}, {115,148,107}, {188,124,124},
    {116, 69,119}, {158,188,138}, {147, 71, 97}, { 83,125, 93},
    {210,158,100}, { 70,140,180}
};

sf::Font gFont;


//  INPUT BOX

struct IBox {
    float x, y, w, h;
    std::string val, lbl;
    bool active, numOnly;
    int maxLen;
    IBox() : x(0),y(0),w(80),h(34),active(false),numOnly(true),maxLen(3){}
    IBox(float _x,float _y,float _w,float _h,const char* l,int ml=2,bool num=true)
        : x(_x),y(_y),w(_w),h(_h),lbl(l),maxLen(ml),numOnly(num),active(false){}
    bool hit(float mx,float my){ return mx>=x&&mx<=x+w&&my>=y&&my<=y+h; }
};

IBox* gActiveBox = nullptr;
bool  refActive  = false;
IBox  ib_pid, ib_arr, ib_bur, ib_pri, ib_q, ib_fc;

void initBoxes(){
    float gap = 14.f * SX;
    float col2x = LP_X + 14.f*SX + IB_W + gap;
    ib_pid = IBox(LP_X+14.f*SX, C_IB_Y1, IB_W, IB_H, "Process ID", 2, true);
    ib_arr = IBox(col2x,         C_IB_Y1, IB_W, IB_H, "Arrival",    2, true);
    ib_bur = IBox(LP_X+14.f*SX, C_IB_Y2, IB_W, IB_H, "Burst Time", 2, true);
    ib_pri = IBox(col2x,         C_IB_Y2, IB_W, IB_H, "Priority",   2, true);
    ib_q   = IBox(LP_X+100.f*SX, C_Q_Y,  60.f*SX, IB_H, "", 2, true);
    ib_fc  = IBox(LP_X+10.f*SX,  M_FC_Y, 65.f*SX, IB_H, "Frame Count", 1, true);
    ib_fc.val = "3";
}


//  APP STATE

enum Screen { MENU, CPU_SCR, MEM_SCR };
Screen scr = MENU;

Process    procs[MAX_P];
int        proc_n  = 0;
GanttBlock gantt[MAX_GANTT];
int        gantt_n = 0;
bool       cpu_ran = false;
int        cpu_algo= 0;

int     mPages[MAX_PGS];
int     mPn     = 0;
int     mFC     = 3;
int     mAlgo   = 0;
MemStep mSteps[MAX_STEPS];
int     mSn     = 0;
int     mFaults = 0;
bool    mem_ran = false;
std::string refInput = "";


//  DRAW HELPERS

void dR(sf::RenderWindow& w, float x, float y, float ww, float hh,
        sf::Color fill, sf::Color ol=sf::Color::Transparent, float t=0.f){
    sf::RectangleShape r({ww,hh});
    r.setPosition(x,y); r.setFillColor(fill);
    if(t>0.f){ r.setOutlineThickness(t); r.setOutlineColor(ol); }
    w.draw(r);
}

void dT(sf::RenderWindow& w, const std::string& s, float x, float y,
        int sz=14, sf::Color c=sf::Color(42,32,38), bool bold=false){
    sf::Text t(s, gFont, (unsigned)sz);
    t.setPosition(x,y); t.setFillColor(c);
    if(bold) t.setStyle(sf::Text::Bold);
    w.draw(t);
}

// Solid filled button
void dBtn(sf::RenderWindow& w, float x, float y, float ww, float hh,
          const std::string& lbl, sf::Color bg, int tsz=14){
    dR(w, x+2.f*SX, y+3.f*SY, ww, hh, sf::Color(0,0,0,28));
    dR(w, x, y, ww, hh, bg, sf::Color(0,0,0,40), 1.5f);
    dR(w, x+2.f*SX, y+1.f*SY, ww-4.f*SX, 2.f*SY, sf::Color(255,255,255,40));
    sf::Text t(lbl, gFont, (unsigned)tsz);
    t.setFillColor(C_WHT);
    auto b=t.getLocalBounds();
    t.setPosition(x+(ww-b.width)/2.f-b.left, y+(hh-b.height)/2.f-b.top-1.f);
    w.draw(t);
}

// Pill toggle — filled when active, outlined/ghost when inactive
void dPill(sf::RenderWindow& w, float x, float y, float ww, float hh,
           const std::string& lbl, sf::Color col, bool active, int tsz=14){
    if(active){
        dR(w, x+2.f*SX, y+3.f*SY, ww, hh, sf::Color(0,0,0,28));
        dR(w, x, y, ww, hh, col, sf::Color(0,0,0,50), 1.5f);
        dR(w, x+2.f*SX, y+1.f*SY, ww-4.f*SX, 2.f*SY, sf::Color(255,255,255,50));
        sf::Text t(lbl, gFont, (unsigned)tsz); t.setFillColor(C_WHT);
        auto b=t.getLocalBounds();
        t.setPosition(x+(ww-b.width)/2.f-b.left, y+(hh-b.height)/2.f-b.top-1.f);
        w.draw(t);
    } else {
        dR(w, x, y, ww, hh, sf::Color(255,255,255,10), col, 1.5f);
        sf::Text t(lbl, gFont, (unsigned)tsz);
        sf::Color tc(col.r*8/10, col.g*8/10, col.b*8/10, 210);
        t.setFillColor(tc);
        auto b=t.getLocalBounds();
        t.setPosition(x+(ww-b.width)/2.f-b.left, y+(hh-b.height)/2.f-b.top-1.f);
        w.draw(t);
    }
}

bool bHit(float mx,float my,float x,float y,float w,float h){
    return mx>=x&&mx<=x+w&&my>=y&&my<=y+h;
}

void dIBox(sf::RenderWindow& win, IBox& b){
    if(!b.lbl.empty())
        dT(win, b.lbl, b.x, b.y-18.f*SY, (int)(11.f*SY), C_GREY);
    dR(win, b.x+1.f*SX, b.y+2.f*SY, b.w, b.h, sf::Color(0,0,0,18));
    sf::Color bdr = b.active ? C_BLU : sf::Color(195,185,190);
    dR(win, b.x, b.y, b.w, b.h, C_WHT, bdr, b.active?2.f:1.5f);
    std::string d = b.val+(b.active?"|":"");
    sf::Text t(d, gFont, (unsigned)(13.f*SY));
    t.setPosition(b.x+7.f*SX, b.y+(b.h-14.f*SY)/2.f-1.f);
    t.setFillColor(C_DARK); win.draw(t);
}

void dTopBar(sf::RenderWindow& win, const std::string& sub){
    dR(win, 0,0,(float)WIN_W,BAR_H, C_BAR);
    dR(win, 0,BAR_H-2.f,(float)WIN_W,2.f, sf::Color(240, 230, 140));
    dT(win,"OS Simulator", 16.f*SX, 16.f*SY, (int)(21.f*SY), C_WHT, true);
    dT(win,sub, 175.f*SX, 21.f*SY, (int)(13.f*SY), sf::Color(255,215,225));
    float bw=102.f*SX, bh=34.f*SY;
    dPill(win,(float)WIN_W-bw-16.f*SX, 11.f*SY, bw, bh, " Back", C_PUR, true, (int)(13.f*SY));
}

std::string toS(int n){ return std::to_string(n); }
int toI(const std::string& s){
    if(s.empty()) return 0;
    try{ return std::stoi(s); } catch(...){ return 0; }
}


//  GANTT CHART

void drawGantt(sf::RenderWindow& win, float ox, float oy, float maxW){
    if(!gantt_n) return;
    int total=gantt[gantt_n-1].end;
    if(!total) return;
    float unit=maxW/(float)total;
    float bh=44.f*SY;
    dT(win,"Gantt Chart", ox, oy-22.f*SY, (int)(13.f*SY), C_DARK, true);
    dR(win, ox-2.f, oy-2.f, maxW+4.f, bh+4.f, sf::Color(232,225,230));
    for(int i=0;i<gantt_n;i++){
        float bx=ox+gantt[i].start*unit;
        float bw=(gantt[i].end-gantt[i].start)*unit-1.f;
        if(bw<1.f) bw=1.f;
        sf::Color col=(gantt[i].pid==-1)?sf::Color(198,192,196):PCOL[(gantt[i].pid-1)%10];
        dR(win,bx,oy,bw,bh,col,sf::Color(0,0,0,28),1.f);
        if(bw>20.f*SX){
            std::string lb=(gantt[i].pid==-1)?"IDLE":"P"+toS(gantt[i].pid);
            sf::Text t(lb,gFont,(unsigned)(11.f*SY));
            t.setFillColor(sf::Color(255,255,255,220));
            auto bb=t.getLocalBounds();
            t.setPosition(bx+(bw-bb.width)/2.f-bb.left, oy+(bh-bb.height)/2.f-bb.top);
            win.draw(t);
        }
    }
    dR(win,ox,oy+bh,maxW,2.f,sf::Color(130,118,124));
    for(int i=0;i<gantt_n;i++){
        float tx=ox+gantt[i].start*unit;
        dR(win,tx,oy+bh,1.5f,7.f*SY,sf::Color(115,105,110));
        dT(win,toS(gantt[i].start),tx-5.f,oy+bh+9.f*SY,(int)(10.f*SY),C_GREY);
    }
    float lx=ox+total*unit;
    dR(win,lx,oy+bh,1.5f,7.f*SY,sf::Color(115,105,110));
    dT(win,toS(total),lx-5.f,oy+bh+9.f*SY,(int)(10.f*SY),C_GREY);
}

//  gui MAIN MENU  

void drawMenu(sf::RenderWindow& win){
    dR(win,0,0,(float)WIN_W,(float)WIN_H,C_BG);

    // Header
    float hdrH=108.f*SY;
    dR(win,0,0,(float)WIN_W,hdrH,C_BAR);
    dR(win,0,hdrH-2.f,(float)WIN_W,2.f,sf::Color(110,50,70));
    sf::Text titleText("CPU Scheduling and Memory Management Simulator", gFont, (unsigned)(32.f*SY));
    titleText.setStyle(sf::Text::Bold);
    titleText.setFillColor(C_WHT);
    float tx = (float)WIN_W/2.f - titleText.getLocalBounds().width/2.f - titleText.getLocalBounds().left;
    titleText.setPosition(tx, 14.f*SY);
    win.draw(titleText);

    // Full-height panels
    float panelTop = hdrH + 14.f * SY;
    float panelH = (float)WIN_H - panelTop - 48.f * SY;
    float gap = 18.f * SX;
    float cardW = ((float)WIN_W - gap) / 2.f;

    // divider
    dR(win,cardW-1.f,panelTop,2.f,panelH,sf::Color(195,180,188));

    // --- CPU panel (left) ---
    dR(win,0.f,panelTop,cardW,panelH,sf::Color(255,251,241));   // FFFBF1
    dR(win,0.f,panelTop,cardW,6.f*SY,C_ACC);   // accent strip

    float cx=60.f*SX, cy=panelTop+46.f*SY;

    // colour swatches
    for(int i=0;i<5;i++)
        dR(win,cx+i*52.f*SX,cy,48.f*SX,10.f*SY,PCOL[i]);

    dT(win,"CPU Scheduling",cx,cy+20.f*SY,(int)(28.f*SY),C_DARK,true);
    dT(win,"Process scheduling simulation & visualisation",
       cx,cy+60.f*SY,(int)(13.f*SY),C_GREY);
    dR(win,cx,cy+82.f*SY,cardW-120.f*SX,1.f,sf::Color(205,190,197));
    dT(win,"Supported Algorithms:",cx,cy+94.f*SY,(int)(12.f*SY),C_GREY,true);

    struct AlgInfo { const char* tag; const char* name; };
    AlgInfo ca[3]={{"FCFS","First Come First Serve"},
                   {"SJF", "Shortest Job First "},
                   {"RR",  "Round Robin "}};
    for(int i=0;i<3;i++){
        float ry=cy+116.f*SY+i*36.f*SY;
        float bw2=46.f*SX, bh2=22.f*SY;
        dR(win,cx,ry,bw2,bh2,sf::Color(173,92,113,40),C_ACC,1.2f);
        dT(win,ca[i].tag,cx+4.f*SX,ry+3.f*SY,(int)(10.f*SY),C_ACC,true);
        dT(win,ca[i].name,cx+bw2+8.f*SX,ry+3.f*SY,(int)(12.f*SY),C_DARK);
    }
    dR(win,cx,cy+230.f*SY,cardW-120.f*SX,1.f,sf::Color(205,190,197));
    dT(win,"Outputs:  Gantt Chart   |   Waiting Time   |   Turnaround Time",
       cx,cy+242.f*SY,(int)(11.f*SY),C_GREY);

    float btnW=240.f*SX,btnH=48.f*SY;
    float btnY=panelTop+panelH-96.f*SY;
    dBtn(win,cardW/2.f-btnW/2.f,btnY,btnW,btnH,"Open CPU Module  ",C_ACC,(int)(14.f*SY));

    // --- Memory panel (right) ---
    dR(win,cardW+gap,panelTop,cardW,panelH,sf::Color(232,249,253)); // E8F9FD
    dR(win,cardW+gap,panelTop,cardW,6.f*SY,C_BLU);   // accent strip

    float mx2=cardW+gap+60.f*SX, my2=panelTop+46.f*SY;
    for(int i=0;i<4;i++)
        dR(win,mx2+i*60.f*SX,my2,52.f*SX,10.f*SY,
           sf::Color(91,192,(sf::Uint8)(140+i*30)));

    dT(win,"Memory Management",mx2,my2+20.f*SY,(int)(28.f*SY),C_DARK,true);
    dT(win,"Page replacement simulation & frame visualisation",
       mx2,my2+60.f*SY,(int)(13.f*SY),C_GREY);
    dR(win,mx2,my2+82.f*SY,cardW-120.f*SX,1.f,sf::Color(190,210,222));
    dT(win,"Supported Algorithms:",mx2,my2+94.f*SY,(int)(12.f*SY),C_GREY,true);

    AlgInfo ma[2]={{"FIFO","First In First Out"},
                   {"LRU", "Least Recently Used"},
                 };
    for(int i=0;i<2;i++){
        float ry=my2+116.f*SY+i*36.f*SY;
        float bw2=46.f*SX,bh2=22.f*SY;
        dR(win,mx2,ry,bw2,bh2,sf::Color(91,192,248,40),C_BLU,1.2f);
        dT(win,ma[i].tag,mx2+4.f*SX,ry+3.f*SY,(int)(10.f*SY),C_BLU,true);
        dT(win,ma[i].name,mx2+bw2+8.f*SX,ry+3.f*SY,(int)(12.f*SY),C_DARK);
    }
    dR(win,mx2,my2+230.f*SY,cardW-120.f*SX,1.f,sf::Color(190,210,222));
    dT(win,"Outputs:  Frame States   |   Page Faults   |   Hit / Miss",
       mx2,my2+242.f*SY,(int)(11.f*SY),C_GREY);

    dBtn(win,cardW+gap+cardW/2.f-btnW/2.f,btnY,btnW,btnH,"Open Memory Module ",C_BLU,(int)(14.f*SY));

    // Footer
    float fy=(float)WIN_H-36.f*SY;
    dR(win,0.f,fy,(float)WIN_W,36.f*SY,sf::Color(147,71,97,20));
    dT(win,"  ",
       (float)WIN_W/2.f-220.f*SX,fy+10.f*SY,(int)(12.f*SY),C_GREY);
}


//  gui CPU SCREEN

void drawCPU(sf::RenderWindow& win){
    dR(win,0,0,(float)WIN_W,(float)WIN_H,C_BG);
    dTopBar(win,"  |  CPU Scheduling Module");

    // LEFT PANEL
    dR(win,LP_X,BAR_H,LP_W,(float)WIN_H-BAR_H-6.f,C_PANEL,sf::Color(195,185,190),1.f);
    dR(win,LP_X,BAR_H,LP_W,36.f*SY,C_CPU_TINT);
    dT(win,"Process Input",LP_X+10.f*SX,BAR_H+8.f*SY,(int)(13.f*SY),C_DARK,true);

    dIBox(win,ib_pid); dIBox(win,ib_arr);
    dIBox(win,ib_bur); dIBox(win,ib_pri);

    float addW=138.f*SX, clrW=142.f*SX;
    dBtn(win,LP_X+10.f*SX,C_BTN_Y,addW,BTN_H,"+ Add Process",C_GRN,(int)(12.f*SY));
    dBtn(win,LP_X+10.f*SX+addW+8.f*SX,C_BTN_Y,clrW,BTN_H,"Clear All",C_PNK,(int)(12.f*SY));

    // Process table
    float ty=C_TBL_Y;
    dR(win,LP_X,ty,LP_W,TBL_RH,sf::Color(147,71,97,32));
    const char* hdrs[]={"PID","AT","BT","PRI","WT","TAT"};
    float hx[]={8,52,98,144,190,240};
    for(int i=0;i<6;i++)
        dT(win,hdrs[i],LP_X+hx[i]*SX,ty+4.f*SY,(int)(11.f*SY),C_GREY,true);
    ty+=TBL_RH;
    int show=proc_n>9?9:proc_n;
    for(int i=0;i<show;i++){
        sf::Color rb=(i%2==0)?C_PANEL:sf::Color(248,242,246);
        dR(win,LP_X,ty,LP_W,TBL_RH,rb);
        dR(win,LP_X,ty,5.f*SX,TBL_RH,PCOL[(procs[i].pid-1)%10]);
        dT(win,"P"+toS(procs[i].pid), LP_X+10.f*SX, ty+3.f*SY,(int)(11.f*SY),C_DARK);
        dT(win,toS(procs[i].arrival),  LP_X+52.f*SX, ty+3.f*SY,(int)(11.f*SY),C_DARK);
        dT(win,toS(procs[i].burst),    LP_X+98.f*SX, ty+3.f*SY,(int)(11.f*SY),C_DARK);
        dT(win,toS(procs[i].priority), LP_X+144.f*SX,ty+3.f*SY,(int)(11.f*SY),C_DARK);
        if(cpu_ran){
            dT(win,toS(procs[i].wt),   LP_X+190.f*SX,ty+3.f*SY,(int)(11.f*SY),C_DARK);
            dT(win,toS(procs[i].tat),  LP_X+240.f*SX,ty+3.f*SY,(int)(11.f*SY),C_DARK);
        }
        ty+=TBL_RH;
    }
    if(proc_n>9)
        dT(win,"... +"+toS(proc_n-9)+" more",LP_X+10.f*SX,ty+2.f*SY,(int)(10.f*SY),C_GREY);

    // Algorithm pill-toggles
    dR(win,LP_X,C_ALG_Y-30.f*SY,LP_W,28.f*SY,C_CPU_TINT);
    dT(win,"Select Algorithm:",LP_X+8.f*SX,C_ALG_Y-24.f*SY,(int)(12.f*SY),C_DARK,true);
    dPill(win,LP_X+5.f*SX,   C_ALG_Y,88.f*SX, ALG_BH,"FCFS",       C_ACC,cpu_algo==0,(int)(12.f*SY));
    dPill(win,LP_X+100.f*SX, C_ALG_Y,88.f*SX, ALG_BH,"SJF",        C_ACC,cpu_algo==1,(int)(12.f*SY));
    dPill(win,LP_X+195.f*SX, C_ALG_Y,105.f*SX,ALG_BH,"Round Robin",C_ACC,cpu_algo==2,(int)(11.f*SY));

    if(cpu_algo==2){
        dT(win,"Quantum:",LP_X+8.f*SX,C_Q_Y+10.f*SY,(int)(12.f*SY),C_DARK);
        dIBox(win,ib_q);
    }
    dBtn(win,LP_X+10.f*SX,C_RUN_Y,LP_W-20.f*SX,RUN_H,"RUN SIMULATION",C_GRN,(int)(15.f*SY));

    // RIGHT PANEL
    float rw=(float)WIN_W-RP_X-8.f*SX;
    dR(win,RP_X,BAR_H,rw,(float)WIN_H-BAR_H-6.f,C_PANEL,sf::Color(195,185,190),1.f);
    dR(win,RP_X,BAR_H,rw,36.f*SY,C_MEM_TINT);
    dT(win,"Visualization",RP_X+15.f*SX,BAR_H+8.f*SY,(int)(13.f*SY),C_DARK,true);

    if(!cpu_ran){
        dT(win,"Add processes on the left, choose an algorithm,",
           RP_X+60.f*SX,(float)WIN_H/2.f-25.f*SY,(int)(16.f*SY),C_GREY);
        dT(win,"then click  RUN SIMULATION  to see results.",
           RP_X+80.f*SX,(float)WIN_H/2.f+8.f*SY,(int)(16.f*SY),C_GREY);
        return;
    }

    float rox=RP_X+22.f*SX, roy=135.f*SY;
    drawGantt(win,rox,roy,(float)WIN_W-RP_X-55.f*SX);

    float ry=roy+112.f*SY;
    dT(win,"Results Table",rox,ry,(int)(13.f*SY),C_DARK,true);
    ry+=22.f*SY;
    float tw=(float)WIN_W-RP_X-55.f*SX;
    float cx2[]={0,72,138,208,278,352,430};
    dR(win,rox,ry,tw,24.f*SY,sf::Color(147,71,97,32));
    const char* rh[]={"PID","Arrive","Burst","Start","Finish","Wait","TAT"};
    for(int i=0;i<7;i++)
        dT(win,rh[i],rox+cx2[i]*SX+5.f*SX,ry+5.f*SY,(int)(11.f*SY),C_GREY,true);
    ry+=24.f*SY;
    float totWT=0,totTAT=0;
    for(int i=0;i<proc_n;i++){
        sf::Color rb=(i%2==0)?C_PANEL:sf::Color(248,243,246);
        dR(win,rox,ry,tw,23.f*SY,rb);
        dR(win,rox,ry,5.f*SX,23.f*SY,PCOL[(procs[i].pid-1)%10]);
        dT(win,"P"+toS(procs[i].pid),      rox+cx2[0]*SX+8.f*SX,ry+4.f*SY,(int)(12.f*SY),C_DARK);
        dT(win,toS(procs[i].arrival),        rox+cx2[1]*SX+5.f*SX,ry+4.f*SY,(int)(12.f*SY),C_DARK);
        dT(win,toS(procs[i].burst),          rox+cx2[2]*SX+5.f*SX,ry+4.f*SY,(int)(12.f*SY),C_DARK);
        dT(win,toS(procs[i].start_time),     rox+cx2[3]*SX+5.f*SX,ry+4.f*SY,(int)(12.f*SY),C_DARK);
        dT(win,toS(procs[i].finish_time),    rox+cx2[4]*SX+5.f*SX,ry+4.f*SY,(int)(12.f*SY),C_DARK);
        dT(win,toS(procs[i].wt),             rox+cx2[5]*SX+5.f*SX,ry+4.f*SY,(int)(12.f*SY),C_DARK);
        dT(win,toS(procs[i].tat),            rox+cx2[6]*SX+5.f*SX,ry+4.f*SY,(int)(12.f*SY),C_DARK);
        totWT+=procs[i].wt; totTAT+=procs[i].tat;
        ry+=23.f*SY;
    }
    ry+=12.f*SY;
    if(proc_n>0){
        std::ostringstream s1,s2;
        s1<<std::fixed<<std::setprecision(2)<<"Avg Waiting Time:  "<<totWT/proc_n;
        s2<<std::fixed<<std::setprecision(2)<<"Avg Turnaround Time:  "<<totTAT/proc_n;
        dR(win,rox,      ry,310.f*SX,38.f*SY,sf::Color(173,92,113,20),C_ACC,1.5f);
        dT(win,s1.str(), rox+12.f*SX,ry+11.f*SY,(int)(13.f*SY),C_DARK);
        dR(win,rox+325.f*SX,ry,350.f*SX,38.f*SY,sf::Color(91,192,248,20),C_BLU,1.5f);
        dT(win,s2.str(), rox+338.f*SX,ry+11.f*SY,(int)(13.f*SY),C_DARK);
    }
}


//  gui MEMORY SCREEN

void drawMemory(sf::RenderWindow& win){
    dR(win,0,0,(float)WIN_W,(float)WIN_H,C_BG);
    dTopBar(win,"  |  Memory Management Module");

    // LEFT PANEL
    dR(win,LP_X,BAR_H,LP_W,(float)WIN_H-BAR_H-6.f,C_PANEL,sf::Color(195,185,190),1.f);
    dR(win,LP_X,BAR_H,LP_W,36.f*SY,C_MEM_TINT);
    dT(win,"Configuration",LP_X+10.f*SX,BAR_H+8.f*SY,(int)(13.f*SY),C_DARK,true);

    dIBox(win,ib_fc);
    dT(win,"(max 7)",LP_X+82.f*SX,M_FC_Y+8.f*SY,(int)(10.f*SY),C_GREY);

    // Reference string
    dT(win,"Page Reference String",LP_X+10.f*SX,M_REF_Y-18.f*SY,(int)(11.f*SY),C_GREY);
    float rbw=LP_W-20.f*SX;
    dR(win,LP_X+11.f*SX,M_REF_Y+2.f*SY,rbw,34.f*SY,sf::Color(0,0,0,18));
    sf::Color rbc=refActive?C_BLU:sf::Color(195,185,190);
    dR(win,LP_X+10.f*SX,M_REF_Y,rbw,34.f*SY,C_WHT,rbc,refActive?2.f:1.5f);
    if(refInput.empty()&&!refActive)
        dT(win,"e.g.  1 2 3 4 2 1 5",LP_X+14.f*SX,M_REF_Y+9.f*SY,(int)(12.f*SY),C_GREY);
    else{
        std::string d=refInput+(refActive?"|":"");
        sf::Text rt(d,gFont,(unsigned)(12.f*SY));
        rt.setPosition(LP_X+14.f*SX,M_REF_Y+9.f*SY);
        rt.setFillColor(C_DARK); win.draw(rt);
    }

    // Algorithm pill-toggles
    dR(win,LP_X,M_ALG_Y-28.f*SY,LP_W,26.f*SY,C_MEM_TINT);
    dT(win,"Select Algorithm:",LP_X+8.f*SX,M_ALG_Y-22.f*SY,(int)(12.f*SY),C_DARK,true);
    float mw=(LP_W-20.f*SX)/2.f-4.f*SX;
    dPill(win,LP_X+10.f*SX,          M_ALG_Y,mw,35.f*SY,"FIFO",C_BLU,mAlgo==0,(int)(14.f*SY));
    dPill(win,LP_X+10.f*SX+mw+8.f*SX,M_ALG_Y,mw,35.f*SY,"LRU", C_BLU,mAlgo==1,(int)(14.f*SY));

    dBtn(win,LP_X+10.f*SX,M_RUN_Y,LP_W-20.f*SX,RUN_H,"RUN SIMULATION",C_GRN,(int)(15.f*SY));
    dBtn(win,LP_X+10.f*SX,M_CLR_Y,LP_W-20.f*SX,BTN_H,"Clear",C_PNK,(int)(13.f*SY));

    // RIGHT PANEL
    float rw=(float)WIN_W-RP_X-8.f*SX;
    dR(win,RP_X,BAR_H,rw,(float)WIN_H-BAR_H-6.f,C_PANEL,sf::Color(195,185,190),1.f);
    dR(win,RP_X,BAR_H,rw,36.f*SY,C_MEM_TINT);
    dT(win,"Memory Frame Visualization",RP_X+15.f*SX,BAR_H+8.f*SY,(int)(13.f*SY),C_DARK,true);

    if(!mem_ran){
        dT(win,"Set frame count and page reference string,",
           RP_X+60.f*SX,(float)WIN_H/2.f-25.f*SY,(int)(16.f*SY),C_GREY);
        dT(win,"then click  RUN SIMULATION.",
           RP_X+110.f*SX,(float)WIN_H/2.f+8.f*SY,(int)(16.f*SY),C_GREY);
        return;
    }

    float sx2=RP_X+20.f*SX, sy2=105.f*SY;
    float cW=48.f*SX, cH=40.f*SY;
    float stepX=sx2+62.f*SX;
    float avW=(float)WIN_W-RP_X-95.f*SX;
    int   show=(int)(avW/cW); if(show>mSn) show=mSn;

    dT(win,"Page:",sx2,sy2+2.f*SY,(int)(12.f*SY),C_GREY,true);
    for(int i=0;i<show;i++){
        float cx3=stepX+i*cW;
        sf::Color hdr=mSteps[i].fault?sf::Color(200,65,65):sf::Color(83,148,107);
        dR(win,cx3,sy2,cW-3.f,24.f*SY,hdr,sf::Color(0,0,0,28),1);
        dT(win,toS(mSteps[i].page),cx3+13.f*SX,sy2+4.f*SY,(int)(12.f*SY),C_WHT);
    }
    float fhy=sy2+30.f*SY;
    dT(win,"F/H:",sx2,fhy+2.f*SY,(int)(11.f*SY),C_GREY);
    for(int i=0;i<show;i++){
        float cx3=stepX+i*cW; bool f=mSteps[i].fault;
        dT(win,f?"F":"H",cx3+16.f*SX,fhy+2.f*SY,(int)(11.f*SY),
           f?sf::Color(200,50,50):sf::Color(83,148,107));
    }
    for(int f=0;f<mFC;f++){
        float fy3=sy2+58.f*SY+f*(cH+4.f*SY);
        dT(win,"F"+toS(f+1),sx2,fy3+12.f*SY,(int)(11.f*SY),C_GREY);
        for(int i=0;i<show;i++){
            float cx3=stepX+i*cW;
            int   val=mSteps[i].frames[f];
            bool  newPl=mSteps[i].fault&&(val==mSteps[i].page)&&
                        (i==0||mSteps[i-1].frames[f]!=val);
            sf::Color bg=newPl?sf::Color(91,192,248,140):sf::Color(248,244,246);
            dR(win,cx3,fy3,cW-3.f,cH,bg,sf::Color(185,178,182),1);
            if(val!=-1) dT(win,toS(val),cx3+16.f*SX,fy3+11.f*SY,(int)(13.f*SY),C_DARK);
            else        dT(win,"-",     cx3+18.f*SX,fy3+11.f*SY,(int)(13.f*SY),C_GREY);
        }
    }
    float fy2s=sy2+65.f*SY+mFC*(cH+4.f*SY);
    dR(win,sx2,      fy2s,225.f*SX,40.f*SY,sf::Color(220,50,50,22), sf::Color(200,60,60,100),1.5f);
    dT(win,"Page Faults:  "+toS(mFaults),sx2+15.f*SX,fy2s+11.f*SY,(int)(14.f*SY),C_DARK,true);
    dR(win,sx2+240.f*SX,fy2s,210.f*SX,40.f*SY,sf::Color(83,148,107,22),C_GRN2,1.5f);
    dT(win,"Hits:  "+toS(mSn-mFaults),sx2+255.f*SX,fy2s+11.f*SY,(int)(14.f*SY),C_DARK,true);
    dT(win,"Total references:  "+toS(mSn),sx2,fy2s+52.f*SY,(int)(13.f*SY),C_DARK);
    if(mSn>0){
        std::ostringstream fr;
        fr<<std::fixed<<std::setprecision(1)<<"Fault Rate:  "<<(100.f*mFaults/mSn)<<"%";
        dT(win,fr.str(),sx2,fy2s+78.f*SY,(int)(13.f*SY),C_DARK);
    }
}


//  TEXT INPUT

void onText(sf::Uint32 ch){
    if(ch==8){
        if(refActive){if(!refInput.empty())refInput.pop_back();return;}
        if(gActiveBox&&!gActiveBox->val.empty())gActiveBox->val.pop_back();
        return;
    }
    if(ch<32) return;
    if(refActive){
        if((ch>='0'&&ch<='9')||ch==' ')
            if(refInput.size()<50) refInput+=(char)ch;
        return;
    }
    if(!gActiveBox) return;
    if(gActiveBox->numOnly&&!(ch>='0'&&ch<='9')) return;
    if((int)gActiveBox->val.size()>=gActiveBox->maxLen) return;
    gActiveBox->val+=(char)ch;
}

void deactivateAll(){
    gActiveBox=nullptr; refActive=false;
    ib_pid.active=ib_arr.active=ib_bur.active=ib_pri.active=false;
    ib_q.active=ib_fc.active=false;
}


//  SIMULATION RUNNERS 

void runCPU(){
    if(!proc_n) return;
    Process tmp[MAX_P];
    for(int i=0;i<proc_n;i++) tmp[i]=procs[i];
    gantt_n=0;
    if     (cpu_algo==0) run_fcfs(tmp,proc_n,gantt,gantt_n);
    else if(cpu_algo==1) run_sjf (tmp,proc_n,gantt,gantt_n);
    else{ int q=toI(ib_q.val); if(q<1)q=2; run_rr(tmp,proc_n,q,gantt,gantt_n); }
    for(int i=0;i<proc_n;i++)
        for(int j=0;j<proc_n;j++)
            if(procs[i].pid==tmp[j].pid){
                procs[i].wt=tmp[j].wt; procs[i].tat=tmp[j].tat;
                procs[i].finish_time=tmp[j].finish_time;
                procs[i].start_time=tmp[j].start_time; break;
            }
    cpu_ran=true;
}

void runMem(){
    mPn=0;
    std::istringstream ss(refInput); int x;
    while(ss>>x&&mPn<MAX_PGS) mPages[mPn++]=x;
    if(!mPn) return;
    int fc=toI(ib_fc.val); if(fc<1||fc>MAX_FRM) fc=3;
    mFC=fc; mSn=0; mFaults=0;
    if(mAlgo==0) run_fifo(mPages,mPn,mFC,mSteps,mSn,mFaults);
    else          run_lru (mPages,mPn,mFC,mSteps,mSn,mFaults);
    mem_ran=true;
}

// ================================================================
//  MAIN
// ================================================================
int main(){
    sf::RenderWindow win(
        sf::VideoMode(WIN_W,WIN_H),
        "OS Simulator  -  CPU Scheduling & Memory Management",
        sf::Style::Close|sf::Style::Titlebar
    );
    win.setFramerateLimit(60);
    if(!gFont.loadFromFile("arial.ttf"))
        if(!gFont.loadFromFile("C:\\Windows\\Fonts\\arial.ttf"))
            return -1;
    initBoxes();

    while(win.isOpen()){
        sf::Event e;
        while(win.pollEvent(e)){
            if(e.type==sf::Event::Closed) win.close();
            if(e.type==sf::Event::TextEntered) onText(e.text.unicode);

            if(e.type==sf::Event::MouseButtonPressed&&
               e.mouseButton.button==sf::Mouse::Left){
                float mx=(float)e.mouseButton.x, my=(float)e.mouseButton.y;
                deactivateAll();

                // MENU
                if(scr==MENU){
                float panelTop = 108.f*SY + 14.f*SY;
                float panelH = (float)WIN_H - panelTop - 48.f*SY;
                float gap = 18.f*SX;
                float cardW = ((float)WIN_W - gap) / 2.f;
                float btnW=240.f*SX,btnH=48.f*SY;
                float btnY=panelTop+panelH-96.f*SY;

                if(bHit(mx,my,cardW/2.f-btnW/2.f,btnY,btnW,btnH)) scr=CPU_SCR;
                if(bHit(mx,my,cardW+gap+cardW/2.f-btnW/2.f,btnY,btnW,btnH)) scr=MEM_SCR;
}

                // CPU SCREEN
                else if(scr==CPU_SCR){
                    float bw=102.f*SX,bh=34.f*SY;
                    if(bHit(mx,my,(float)WIN_W-bw-16.f*SX,11.f*SY,bw,bh)) scr=MENU;

                    if(ib_pid.hit(mx,my)){gActiveBox=&ib_pid;ib_pid.active=true;}
                    if(ib_arr.hit(mx,my)){gActiveBox=&ib_arr;ib_arr.active=true;}
                    if(ib_bur.hit(mx,my)){gActiveBox=&ib_bur;ib_bur.active=true;}
                    if(ib_pri.hit(mx,my)){gActiveBox=&ib_pri;ib_pri.active=true;}
                    if(ib_q.hit(mx,my)  ){gActiveBox=&ib_q;  ib_q.active=true;  }

                    float addW=138.f*SX,clrW=142.f*SX;
                    if(bHit(mx,my,LP_X+10.f*SX,C_BTN_Y,addW,BTN_H)&&proc_n<MAX_P){
                        int pid=toI(ib_pid.val),arr=toI(ib_arr.val),
                            bur=toI(ib_bur.val),pri=toI(ib_pri.val);
                        if(pid>0&&bur>0){
                            bool dup=false;
                            for(int i=0;i<proc_n;i++) if(procs[i].pid==pid){dup=true;break;}
                            if(!dup){
                                procs[proc_n++]={pid,arr,bur,pri,0,0,0,0,false,bur};
                                ib_pid.val=ib_arr.val=ib_bur.val=ib_pri.val="";
                                cpu_ran=false;
                            }
                        }
                    }
                    if(bHit(mx,my,LP_X+10.f*SX+addW+8.f*SX,C_BTN_Y,clrW,BTN_H)){
                        proc_n=0;gantt_n=0;cpu_ran=false;
                        ib_pid.val=ib_arr.val=ib_bur.val=ib_pri.val="";
                    }
                    if(bHit(mx,my,LP_X+5.f*SX,  C_ALG_Y,88.f*SX, ALG_BH)){cpu_algo=0;cpu_ran=false;}
                    if(bHit(mx,my,LP_X+100.f*SX, C_ALG_Y,88.f*SX, ALG_BH)){cpu_algo=1;cpu_ran=false;}
                    if(bHit(mx,my,LP_X+195.f*SX, C_ALG_Y,105.f*SX,ALG_BH)){cpu_algo=2;cpu_ran=false;}
                    if(bHit(mx,my,LP_X+10.f*SX,C_RUN_Y,LP_W-20.f*SX,RUN_H)) runCPU();
                }

                // MEMORY SCREEN
                else if(scr==MEM_SCR){
                    float bw=102.f*SX,bh=34.f*SY;
                    if(bHit(mx,my,(float)WIN_W-bw-16.f*SX,11.f*SY,bw,bh)) scr=MENU;

                    if(ib_fc.hit(mx,my)){gActiveBox=&ib_fc;ib_fc.active=true;}
                    float rbw=LP_W-20.f*SX;
                    if(bHit(mx,my,LP_X+10.f*SX,M_REF_Y,rbw,34.f*SY)) refActive=true;

                    float mw2=(LP_W-20.f*SX)/2.f-4.f*SX;
                    if(bHit(mx,my,LP_X+10.f*SX,          M_ALG_Y,mw2,35.f*SY)){mAlgo=0;mem_ran=false;}
                    if(bHit(mx,my,LP_X+10.f*SX+mw2+8.f*SX,M_ALG_Y,mw2,35.f*SY)){mAlgo=1;mem_ran=false;}
                    if(bHit(mx,my,LP_X+10.f*SX,M_RUN_Y,LP_W-20.f*SX,RUN_H)) runMem();
                    if(bHit(mx,my,LP_X+10.f*SX,M_CLR_Y,LP_W-20.f*SX,BTN_H)){
                        refInput="";mem_ran=false;mSn=0;ib_fc.val="3";
                    }
                }
            }
        }

        win.clear(C_BG);
        if     (scr==MENU)    drawMenu(win);
        else if(scr==CPU_SCR) drawCPU(win);
        else                   drawMemory(win);
        win.display();
    }
    return 0;
}

