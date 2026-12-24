#pragma once

#include "inrealm_companion_types.h"

#include <functional>
#include <string>

namespace hybridworld::companion
{
struct CleanFeedSnapshot
{
    int width{};
    int height{};
    int fps{};
    bool ui_visible{ true };
    std::string quality;
    bool valid{};
};

struct CleanFeedHost
{
    std::function<bool(CleanFeedSnapshot&)> capture;
    std::function<bool(CleanFeedSnapshot&)> load;
    std::function<bool(const CleanFeedSnapshot&)> restore;
    std::function<bool(const CleanFeedSnapshot&)> persist;
    std::function<bool(StreamQualityPreset)> quality;
    std::function<bool(bool)> ui;
};

class InRealmCleanFeedController
{
public:
    void setHost(CleanFeedHost host);

    // The snapshot must be durably persisted before any desktop state changes.
    bool enterCleanFeed(StreamQualityPreset preset);

    // Returns false and retains the recovery snapshot when restoration or
    // clearing the persisted recovery marker fails.
    bool exitCleanFeed();

    bool setQualityPreset(StreamQualityPreset preset);
    bool setIdleThrottle(bool idle);

    bool isCleanFeedActive() const { return active_; }
    bool recoverAfterRestart();

private:
    bool restoreSnapshot(const CleanFeedSnapshot& snapshot);

    CleanFeedHost host_;
    CleanFeedSnapshot saved_;
    StreamQualityPreset preset_{ StreamQualityPreset::P480_24fps };
    bool active_{};
    bool idle_{};
};
} // namespace hybridworld::companion
