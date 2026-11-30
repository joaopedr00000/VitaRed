// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string>
#include <vector>
#include <algorithm>
namespace vr {
struct Comment {int parent; std::string author,body; int score; bool collapsed=false;};
inline std::vector<Comment> demoComments(){return {
 {-1,"sample_reader","This is a fictional thread for testing the comment layout.",42},
 {0,"sample_dev","Nested replies should be indented and individually collapsible.",18},
 {1,"sample_tester","Third level reply: the thread should remain easy to read.",7},
 {-1,"sample_builder","Test scrolling, changing text size and returning to the post.",24},
 {3,"sample_user","Try collapsing this parent comment and expanding it again.",5},
 {-1,"sample_guest","All comments in this laboratory are generated offline.",3},
 {-1,"sample_viewer","A longer reply helps verify line wrapping and navigation.",2}
};}
inline std::vector<int> visibleComments(const std::vector<Comment>& c){
 std::vector<int> out;
 for(int i=0;i<static_cast<int>(c.size());++i){bool hide=false;int parent=c[i].parent;
  while(parent>=0 && parent<i){if(c[parent].collapsed){hide=true;break;}parent=c[parent].parent;}
  if(!hide)out.push_back(i);
 }return out;
}
inline int commentDepth(const std::vector<Comment>& c,int i){int d=0;for(int p=c[i].parent;p>=0&&p<i;p=c[p].parent)++d;return d;}
}
