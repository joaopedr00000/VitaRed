// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "feed.hpp"
#include <fstream>
#include <array>
#include <utility>
#include <cstdio>
#include <sstream>
#include <unordered_set>
namespace vr {
// Local, user-provided UTF-8 TSV. Never requests network resources.
class LocalSource final : public FeedSource {
    std::string path;
public:
    explicit LocalSource(std::string file):path(std::move(file)) {}
    static std::vector<Post> parse(std::istream& in){
        std::vector<Post> result;
        std::unordered_set<std::string> ids;
        std::string line;
        constexpr std::size_t maxBytes=1024*1024, maxLine=8192;
        std::size_t total=0;
        while(result.size()<200 && total<maxBytes){
            line.clear(); char ch; bool oversized=false;
            while(total<maxBytes && in.get(ch)){
                ++total; if(ch=='\n')break;
                if(line.size()<maxLine)line+=ch;else oversized=true;
            }
            if(line.empty() && !in)break;
            if(total==maxBytes)break;
            if(oversized || line.empty())continue;
            if(line.back()=='\r')line.pop_back();
            std::istringstream row(line);
            std::array<std::string,5> f{};
            bool ok=true;
            for(auto& v:f) if(!std::getline(row,v,'\t')){ok=false;break;}
            if(!ok || row.peek()!=EOF || f[0].empty() || f[0].size()>80 ||
               f[1].empty() || f[1].size()>40 || f[2].size()>80 ||
               f[3].empty() || f[3].size()>500 || f[4].size()>7000 ||
               !ids.insert(f[0]).second)continue;
            result.push_back({f[0],f[1],f[2],f[3],f[4],0,0});
        }
        return result;
    }
    std::vector<Post> load() const override{
        std::ifstream in(path,std::ios::binary);
        return in?parse(in):std::vector<Post>{};
    }
};
}
