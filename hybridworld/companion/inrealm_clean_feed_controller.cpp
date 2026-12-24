#include "inrealm_clean_feed_controller.h"
#include <utility>
namespace hybridworld::companion{
void InRealmCleanFeedController::setHost(CleanFeedHost h){host_=std::move(h);}
bool InRealmCleanFeedController::enterCleanFeed(StreamQualityPreset p){if(active_){setQualityPreset(p);return true;}if(!host_.capture||!host_.persist||!host_.capture(saved_)||!saved_.valid)return false;preset_=p;host_.persist(saved_);if(host_.quality)host_.quality(p);if(host_.ui)host_.ui(false);active_=true;return true;}
void InRealmCleanFeedController::exitCleanFeed(){if(saved_.valid&&host_.restore)host_.restore(saved_);if(host_.persist)host_.persist(CleanFeedSnapshot{});saved_={};active_=idle_=false;}
void InRealmCleanFeedController::setQualityPreset(StreamQualityPreset p){preset_=p;if(active_&&!idle_&&host_.quality)host_.quality(p);}
void InRealmCleanFeedController::setIdleThrottle(bool i){idle_=i;if(active_&&host_.quality)host_.quality(i?StreamQualityPreset::Idle_5fps:preset_);}
bool InRealmCleanFeedController::recoverAfterRestart(){CleanFeedSnapshot s;if(!host_.load||!host_.load(s)||!s.valid)return false;if(host_.restore)host_.restore(s);if(host_.persist)host_.persist(CleanFeedSnapshot{});saved_={};active_=idle_=false;return true;}
}