#include "channel_organizer.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace rdlp;
    assert(YouTubeChannelBase("https://www.youtube.com/@example/videos") == "https://www.youtube.com/@example");
    assert(YouTubeChannelBase("https://m.youtube.com/@example/shorts?x=1") == "https://www.youtube.com/@example");
    assert(YouTubeChannelBase("https://www.youtube.com/channel/UC123/playlists") == "https://www.youtube.com/channel/UC123");
    assert(YouTubeChannelBase("https://www.youtube.com/user/example/streams") == "https://www.youtube.com/user/example");
    assert(YouTubeChannelBase("https://www.youtube.com/watch?v=abc").empty());
    assert(YouTubeChannelBase("https://www.youtube.com/playlist?list=abc").empty());
    assert(YouTubeChannelBase("https://youtube.com.evil.example/@example").empty());
    assert(!ChannelSectionFolder("videos").empty());
    assert(!ChannelSectionFolder("shorts").empty());
    assert(!ChannelSectionFolder("playlists").empty());
    assert(ChannelSectionFolder("streams").empty());
    std::cout << "Channel URL and section tests passed.\n";
}
