#pragma once
#include "inrealm_companion_types.h"
#include <functional>
#include <string>
namespace hybridworld::companion {
struct CleanFeedSnapshot{int width{},height{},fps{};bool ui_visible{true};std::string quality;bool valid{};};
struct CleanFeedHost{std::function<bool(CleanFeedSnapshot&)> capture,load;std::function<void(const CleanFeedSnapshot&)> restore,persist;std::function<void(StreamQualityPreset)> quality;std::function<void(bool)> ui;};
class InRealmCleanFeedController{public:void setHost(CleanFeedHost);bool enterCleanFeed(StreamQualityPreset);void exitCleanFeed();void setQualityPreset(StreamQualityPreset);void setIdleThrottle(bool);bool isCleanFeedActive()const{return active_;}bool recoverAfterRestart();private:CleanFeedHost host_;CleanFeedSnapshot saved_;StreamQualityPreset preset_{StreamQualityPreset::P480_24fps};bool active_{},idle_{};};
}