// SPDX-License-Identifier: GPL-3.0-or-later
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/kernel/processmgr.h>
#include <vita2d.h>
#include "feed.hpp"
#include "local_source.hpp"
#include <array>
#include <sstream>
#include <string>

namespace {
constexpr unsigned col(int r,int g,int b) {return RGBA8(r,g,b,255);}
struct Palette {
    unsigned bg,sidebar,panel,focus,text,muted,line,accent;
};
constexpr Palette dark={col(13,15,21),col(23,26,35),col(32,36,47),col(44,49,61),col(245,246,250),col(165,173,190),col(55,62,76),col(255,92,45)};
constexpr Palette light={col(234,238,244),col(245,247,251),col(255,255,255),col(219,226,236),col(29,35,45),col(75,85,102),col(187,198,211),col(194,52,12)};
const std::array<const char*,5> tabs={"Home","Popular","Communities","Saved","Settings"};

const std::array<const char*,3> sorts={"Hot","New","Top"};
struct App {
    vr::SampleSource source;
    vr::LocalSource local{"ux0:data/VitaRed/posts.tsv"};
    vr::Feed feed{local};
    bool demo=feed.posts.empty();
    std::vector<std::string> communities;
    App(){if(demo)feed.posts=source.load(); for(const auto& post:feed.posts) if(std::find(communities.begin(),communities.end(),post.community)==communities.end()) communities.push_back(post.community);}
    vita2d_pgf* font=nullptr;
    bool isLight=false, running=true, detail=false, sidebarFocus=false;
    int selected=0, top=0, bodyOffset=0, bodyLines=0;
    std::size_t opened=0;
    const Palette& p() const {return isLight?light:dark;}
    void rect(int x,int y,int w,int h,unsigned c){vita2d_draw_rectangle(x,y,w,h,c);}
    void round(int x,int y,int w,int h,unsigned c,int r=12){
        rect(x+r,y,w-2*r,h,c);rect(x,y+r,r,h-2*r,c);rect(x+w-r,y+r,r,h-2*r,c);
        for(int a:{x+r,x+w-r}) for(int b:{y+r,y+h-r}) vita2d_draw_fill_circle(a,b,r,c);
    }
    void text(int x,int y,const std::string& s,unsigned c,float scale=0.9f){
        vita2d_pgf_draw_text(font,x,y,c,scale,s.c_str());
    }
    void wrapped(int x,int y,int width,const std::string& s,unsigned c,float scale,int lines){
        std::istringstream words(s); std::string word,line;
        int used=0;
        while(words>>word){
            std::string next=line.empty()?word:line+" "+word;
            if(!line.empty() && vita2d_pgf_text_width(font,scale,next.c_str())>width){
                text(x,y+used*26,line,c,scale); ++used; line=word;
                if(used>=lines)return;
            }else line=next;
        }
        if(!line.empty() && used<lines)text(x,y+used*26,line,c,scale);
    }
    void drawBody(const std::string& body){
        std::istringstream words(body);std::string word,line;std::vector<std::string> lines;
        while(words>>word){
            if(word.size()>120)word=word.substr(0,117)+"...";
            std::string next=line.empty()?word:line+" "+word;
            if(!line.empty() && vita2d_pgf_text_width(font,1.0f,next.c_str())>674){lines.push_back(line);line=word;}else line=next;
        }
        if(!line.empty())lines.push_back(line);
        bodyLines=static_cast<int>(lines.size());bodyOffset=std::clamp(bodyOffset,0,std::max(0,bodyLines-4));
        for(int i=bodyOffset;i<bodyLines && i<bodyOffset+4;++i)text(252,255+(i-bodyOffset)*26,lines[i],p().text,1.0f);
    }
    int tabIndex() const {return static_cast<int>(feed.tab);}
    int count() const {
        if(feed.tab==vr::Tab::Communities)return communities.size();
        if(feed.tab==vr::Tab::Settings)return 2;
        return static_cast<int>(feed.visible().size());
    }
    void clamp(){
        int n=count(); selected=n?std::clamp(selected,0,n-1):0;
        if(selected<top)top=selected;
        if(selected>top+2)top=selected-2;
        top=std::max(0,std::min(top,std::max(0,n-3)));
    }
    void tab(int n){
        feed.tab=static_cast<vr::Tab>((n+5)%5);feed.community.clear();
        selected=top=0; detail=false; sidebarFocus=false;
    }
    void sort(){feed.sort=static_cast<vr::Sort>((static_cast<int>(feed.sort)+1)%3);selected=top=0;}
    void move(int d){
        if(detail){bodyOffset=std::clamp(bodyOffset+d,0,std::max(0,bodyLines-4));return;}
        if(sidebarFocus){tab(tabIndex()+d);sidebarFocus=true;return;}
        selected+=d;clamp();
    }
    void open(){
        if(sidebarFocus){sidebarFocus=false;return;}
        if(detail)return;
        if(feed.tab==vr::Tab::Settings){
            if(selected==0)isLight=!isLight; else running=false;
        }else if(feed.tab==vr::Tab::Communities){
            if(communities.empty())return;
            auto community=communities[selected];tab(0);feed.community=community;
        }else{
            auto v=feed.visible();
            if(!v.empty()){opened=v[selected];bodyOffset=0;bodyLines=0;detail=true;}
        }
    }
    void back(){if(detail){detail=false;clamp();}else if(!feed.community.empty())tab(2);else if(tabIndex()!=0)tab(0);else sidebarFocus=!sidebarFocus;}
    void action(bool bookmark,int vote=0){
        if(sidebarFocus)return;
        auto v=feed.visible();
        if(!detail && v.empty())return;
        auto i=detail?opened:v[selected];
        if(bookmark)feed.bookmark(i);else feed.vote(i,vote);
        clamp();
    }
    void input(unsigned b){
        if(b&SCE_CTRL_LTRIGGER)tab(tabIndex()-1);
        if(b&SCE_CTRL_RTRIGGER)tab(tabIndex()+1);
        if(b&SCE_CTRL_START)tab(4);
        if(b&SCE_CTRL_SELECT && !detail)sort();
        if(b&SCE_CTRL_LEFT && !detail)sidebarFocus=true;
        if(b&SCE_CTRL_RIGHT && !detail)sidebarFocus=false;
        if(b&SCE_CTRL_UP)move(-1);
        if(b&SCE_CTRL_DOWN)move(1);
        if(b&SCE_CTRL_CROSS)open();
        if(b&SCE_CTRL_CIRCLE)back();
        if(b&SCE_CTRL_TRIANGLE)action(true);
        
    }
    void touch(int x,int y){
        if(x<220 && y>=88 && y<338){tab((y-88)/50);return;}
        if(x>=770 && y>=68 && y<108 && !detail){sort();return;}
        if(x<232)return;
        if(detail){
            if(y>=380 && y<435){
                if(x>=580)action(true);
            }
            return;
        }
        if(y>=112 && y<490){
            int i=top+(y-112)/126;
            if(i<count()){selected=i;sidebarFocus=false;clamp();open();}
        }
    }
    void draw(){
        const auto& c=p();
        vita2d_set_clear_color(c.bg);
        vita2d_start_drawing();vita2d_clear_screen();
        rect(0,0,960,61,c.sidebar);rect(0,61,218,439,c.sidebar);
        round(17,12,40,36,c.accent,10);text(25,38,"VR",col(255,255,255),0.9f);
        text(70,39,"VitaRed",c.text,1.35f);
        text(590,38,demo?"OFFLINE DEMO":"LOCAL READER",c.muted,0.8f);
        text(850,38,"v0.1.0",c.muted,0.8f);
        for(int i=0;i<5;++i){
            int y=88+i*50;
            if(tabIndex()==i)round(10,y,198,43,sidebarFocus?c.focus:c.panel);
            if(tabIndex()==i)rect(11,y+8,4,27,c.accent);
            text(26,y+28,tabs[i],tabIndex()==i?c.accent:c.text,1.0f);
        }
        text(22,377,"INDEPENDENT",c.muted,0.7f);
        text(22,399,"COMMUNITY READER",c.muted,0.7f);
        if(detail){
            auto& a=feed.posts[opened];
            text(238,91,"Post  /  r/"+a.community,c.muted,0.9f);
            round(234,112,710,369,c.panel);
            text(252,144,"u/"+a.author+(demo?"  |  Sample content":"  |  Imported content"),c.muted,0.85f);
            wrapped(252,185,674,a.title,c.text,1.3f,2);
            drawBody(a.body);
            rect(252,345,674,1,c.line);
            text(252,373,bodyLines>4?"Up/Down to scroll  |  Offline reader":"Read-only mode / no network connection",c.muted,0.9f);
            
            round(580,390,345,40,a.saved?c.focus:c.sidebar);
            
            text(596,417,a.saved?"Saved":"Save post",a.saved?c.accent:c.text,0.9f);
        }else{
            std::string heading=feed.community.empty()?tabs[tabIndex()]:"r/"+feed.community;
            text(238,94,heading,c.text,1.3f);
            round(786,69,156,35,c.panel);
            text(800,93,std::string("Sort: ")+sorts[static_cast<int>(feed.sort)],c.muted,0.85f);
            auto v=feed.visible();
            if(feed.tab==vr::Tab::Communities || feed.tab==vr::Tab::Settings){
                for(int j=top;j<count() && j<top+3;++j){
                    int y=112+(j-top)*126;
                    round(234,y,710,112,selected==j&&!sidebarFocus?c.focus:c.panel);
                    std::string title=feed.tab==vr::Tab::Communities?std::string("r/")+communities[j]:(j==0?(isLight?"Theme: Light":"Theme: Dark"):"Exit VitaRed");
                    text(253,y+43,title,c.text,1.2f);
                    text(253,y+78,feed.tab==vr::Tab::Communities?"Open community":"Press X or tap to select",c.muted,0.85f);
                    if(j==selected&&!sidebarFocus)rect(235,y+12,4,88,c.accent);
                }
            }else if(v.empty()){
                round(234,112,710,160,c.panel);
                text(255,157,"No posts here yet",c.text,1.2f);
                text(255,192,"Save a post with Triangle to see it here.",c.muted,0.9f);
            }else for(int j=top;j<static_cast<int>(v.size())&&j<top+3;++j){
                int y=112+(j-top)*126;
                auto& a=feed.posts[v[j]];
                round(234,y,710,112,j==selected&&!sidebarFocus?c.focus:c.panel);
                if(j==selected&&!sidebarFocus)rect(235,y+12,4,88,c.accent);
                vita2d_draw_fill_circle(266,y+23,11,c.accent);
                text(287,y+30,"r/"+a.community+"  |  u/"+a.author,c.muted,0.8f);
                wrapped(252,y+59,674,a.title,c.text,1.05f,1);
                text(252,y+93,demo?"Sample post":"Imported post",c.muted,0.85f);
                if(a.saved)text(830,y+93,"Saved",c.accent,0.85f);
            }
        }
        rect(0,500,960,44,c.sidebar);
        text(19,527,"X Open   O Back   Triangle Save   L/R Tabs   Select Sort   Start Settings",c.muted,0.78f);
        vita2d_end_drawing();vita2d_swap_buffers();
    }
};
}
int main(){
    if(vita2d_init()<0)return 1;
    App app;app.font=vita2d_load_default_pgf();
    if(!app.font){vita2d_fini();return 1;}
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT,SCE_TOUCH_SAMPLING_STATE_START);
    unsigned previous=0;bool wasTouch=false;
    while(app.running){
        SceCtrlData pad{};
        if(sceCtrlPeekBufferPositive(0,&pad,1)>0){
            unsigned buttons=pad.buttons;
            if(pad.ly<65)buttons|=SCE_CTRL_UP;
            if(pad.ly>190)buttons|=SCE_CTRL_DOWN;
            if(pad.lx<65)buttons|=SCE_CTRL_LEFT;
            if(pad.lx>190)buttons|=SCE_CTRL_RIGHT;
            app.input(buttons&~previous);previous=buttons;
        }
        SceTouchData touch{};
        if(sceTouchPeek(SCE_TOUCH_PORT_FRONT,&touch,1)>0){
            bool pressed=touch.reportNum>0;
            if(pressed&&!wasTouch)app.touch(touch.report[0].x/2,touch.report[0].y/2);
            wasTouch=pressed;
        }
        app.draw();
    }
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT,SCE_TOUCH_SAMPLING_STATE_STOP);
    vita2d_free_pgf(app.font);vita2d_fini();sceKernelExitProcess(0);
    return 0;
}
