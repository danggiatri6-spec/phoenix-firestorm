// Link stub: the real InRealmCompanionSlAdapter needs Viewer headers.
#include "inrealm_companion_sl_adapter.h"
namespace hybridworld::companion {
void InRealmCompanionSlAdapter::handleCommand(std::string_view, const boost::json::value&) {}
void InRealmCompanionSlAdapter::applyMove(const MobileMoveCommand&) {}
void InRealmCompanionSlAdapter::applyCamera(const MobileCameraCommand&) {}
void InRealmCompanionSlAdapter::pick(const MobileTapPickCommand&) {}
void InRealmCompanionSlAdapter::performObjectAction(const MobileObjectActionCommand&) {}
void InRealmCompanionSlAdapter::sendChat(const MobileChatSendCommand&) {}
void InRealmCompanionSlAdapter::toggleInRealm(bool) {}
void InRealmCompanionSlAdapter::setQuality(StreamQualityPreset) {}
void InRealmCompanionSlAdapter::refreshConnectionStatus() {}
}
