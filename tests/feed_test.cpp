// SPDX-License-Identifier: GPL-3.0-or-later
#include "feed.hpp"
#include "local_source.hpp"
#include "lab.hpp"
#include <sstream>
#include <cassert>
int main(){
    vr::SampleSource source; vr::Feed f(source);
    assert(f.visible().size()==6);
    f.vote(0,1); assert(f.posts[0].vote==1);
    f.vote(0,1); assert(f.posts[0].vote==0);
    f.vote(0,-1); assert(f.posts[0].vote==-1);
    f.vote(0,2); assert(f.posts[0].vote==-1);
    f.vote(999,1);
    f.bookmark(2); f.tab=vr::Tab::Saved;
    assert(f.visible().size()==1 && f.visible()[0]==2);
    f.bookmark(2); assert(f.visible().empty());
    f.tab=vr::Tab::Home; f.community="vitahacks"; assert(f.visible().size()==2);
    f.community.clear(); f.sort=vr::Sort::New; assert(f.visible().front()==5);
    f.sort=vr::Sort::Top; assert(f.visible().front()==0);
    f.query="HANDHELD GAMING"; assert(f.visible().size()==1 && f.visible()[0]==3);
    f.query="does not exist"; assert(f.visible().empty());
    f.query.clear(); assert(f.visible().size()==6);
    f.tab=vr::Tab::Settings; assert(f.visible().empty());
    std::istringstream input("1\tvitahacks\treader\tTitle\tBody\n1\tduplicate\treader\tTitle\tBody\nbad\n2\tcommunity\treader\tAnother title\tAnother body\n");
    auto imported=vr::LocalSource::parse(input);
    assert(imported.size()==2 && imported[1].community=="community");
    std::istringstream oversized(std::string(9000,'x')+"\n3\tcommunity\treader\tTitle\tBody\n");
    assert(vr::LocalSource::parse(oversized).size()==1);
    auto comments=vr::demoComments();
    assert(vr::visibleComments(comments).size()==7);
    assert(vr::commentDepth(comments,2)==2);
    comments[0].collapsed=true; assert(vr::visibleComments(comments).size()==5);
    comments[0].collapsed=false; comments[1].collapsed=true;
    assert(vr::visibleComments(comments).size()==6);
    comments[1].collapsed=false; assert(vr::visibleComments(comments).size()==7);
}
