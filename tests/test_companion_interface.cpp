#include "../hybridworld/companion/inrealm_companion_bridge.h"
#include <cassert>
#include <string>
using namespace hybridworld::companion;
int main()
{
    auto& bridge = InRealmCompanionBridge::getInstance();
    assert(bridge.controlMode() == ViewerControlMode::DesktopLocal);
    assert(!bridge.isMobileStreamActive());
    assert(!bridge.startTransport(0)); // Null transport is deliberately inert.

    const boost::json::value payload = {{"x", 0.25}, {"y", -0.5}, {"run", true}, {"fly", false}, {"stand_up", false}};
    const auto wire = InRealmCompanionBridge::serializeMessage("move", payload);
    std::string type;
    boost::json::value parsed;
    assert(InRealmCompanionBridge::parseMessage(wire, type, parsed));
    assert(type == "move");
    assert(parsed == payload);
    assert(!InRealmCompanionBridge::parseMessage("{broken", type, parsed));
    assert(!bridge.handleIncomingJson(InRealmCompanionBridge::serializeMessage("move", {{"x", 9}, {"y", 0}, {"run", false}, {"fly", false}, {"stand_up", false}})));
    return 0;
}
