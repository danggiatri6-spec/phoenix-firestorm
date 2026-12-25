#include "../hybridworld/companion/inrealm_companion_bridge.h"
#include "../hybridworld/companion/inrealm_clean_feed_controller.h"

#include <cassert>
#include <string>

using namespace hybridworld::companion;

int main()
{
    auto& bridge = InRealmCompanionBridge::getInstance();
    assert(bridge.controlMode() == ViewerControlMode::DesktopLocal);
    assert(!bridge.isMobileStreamActive());
    assert(!bridge.startTransport(0)); // Null transport is deliberately inert.

    const boost::json::value payload = {
        {"x", 0.25}, {"y", -0.5}, {"run", true}, {"fly", false}, {"stand_up", false}
    };
    const auto wire = InRealmCompanionBridge::serializeMessage("move", payload);
    std::string type;
    boost::json::value parsed;
    assert(InRealmCompanionBridge::parseMessage(wire, type, parsed));
    assert(type == "move");
    assert(parsed == payload);
    assert(!InRealmCompanionBridge::parseMessage("{broken", type, parsed));
    assert(!InRealmCompanionBridge::parseMessage(std::string(16 * 1024 + 1, ' '), type, parsed));
    assert(!bridge.handleIncomingJson(InRealmCompanionBridge::serializeMessage(
        "camera", {{"delta_yaw", 1000000}, {"delta_pitch", 0},
            {"delta_zoom", 0}, {"toggle_mouselook", false}})));
    assert(!bridge.handleIncomingJson(InRealmCompanionBridge::serializeMessage(
        "unknown_command", boost::json::object{})));
    assert(!bridge.handleIncomingJson(InRealmCompanionBridge::serializeMessage(
        "send_chat", {{"channel", "local"}, {"target_id", ""},
            {"text", std::string(1025, 'x')}})));
    assert(!bridge.handleIncomingJson(InRealmCompanionBridge::serializeMessage(
        "move", {{"x", 9}, {"y", 0}, {"run", false}, {"fly", false}, {"stand_up", false}})));

    // A failed durable snapshot write must leave the desktop untouched.
    bool quality_changed = false;
    bool ui_changed = false;
    CleanFeedSnapshot snapshot;
    snapshot.width = 1920;
    snapshot.height = 1080;
    snapshot.fps = 60;
    snapshot.valid = true;

    InRealmCleanFeedController controller;
    CleanFeedHost host;
    host.capture = [&](CleanFeedSnapshot& out) { out = snapshot; return true; };
    host.persist = [](const CleanFeedSnapshot&) { return false; };
    host.quality = [&](StreamQualityPreset) { quality_changed = true; return true; };
    host.ui = [&](bool) { ui_changed = true; return true; };
    controller.setHost(host);
    assert(!controller.enterCleanFeed(StreamQualityPreset::P720_30fps));
    assert(!controller.isCleanFeedActive());
    assert(!quality_changed);
    assert(!ui_changed);

    // A UI apply failure rolls back, but leaves the recovery marker if restore fails.
    bool restore_called = false;
    bool persisted_recovery = false;
    host.persist = [&](const CleanFeedSnapshot& value) {
        if (value.valid) persisted_recovery = true;
        return true;
    };
    host.quality = [](StreamQualityPreset) { return true; };
    host.ui = [](bool visible) { return visible; }; // Hiding UI fails.
    host.restore = [&](const CleanFeedSnapshot&) { restore_called = true; return false; };
    controller.setHost(host);
    assert(!controller.enterCleanFeed(StreamQualityPreset::P720_30fps));
    assert(restore_called);
    assert(persisted_recovery);
    assert(!controller.isCleanFeedActive());

    // Restart recovery clears the marker only after a successful restore.
    bool marker_cleared = false;
    host.load = [&](CleanFeedSnapshot& out) { out = snapshot; return true; };
    host.restore = [](const CleanFeedSnapshot&) { return true; };
    host.persist = [&](const CleanFeedSnapshot& value) {
        marker_cleared = !value.valid;
        return true;
    };
    controller.setHost(host);
    assert(controller.recoverAfterRestart());
    assert(marker_cleared);
    return 0;
}
