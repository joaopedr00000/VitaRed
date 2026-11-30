// SPDX-License-Identifier: GPL-3.0-or-later
#include "feed.hpp"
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
    f.tab=vr::Tab::Settings; assert(f.visible().empty());
}
