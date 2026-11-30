// SPDX-License-Identifier: GPL-3.0-or-later
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/kernel/processmgr.h>
#include <vita2d.h>
#include "feed.hpp"
#include "local_source.hpp"
#include "lab.hpp"
#include <psp2/io/stat.h>
#include <psp2/io/fcntl.h>
#include <cmath>
#include <cstdio>
#include <array>
#include <sstream>
#include <string>
#include <fstream>

namespace {
constexpr unsigned rgb(int r,int g,int b){return RGBA8(r,g,b,255);}
struct Palette{unsigned bg,bar,side,card,field,text,muted,line,accent,active;};
constexpr Palette dark={rgb(16,17,22),rgb(28,30,37),rgb(23,25,32),rgb(32,35,43),rgb(48,49,58),rgb(250,250,252),rgb(177,181,194),rgb(53,55,64),rgb(255,88,29),rgb(59,38,31)};
constexpr Palette light={rgb(241,243,247),rgb(255,255,255),rgb(249,250,252),rgb(255,255,255),rgb(228,232,239),rgb(26,30,38),rgb(83,92,109),rgb(208,214,222),rgb(199,54,12),rgb(255,227,214)};
constexpr Palette oled={rgb(0,0,0),rgb(13,13,15),rgb(7,7,9),rgb(18,18,21),rgb(35,35,39),rgb(245,245,248),rgb(174,175,185),rgb(48,48,52),rgb(255,88,29),rgb(54,27,18)};
constexpr unsigned white=rgb(255,255,255);
const std::array<const char*,5> tabs={"Home","Popular","Communities","Saved","Settings"};
const std::array<const char*,3> sorts={"Hot","New","Top"};
const std::string keys="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
struct App{
    vr::SampleSource sample;
    vr::LocalSource local{"ux0:data/VitaRed/posts.tsv"};
    vr::Feed feed{local};
    bool demo=feed.posts.empty(),running=true,detail=false,sidebarFocus=false,searching=false;
    int selected=0,top=0,bodyOffset=0,bodyLines=0,key=0,side=0;
    std::size_t opened=0;
    int theme=0, textSize=1, pane=0, commentSelected=0, commentTop=0, gallery=0, zoom=0, panX=0, panY=0;
    bool compact=false, about=false, toast=false; unsigned toastFrames=0;
    std::string notice;
    std::vector<vr::Comment> comments=vr::demoComments();
    std::vector<std::size_t> history;
    const char* statePath="ux0:data/VitaRed/ui-state.txt";
    std::string draft;
    std::vector<std::string> communities;
    vita2d_pgf* font=nullptr;
    vita2d_texture* image=nullptr;
    std::string imageId;
    App(){if(demo)feed.posts=sample.load();for(const auto& a:feed.posts)if(std::find(communities.begin(),communities.end(),a.community)==communities.end())communities.push_back(a.community);restore();}
    void notify(const std::string& msg){notice=msg;toastFrames=150;}
    void restore(){std::ifstream in(statePath);int t=0,z=1,c=0;if(!(in>>t>>z>>c))return;theme=std::clamp(t,0,2);textSize=std::clamp(z,0,2);compact=c==1;std::string id;while(in>>id){for(auto& a:feed.posts)if(a.id==id)a.saved=true;}}
    void persist(){sceIoMkdir("ux0:data/VitaRed",0777);std::string tmp=std::string(statePath)+".tmp";std::ofstream out(tmp,std::ios::trunc);out<<theme<<" "<<textSize<<" "<<compact<<"\n";for(const auto& a:feed.posts)if(a.saved)out<<a.id<<"\n";out.close();if(!out||sceIoRename(tmp.c_str(),statePath)<0){notify("Could not save settings");}}
    float readerSize()const{return textSize==0?.80f:textSize==2?1.10f:.93f;}
    ~App(){if(image)vita2d_free_texture(image);}
    const Palette& p()const{return theme==1?light:theme==2?oled:dark;}
    void rect(float x,float y,float w,float h,unsigned c){if(w>0&&h>0)vita2d_draw_rectangle(x,y,w,h,c);}
    void dot(float x,float y,float r,unsigned c){vita2d_draw_fill_circle(x,y,r,c);}
    void line(float x,float y,float xx,float yy,unsigned c){vita2d_draw_line(x,y,xx,yy,c);}
    void round(int x,int y,int w,int h,unsigned c,int r=10){rect(x+r,y,w-2*r,h,c);rect(x,y+r,r,h-2*r,c);rect(x+w-r,y+r,r,h-2*r,c);for(int a:{x+r,x+w-r})for(int b:{y+r,y+h-r})dot(a,b,r,c);}
    void text(int x,int y,const std::string& s,unsigned c,float size=.85f){vita2d_pgf_draw_text(font,x,y,c,size,s.c_str());}
    int width(const std::string& s,float size){return vita2d_pgf_text_width(font,size,s.c_str());}
    std::string fit(std::string s,int w,float size){if(width(s,size)<=w)return s;while(!s.empty()&&width(s+"...",size)>w){do{s.pop_back();}while(!s.empty()&&(static_cast<unsigned char>(s.back())&0xc0)==0x80);if(!s.empty()&&static_cast<unsigned char>(s.back())>=0xc0)s.pop_back();}return s+"...";}
    std::vector<std::string> wrap(const std::string& s,int w,float size){std::vector<std::string> out;std::istringstream in(s);std::string word,row;while(in>>word){word=fit(word,w,size);auto next=row.empty()?word:row+" "+word;if(!row.empty()&&width(next,size)>w){out.push_back(row);row=word;}else row=next;}if(!row.empty())out.push_back(row);return out;}
    void icon(int kind,int x,int y,unsigned c){
        switch(kind){
        case 0:line(x-8,y,x,y-8,c);line(x,y-8,x+8,y,c);rect(x-6,y,2,8,c);rect(x+5,y,2,8,c);rect(x-6,y+7,13,2,c);break;
        case 1:line(x-8,y+7,x+7,y-8,c);line(x+7,y-8,x+7,y,c);line(x+7,y-8,x-1,y-8,c);break;
        case 2:for(int i=0;i<3;++i){dot(x-7,y-6+i*6,2,c);rect(x-1,y-7+i*6,10,2,c);}break;
        case 3:line(x-6,y-8,x+6,y-8,c);line(x-6,y-8,x-6,y+8,c);line(x+6,y-8,x+6,y+8,c);line(x-6,y+8,x,y+3,c);line(x,y+3,x+6,y+8,c);break;
        case 4:dot(x,y,8,c);dot(x,y,4,p().side);break;
        case 5:dot(x-2,y-2,7,c);dot(x-2,y-2,5,p().field);line(x+3,y+3,x+9,y+9,c);break;
        case 6:line(x-7,y+5,x-7,y-5,c);line(x-7,y-5,x+7,y-5,c);line(x+7,y-5,x+7,y+5,c);line(x+7,y+5,x-2,y+5,c);line(x-2,y+5,x-5,y+9,c);break;
        default:break;
        }
    }
    unsigned avatar(const std::string& name){constexpr unsigned cs[]={rgb(100,139,212),rgb(152,94,221),rgb(77,165,138),rgb(213,144,67),rgb(207,99,126)};unsigned n=0;for(unsigned char ch:name)n=n*31+ch;return cs[n%5];}
    int tabIndex()const{return static_cast<int>(feed.tab);}
    bool listing()const{return feed.tab!=vr::Tab::Communities&&feed.tab!=vr::Tab::Settings;}
    int count()const{if(feed.tab==vr::Tab::Communities)return static_cast<int>(communities.size());if(feed.tab==vr::Tab::Settings)return 7;return static_cast<int>(feed.visible().size());}
    int page()const{return listing()?(compact?3:2):4;}
    int sideCount()const{return 5+std::min(4,static_cast<int>(communities.size()));}
    void clamp(){int n=count();selected=n?std::clamp(selected,0,n-1):0;if(selected<top)top=selected;if(selected>=top+page())top=selected-page()+1;top=std::clamp(top,0,std::max(0,n-page()));}
    void tab(int n){feed.tab=static_cast<vr::Tab>((n+5)%5);feed.community.clear();feed.query.clear();selected=top=0;detail=false;pane=0;about=false;sidebarFocus=false;side=tabIndex();}
    void community(const std::string& name){tab(0);feed.community=name;}
    void sort(){if(!listing()||detail)return;feed.sort=static_cast<vr::Sort>((static_cast<int>(feed.sort)+1)%3);selected=top=0;}
    void move(int d){if(about)return;if(detail){if(pane==1){auto v=vr::visibleComments(comments);commentSelected=std::clamp(commentSelected+d,0,std::max(0,static_cast<int>(v.size())-1));if(commentSelected<commentTop)commentTop=commentSelected;if(commentSelected>=commentTop+4)commentTop=commentSelected-3;}else if(pane==2){panY=std::clamp(panY+d*25,-100,100);}else bodyOffset=std::clamp(bodyOffset+d,0,std::max(0,bodyLines-7));return;}if(sidebarFocus){side=std::clamp(side+d,0,sideCount()-1);return;}selected+=d;clamp();}
    void chooseSide(){if(side<5)tab(side);else community(communities[side-5]);}
    void open(){if(sidebarFocus){chooseSide();return;}if(about){about=false;return;}if(detail){if(pane==1&&demo){auto v=vr::visibleComments(comments);if(!v.empty())comments[v[commentSelected]].collapsed=!comments[v[commentSelected]].collapsed;}else if(pane==2){zoom=(zoom+1)%3;panX=panY=0;}return;}if(feed.tab==vr::Tab::Settings){switch(selected){case 0:theme=(theme+1)%3;persist();break;case 1:textSize=(textSize+1)%3;persist();break;case 2:compact=!compact;persist();break;case 3:for(auto& a:feed.posts)a.saved=false;persist();notify("Bookmarks cleared");break;case 4:about=true;break;case 5:reload();break;case 6:running=false;break;}}else if(feed.tab==vr::Tab::Communities){if(!communities.empty())community(communities[selected]);}else{auto v=feed.visible();if(!v.empty()){opened=v[selected];bodyOffset=0;bodyLines=0;pane=0;commentTop=commentSelected=0;comments=vr::demoComments();gallery=zoom=panX=panY=0;detail=true;history.erase(std::remove(history.begin(),history.end(),opened),history.end());history.insert(history.begin(),opened);}}}
    void reload(){auto posts=local.load();demo=posts.empty();feed.posts=demo?sample.load():std::move(posts);communities.clear();for(const auto& a:feed.posts)if(std::find(communities.begin(),communities.end(),a.community)==communities.end())communities.push_back(a.community);history.clear();imageId.clear();restore();tab(0);notify("Local feed reloaded");}
    void back(){if(about){about=false;return;}if(detail&&pane!=0){pane=0;return;}if(detail){detail=false;clamp();}else if(!feed.query.empty()){feed.query.clear();selected=top=0;}else if(!feed.community.empty())tab(2);else if(tabIndex()!=0)tab(0);else sidebarFocus=!sidebarFocus;}
    void bookmark(){if(sidebarFocus)return;auto v=feed.visible();if(!detail&&v.empty())return;auto i=detail?opened:v[selected];feed.bookmark(i);persist();notify(feed.posts[i].saved?"Post saved":"Post removed");clamp();}
    void startSearch(){searching=true;draft=feed.query;key=0;}
    void applySearch(){auto q=draft;tab(0);feed.query=q;searching=false;}
    std::string keyLabel(int k){if(k<36)return std::string(1,keys[k]);if(k==36)return "Space";if(k==37)return "Del";if(k==38)return "Clear";return "Go";}
    void pressKey(int k){if(k<36&&draft.size()<64)draft+=keys[k];else if(k==36&&draft.size()<64)draft+=' ';else if(k==37&&!draft.empty())draft.pop_back();else if(k==38)draft.clear();else if(k==39)applySearch();}
    void input(unsigned b){
        if(searching){if(b&SCE_CTRL_LEFT)key=(key+39)%40;if(b&SCE_CTRL_RIGHT)key=(key+1)%40;if(b&SCE_CTRL_UP)key=(key+30)%40;if(b&SCE_CTRL_DOWN)key=(key+10)%40;if(b&SCE_CTRL_CROSS)pressKey(key);if(b&SCE_CTRL_CIRCLE)searching=false;if(b&SCE_CTRL_START)applySearch();return;}
        if(about){if(b&(SCE_CTRL_CROSS|SCE_CTRL_CIRCLE))about=false;return;}
        if(detail){if(b&SCE_CTRL_LTRIGGER){pane=(pane+2)%3;commentSelected=commentTop=0;}if(b&SCE_CTRL_RTRIGGER){pane=(pane+1)%3;commentSelected=commentTop=0;}if(b&SCE_CTRL_LEFT&&pane==2){if(zoom)panX=std::max(-180,panX-25);else gallery=(gallery+2)%3;}if(b&SCE_CTRL_RIGHT&&pane==2){if(zoom)panX=std::min(180,panX+25);else gallery=(gallery+1)%3;}if(b&SCE_CTRL_UP)move(-1);if(b&SCE_CTRL_DOWN)move(1);if(b&SCE_CTRL_CROSS)open();if(b&SCE_CTRL_CIRCLE)back();if(b&SCE_CTRL_TRIANGLE)bookmark();return;}
        if(b&SCE_CTRL_LTRIGGER)tab(tabIndex()-1);
        if(b&SCE_CTRL_RTRIGGER)tab(tabIndex()+1);
        if(b&SCE_CTRL_START)tab(4);
        if(b&SCE_CTRL_SQUARE)startSearch();
        if(b&SCE_CTRL_SELECT)sort();
        if(b&SCE_CTRL_LEFT&&!detail){sidebarFocus=true;side=tabIndex();}
        if(b&SCE_CTRL_RIGHT&&!detail)sidebarFocus=false;
        if(b&SCE_CTRL_UP)move(-1);if(b&SCE_CTRL_DOWN)move(1);
        if(b&SCE_CTRL_CROSS)open();if(b&SCE_CTRL_CIRCLE)back();if(b&SCE_CTRL_TRIANGLE)bookmark();
    }
    void touch(int x,int y){
        if(searching){if(x>=142&&x<822&&y>=204&&y<408){key=((y-204)/51)*10+(x-142)/68;pressKey(key);}else if(y<125)searching=false;return;}
        if(about){about=false;return;}
        if(y<67){if(x>=275&&x<753)startSearch();else if(x>=850)tab(4);else if(x<220)tab(0);return;}
        if(x<230){if(y>=79&&y<279){side=(y-79)/40;chooseSide();}else if(y>=331&&y<331+std::min(4,static_cast<int>(communities.size()))*39)community(communities[(y-331)/39]);return;}
        if(detail){if(y>=78&&y<119){if(x>=465&&x<620)pane=0;else if(x>=620&&x<780)pane=1;else if(x>=780)pane=2;else back();return;}if(pane==1&&y>=160&&y<448&&demo){auto v=vr::visibleComments(comments);int i=commentTop+(y-160)/72;if(i<static_cast<int>(v.size())){commentSelected=i;open();}return;}if(pane==2){if(y>=450){if(x<470)gallery=(gallery+2)%3;else if(x<710)open();else gallery=(gallery+1)%3;}return;}if(y>=447&&y<500&&x>=743)bookmark();else if(y>=447&&y<500&&x<420)back();else if(y>=245&&y<440)move(y<340?-1:1);return;}
        if(y>=74&&y<120&&x>=735){sort();return;}
        if(y>=126&&y<495){int j=listing()?top+(compact?(y-126)/122:(y>=369?1:0)):top+(y-126)/91;if(j<count()){selected=j;sidebarFocus=false;clamp();open();}}
    }
    bool safeId(const std::string& id){if(id.empty()||id.size()>80)return false;for(unsigned char c:id)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;return true;}
    void loadImage(const vr::Post& a){
        if(imageId==a.id)return;if(image){vita2d_free_texture(image);image=nullptr;}imageId=a.id;
        if(demo||!safeId(a.id))return;
        const auto path="ux0:data/VitaRed/media/"+a.id+".png";
        std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return;auto bytes=in.tellg();if(bytes<24||bytes>2*1024*1024)return;in.seekg(0);
        unsigned char h[24]{};if(!in.read(reinterpret_cast<char*>(h),24))return;
        const unsigned char magic[]={137,80,78,71,13,10,26,10};if(!std::equal(std::begin(magic),std::end(magic),h)||h[12]!='I'||h[13]!='H'||h[14]!='D'||h[15]!='R')return;
        auto be=[&](int i){return (static_cast<unsigned>(h[i])<<24)|(static_cast<unsigned>(h[i+1])<<16)|(static_cast<unsigned>(h[i+2])<<8)|h[i+3];};
        if(!be(16)||!be(20)||be(16)>1024||be(20)>512)return;in.close();image=vita2d_load_PNG_file(path.c_str());
    }
    void demoArt(int x,int y,int w,int h){
        round(x,y,w,h,rgb(48,53,80),8);
        int cx=x+w/2,cy=y+h/2;
        round(cx-116,cy-46,232,92,rgb(18,19,26),25);
        round(cx-75,cy-39,150,78,rgb(60,114,168),3);
        rect(cx-68,cy+15,136,18,rgb(110,158,204));
        for(int i=0;i<36;++i){int z=i*4;int hh=16-std::abs(i-18);rect(cx-68+z,cy+15-hh,4,hh,rgb(110,158,204));}
        dot(cx+30,cy-15,8,rgb(232,197,130));rect(cx-101,cy-12,18,5,rgb(95,99,115));rect(cx-95,cy-18,5,18,rgb(95,99,115));
        for(int i=0;i<4;++i)dot(cx+93+(i%2)*9-4,cy-9+(i/2)*10,3,rgb(110,115,134));
        dot(cx-92,cy+21,9,rgb(72,75,90));dot(cx+92,cy+21,9,rgb(72,75,90));
        text(x+10,y+h-9,"ILLUSTRATION",rgb(197,205,225),.59f);
    }
    void header(){const auto& c=p();rect(0,0,960,67,c.bar);
        dot(34,33,20,c.accent);dot(34,36,12,white);dot(22,30,4,white);dot(46,30,4,white);dot(29,34,2,c.accent);dot(39,34,2,c.accent);line(34,24,39,16,white);line(39,16,47,19,white);dot(48,19,3,white);line(30,40,38,40,c.accent);
        text(63,43,"VitaRed",c.text,1.32f);
        round(278,13,450,41,c.field,12);icon(5,299,33,c.muted);text(318,39,fit(feed.query.empty()?"Search posts and communities":feed.query,390,.81f),c.muted,.81f);
        text(747,38,demo?"DEMO":"OFFLINE",c.muted,.65f);
        dot(882,33,18,c.field);icon(4,882,33,c.muted);dot(928,33,18,rgb(115,91,217));text(922,39,"V",white,.85f);
    }
    void sidebar(){const auto& c=p();rect(0,67,230,439,c.side);
        for(int i=0;i<5;++i){int y=79+i*40;bool active=i==tabIndex(),focus=sidebarFocus&&side==i;if(active||focus)round(12,y,206,36,focus?c.field:c.active,9);icon(i,32,y+18,active?c.accent:c.muted);text(52,y+25,tabs[i],active?c.accent:c.text,.84f);}
        rect(17,287,195,1,c.line);text(22,313,"MY COMMUNITIES",c.muted,.65f);
        for(int i=0;i<std::min(4,static_cast<int>(communities.size()));++i){int y=331+i*39;auto& name=communities[i];if((sidebarFocus&&side==i+5)||feed.community==name)round(12,y,206,35,c.field,8);dot(32,y+17,11,avatar(name));text(51,y+23,fit("r/"+name,160,.72f),c.text,.72f);}
    }
    void card(const vr::Post& a,int y,int h,bool focus,bool expanded){const auto& c=p();
        if(focus){round(245,y,701,h,c.accent,14);round(247,y+2,697,h-4,c.card,12);}else round(245,y,701,h,c.card,13);
        dot(270,y+24,12,avatar(a.community));text(289,y+29,fit("r/"+a.community+"  /  u/"+a.author,634,.77f),c.muted,.77f);
        text(263,y+63,fit(a.title,664,1.06f),c.text,1.06f);
        if(expanded){loadImage(a);int mx=263,my=y+76,mw=664,mh=h-119;
            if(image){round(mx,my,mw,mh,c.field,8);float iw=vita2d_texture_get_width(image),ih=vita2d_texture_get_height(image);float scale=std::min(mw/iw,mh/ih);vita2d_draw_texture_scale(image,mx+(mw-iw*scale)/2,my+(mh-ih*scale)/2,scale,scale);}
            else if(demo&&a.id=="1")demoArt(mx,my,mw,mh);
            else{round(mx,my,mw,mh,c.field,8);auto lines=wrap(a.body,mw-28,.88f);for(int i=0;i<std::min(3,static_cast<int>(lines.size()));++i)text(mx+14,my+25+i*24,lines[i],c.text,.88f);}
        }
        int fy=y+h-13;
        if(demo){line(270,fy-9,275,fy-15,c.muted);line(275,fy-15,280,fy-9,c.muted);rect(274,fy-15,2,14,c.muted);text(289,fy,std::to_string(a.score),c.muted,.75f);icon(6,400,fy-7,c.muted);text(418,fy,std::to_string(a.comments)+" comments",c.muted,.75f);}
        else text(263,fy,"Imported post",c.muted,.75f);
        icon(3,795,fy-7,a.saved?c.accent:c.muted);text(811,fy,a.saved?"Saved":"Save",a.saved?c.accent:c.muted,.75f);
    }
    void detailTabs(const vr::Post& a){const auto& c=p();text(254,106,fit("Back / r/"+a.community,205,.8f),c.muted,.8f);const char* labels[]={"Post","Comments","Media"};for(int i=0;i<3;++i){int x=466+i*158;round(x,78,148,36,pane==i?c.active:c.field,8);text(x+14,102,labels[i],pane==i?c.accent:c.text,.8f);}}
    void drawComments(){const auto& c=p();detailTabs(feed.posts[opened]);if(!demo){round(245,126,701,366,c.card);text(265,180,"No imported comments available",c.text,1.0f);return;}auto v=vr::visibleComments(comments);commentSelected=std::clamp(commentSelected,0,std::max(0,static_cast<int>(v.size())-1));commentTop=std::clamp(commentTop,0,std::max(0,static_cast<int>(v.size())-4));text(258,148,"Sample comments / X collapse or expand",c.muted,.76f);for(int j=commentTop;j<static_cast<int>(v.size())&&j<commentTop+4;++j){int i=v[j],d=std::min(3,vr::commentDepth(comments,i)),x=245+d*22,y=160+(j-commentTop)*72;auto& a=comments[i];round(x,y,701-d*22,65,j==commentSelected?c.field:c.card,8);rect(x+3,y+5,3,55,avatar(a.author));text(x+14,y+22,"u/"+a.author+"  /  "+std::to_string(a.score)+(a.collapsed?"  [+]":"  [-]"),c.muted,.72f);text(x+14,y+47,fit(a.body,670-d*22,readerSize()),c.text,readerSize());}text(258,478,"Offline sample thread  /  L/R switch views",c.muted,.75f);}
    void drawMedia(){const auto& c=p();const auto& a=feed.posts[opened];detailTabs(a);round(245,126,701,366,c.card);loadImage(a);if(image){float iw=vita2d_texture_get_width(image),ih=vita2d_texture_get_height(image),scale=std::min(650/iw,290/ih);vita2d_draw_texture_scale(image,595-iw*scale/2,285-ih*scale/2,scale,scale);text(265,475,"Imported PNG / fit to screen",c.muted,.76f);}else if(demo){int x=270,y=152,w=650,h=280;round(x,y,w,h,rgb(24,26,34));int size=zoom==0?0:zoom==1?22:40;int ax=x+55-size+std::clamp(panX,-25,25),ay=y+42-size/2+std::clamp(panY,-15,15);if(gallery==0)demoArt(ax,ay,540+size*2,196+size);else{round(ax,ay,540+size*2,196+size,gallery==1?rgb(49,79,112):rgb(65,103,85));text(ax+28,ay+85,gallery==1?"Sample screenshot":"Sample gallery image",white,1.2f);text(ax+28,ay+120,"Illustration / not Reddit content",white,.84f);}text(265,475,"< Previous",c.text,.78f);text(490,475,"Zoom "+std::to_string(zoom+1)+"x",c.text,.78f);text(780,475,"Next > "+std::to_string(gallery+1)+"/3",c.text,.78f);}else text(265,180,"No local image for this post",c.text,1.0f);}
    void drawAbout(){const auto& c=p();rect(0,0,960,544,RGBA8(0,0,0,190));round(145,100,670,344,c.bar,16);text(175,145,"VitaRed / UI Laboratory 0.2",c.text,1.25f);text(175,185,"Offline only. No Reddit API or account.",c.muted,.9f);text(175,224,"Loaded posts: "+std::to_string(feed.posts.size()),c.text,.9f);text(175,257,"Communities: "+std::to_string(communities.size()),c.text,.9f);text(175,290,"Recently opened: "+std::to_string(history.size()),c.text,.9f);text(175,323,"Source: "+std::string(demo?"Fictional fixtures":"Local TSV"),c.text,.9f);text(175,399,"X / O Close",c.accent,.9f);}
    void drawDetail(){const auto& c=p();const auto& a=feed.posts[opened];detailTabs(a);round(245,126,701,366,c.card,13);
        dot(272,151,12,avatar(a.community));text(291,157,fit("u/"+a.author+(demo?"  /  Sample post":"  /  Imported post"),630,.76f),c.muted,.76f);
        auto title=wrap(a.title,657,1.19f);for(int i=0;i<std::min(2,static_cast<int>(title.size()));++i)text(264,195+i*29,title[i],c.text,1.19f);
        auto lines=wrap(a.body,653,readerSize());bodyLines=static_cast<int>(lines.size());bodyOffset=std::clamp(bodyOffset,0,std::max(0,bodyLines-7));
        for(int i=bodyOffset;i<bodyLines&&i<bodyOffset+7;++i)text(264,253+(i-bodyOffset)*25,lines[i],c.text,readerSize());
        rect(263,431,665,1,c.line);text(264,468,"Back",c.muted,.8f);text(385,468,bodyLines>7?"Up/Down to scroll":(demo?"Comments unavailable in demo":"Offline reader"),c.muted,.73f);
        round(764,443,162,37,c.field,8);icon(3,784,461,a.saved?c.accent:c.muted);text(802,468,a.saved?"Saved":"Save post",a.saved?c.accent:c.text,.8f);
    }
    std::string settingName(int j){const char* themes[]={"Dark","Light","OLED black"};const char* sizes[]={"Small","Normal","Large"};switch(j){case 0:return std::string("Theme: ")+themes[theme];case 1:return std::string("Reading text: ")+sizes[textSize];case 2:return compact?"Feed: Compact":"Feed: Cards";case 3:return "Clear local bookmarks";case 4:return "About / diagnostics";case 5:return "Reload local content";default:return "Exit VitaRed";}}
    void drawList(){const auto& c=p();std::string heading=!feed.query.empty()?"Search: "+feed.query:(!feed.community.empty()?"r/"+feed.community:(tabIndex()==0?"Your feed":tabs[tabIndex()]));text(254,108,fit(heading,475,1.15f),c.text,1.15f);
        if(listing()){round(751,79,193,35,c.field,8);text(767,103,std::string("Sort: ")+sorts[static_cast<int>(feed.sort)]+"  v",c.muted,.8f);}
        auto v=feed.visible();if(listing()){if(v.empty()){round(245,126,701,150,c.card);text(266,181,"No posts found",c.text,1.1f);text(266,215,"Try another search or community.",c.muted,.84f);}else{
            if(compact){for(int j=top;j<static_cast<int>(v.size())&&j<top+3;++j)card(feed.posts[v[j]],126+(j-top)*122,115,j==selected&&!sidebarFocus,false);}else{card(feed.posts[v[top]],126,230,selected==top&&!sidebarFocus,true);if(top+1<static_cast<int>(v.size()))card(feed.posts[v[top+1]],369,123,selected==top+1&&!sidebarFocus,false);}
        }}else for(int j=top;j<count()&&j<top+4;++j){int y=126+(j-top)*91;bool focus=j==selected&&!sidebarFocus;round(245,y,701,81,focus?c.field:c.card);if(focus)rect(248,y+12,3,57,c.accent);
            std::string name=feed.tab==vr::Tab::Communities?"r/"+communities[j]:settingName(j);dot(275,y+40,18,feed.tab==vr::Tab::Communities?avatar(name):c.accent);text(307,y+36,fit(name,610,1.04f),c.text,1.04f);text(307,y+59,feed.tab==vr::Tab::Communities?"Browse posts":"Press X or tap",c.muted,.74f);}
    }
    void keyboard(){const auto& c=p();rect(0,0,960,544,RGBA8(0,0,0,180));round(123,118,714,328,c.bar,16);text(145,150,"Search offline content",c.text,1.02f);round(142,161,680,33,c.field,7);text(153,184,fit(draft+"_",654,.9f),c.text,.9f);
        for(int i=0;i<40;++i){int x=142+(i%10)*68,y=204+(i/10)*51;round(x,y,62,43,i==key?c.accent:c.field,7);auto label=keyLabel(i);text(x+(62-width(label,.72f))/2,y+28,label,i==key?white:c.text,.72f);}
        text(145,431,"X Select   O Cancel   Start Search",c.muted,.72f);
    }
    void draw(){const auto& c=p();vita2d_set_clear_color(c.bg);vita2d_start_drawing();vita2d_clear_screen();header();sidebar();if(detail){if(pane==1)drawComments();else if(pane==2)drawMedia();else drawDetail();}else drawList();rect(0,506,960,38,c.bar);text(18,531,"X Open     O Back     Square Search     Triangle Save     L/R Tabs     Select Sort",c.muted,.78f);if(searching)keyboard();if(about)drawAbout();if(toastFrames){--toastFrames;round(640,72,305,38,c.field,8);text(651,96,fit(notice,280,.76f),c.text,.76f);}vita2d_end_drawing();vita2d_swap_buffers();}
    void release(){if(image){vita2d_free_texture(image);image=nullptr;}}
};
}
int main(){
    if(vita2d_init()<0)return 1;
    App app;app.font=vita2d_load_default_pgf();if(!app.font){vita2d_fini();return 1;}
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT,SCE_TOUCH_SAMPLING_STATE_START);
    unsigned previous=0;bool wasTouch=false,swiped=false;int tx=0,ty=0,lastY=0;
    while(app.running){SceCtrlData pad{};if(sceCtrlPeekBufferPositive(0,&pad,1)>0){unsigned b=pad.buttons;if(pad.ly<65)b|=SCE_CTRL_UP;if(pad.ly>190)b|=SCE_CTRL_DOWN;if(pad.lx<65)b|=SCE_CTRL_LEFT;if(pad.lx>190)b|=SCE_CTRL_RIGHT;app.input(b&~previous);previous=b;}
        SceTouchData touch{};if(sceTouchPeek(SCE_TOUCH_PORT_FRONT,&touch,1)>0){bool pressed=touch.reportNum>0;if(pressed){int x=touch.report[0].x/2,y=touch.report[0].y/2;if(!wasTouch){tx=x;ty=lastY=y;swiped=false;}else if(!app.searching&&tx>230&&ty>120&&std::abs(y-lastY)>45){app.move(y<lastY?1:-1);lastY=y;swiped=true;}}else if(wasTouch&&!swiped)app.touch(tx,ty);wasTouch=pressed;}
        app.draw();
    }
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT,SCE_TOUCH_SAMPLING_STATE_STOP);app.release();vita2d_free_pgf(app.font);vita2d_fini();sceKernelExitProcess(0);return 0;
}
