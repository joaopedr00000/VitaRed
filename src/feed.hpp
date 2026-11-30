// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include <cstddef>
#include <cctype>

namespace vr {
enum class Tab { Home, Popular, Communities, Saved, Settings };
enum class Sort { Hot, New, Top };
struct Post {
    std::string id, community, author, title, body;
    int score, comments;
    bool saved=false;
    int vote=0;
};
class FeedSource {
public:
    virtual ~FeedSource() = default;
    virtual std::vector<Post> load() const = 0;
};
class SampleSource final : public FeedSource {
public:
    std::vector<Post> load() const override {
        return {
          {"1","vitahacks","sample_dev","A new chapter for Vita homebrew","A fictional discussion about native applications and keeping handheld communities alive. This longer sample is included to test the reading screen on PlayStation Vita. Try changing the reading font in Settings, then open this post again. The article should stay inside the card without overlapping its footer or sidebar. Use the directional buttons or swipe up and down to move through the text. Returning to the feed should preserve the selected post. You can also switch to the sample discussion, collapse replies, and browse the illustrated media gallery. All content shown in this example is local and fictional. No internet connection or account is needed. The laboratory is intended to expose layout problems before a real data source is connected.",248,32},
          {"2","PSVitaHomebrew","sample_reader","What is your favorite homebrew app?","Share your favorite offline tools, games and utilities. This is a local preview.",86,19},
          {"3","opensource","sample_coder","Small devices, big ideas","Open source tools can make older hardware useful for many more years.",153,12},
          {"4","gaming","sample_player","Handheld gaming memories","What made your first handheld special? This example is not a live Reddit post.",71,8},
          {"5","vitahacks","sample_builder","Building a cleaner native interface","Readable typography, physical controls and a responsive layout matter.",112,9},
          {"6","opensource","sample_dev","Designing for low memory","Keep texture caches bounded and do expensive work away from rendering.",55,5}
        };
    }
};
class Feed {
public:
    explicit Feed(const FeedSource& source): posts(source.load()) {}
    std::vector<Post> posts;
    Tab tab=Tab::Home;
    Sort sort=Sort::Hot;
    std::string community, query;
    static std::string lower(std::string s){for(auto& c:s)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return s;}
    std::vector<std::size_t> visible() const {
        std::vector<std::size_t> v;
        if(tab==Tab::Settings || tab==Tab::Communities) return v;
        for(std::size_t i=0;i<posts.size();++i) {
            const auto& p=posts[i];
            if(tab==Tab::Saved && !p.saved) continue;
            if(!community.empty() && tab==Tab::Home && p.community!=community) continue;
            if(!query.empty() && lower(p.title+" "+p.community+" "+p.author+" "+p.body).find(lower(query))==std::string::npos)continue;
            v.push_back(i);
        }
        if(sort==Sort::Top || tab==Tab::Popular)
            std::stable_sort(v.begin(),v.end(),[&](auto a,auto b){return posts[a].score+posts[a].vote>posts[b].score+posts[b].vote;});
        else if(sort==Sort::New) std::reverse(v.begin(),v.end());
        return v;
    }
    void vote(std::size_t i,int value) {
        if(i>=posts.size() || value < -1 || value > 1) return;
        posts[i].vote=posts[i].vote==value?0:value;
    }
    void bookmark(std::size_t i) { if(i<posts.size()) posts[i].saved=!posts[i].saved; }
};
}
