#include "llviewerprecompiledheaders.h"
#include "inrealm_companion_sl_adapter.h"
#include "inrealm_companion_bridge.h"
#include "inrealm_mode/inrealm_sl_host_bridge.h"
#include "llagent.h"
#include "llagentcamera.h"
#include "llviewerwindow.h"
#include "llviewerobject.h"
#include "llfloaterreg.h"
#include "llfloater.h"
#include <algorithm>
#include <cmath>
namespace hybridworld::companion
{
namespace
{
bool number(const boost::json::object& o, const char* k, F32& v)
{
    auto p=o.if_contains(k); if(!p||!p->is_number()) return false;
    const double n=p->to_number<double>(); if(!std::isfinite(n)) return false;
    v=static_cast<F32>(n); return true;
}
bool boolean(const boost::json::object& o,const char* k,bool& v)
{ auto p=o.if_contains(k); if(!p||!p->is_bool()) return false; v=p->as_bool(); return true; }
std::string stringValue(const boost::json::object& o,const char* k)
{ auto p=o.if_contains(k); return p&&p->is_string()?std::string(p->as_string().c_str()):std::string(); }
}
void InRealmCompanionSlAdapter::handleCommand(std::string_view t,const boost::json::value& p)
{
    if(!InRealmCompanionBridge::getInstance().isMobileStreamActive()||!p.is_object()) return;
    const auto& o=p.as_object();
    if(t=="move") { MobileMoveCommand c; F32 x=0,y=0; if(!number(o,"x",x)||!number(o,"y",y)||!boolean(o,"run",c.run)||!boolean(o,"fly",c.fly)||!boolean(o,"stand_up",c.stand_up))return; c.x=x;c.y=y;applyMove(c); }
    else if(t=="camera") { MobileCameraCommand c; if(!number(o,"delta_yaw",c.delta_yaw)||!number(o,"delta_pitch",c.delta_pitch)||!number(o,"delta_zoom",c.delta_zoom)||!boolean(o,"toggle_mouselook",c.toggle_mouselook))return;applyCamera(c); }
    else if(t=="tap_pick") { MobileTapPickCommand c; if(!number(o,"u",c.u)||!number(o,"v",c.v))return;pick(c); }
    else if(t=="toggle_inrealm") { bool enabled=false;if(boolean(o,"enabled",enabled))toggleInRealm(enabled); }
    else if(t=="object_action") { MobileObjectActionCommand c{stringValue(o,"object_id"),stringValue(o,"action")};performObjectAction(c); }
    else if(t=="send_chat") { MobileChatSendCommand c{stringValue(o,"channel"),stringValue(o,"target_id"),stringValue(o,"text")};sendChat(c); }
    else if(t=="set_quality") { const auto q=stringValue(o,"preset");setQuality(q=="540p30"?StreamQualityPreset::P540_30fps:q=="720p30"?StreamQualityPreset::P720_30fps:q=="idle5"?StreamQualityPreset::Idle_5fps:StreamQualityPreset::P480_24fps); }
}
void InRealmCompanionSlAdapter::applyMove(const MobileMoveCommand& c)
{
    if(!InRealmCompanionBridge::getInstance().isMobileStreamActive()) return;
    if(gAgent.isMovementLocked()) return;
    if(c.fly!=gAgent.getFlying()) gAgent.setFlying(c.fly);
    if(c.stand_up) gAgent.standUp();
    const S32 forward=c.y>0.15f?1:c.y< -0.15f?-1:0;
    const S32 side=c.x>0.15f?1:c.x< -0.15f?-1:0;
    if(forward) gAgent.moveAt(forward,false);
    if(side) gAgent.moveLeft(side);
    if(c.run) gAgent.setControlFlags(AGENT_CONTROL_FAST_AT|AGENT_CONTROL_FAST_LEFT);
}
void InRealmCompanionSlAdapter::applyCamera(const MobileCameraCommand& c)
{
    if(!InRealmCompanionBridge::getInstance().isMobileStreamActive()) return;
    if(c.toggle_mouselook) { if(gAgentCamera.cameraMouselook())gAgentCamera.changeCameraToThirdPerson();else gAgentCamera.changeCameraToMouselook(); }
    gAgent.moveYaw(c.delta_yaw,false); gAgent.movePitch(c.delta_pitch);
    gAgentCamera.mTargetCameraDistance=llclamp(gAgentCamera.mTargetCameraDistance-c.delta_zoom,0.5f,20.f);
}
void InRealmCompanionSlAdapter::pick(const MobileTapPickCommand& c)
{
    if(!InRealmCompanionBridge::getInstance().isMobileStreamActive()||!gViewerWindow)return;
    const S32 x=llclamp(static_cast<S32>(c.u*gViewerWindow->getWindowWidthRaw()),0,gViewerWindow->getWindowWidthRaw()-1);
    const S32 y=llclamp(static_cast<S32>((1.f-c.v)*gViewerWindow->getWindowHeightRaw()),0,gViewerWindow->getWindowHeightRaw()-1);
    LLPickInfo info=gViewerWindow->pickImmediate(x,y,true,true,false,true,false);
    if(info.isValid()&&info.getObject()) { CompanionPickResult result;result.object_id=info.getObjectID().asString();result.name=info.getObject()->getName();result.actions={"touch","sit","pay"};InRealmCompanionBridge::getInstance().pushPickResult(result); }
}
void InRealmCompanionSlAdapter::performObjectAction(const MobileObjectActionCommand& c)
{ if(!InRealmCompanionBridge::getInstance().isMobileStreamActive())return; /* Object action requires verified selection/permission plumbing; fail closed for now. */ }
void InRealmCompanionSlAdapter::sendChat(const MobileChatSendCommand& c)
{ if(!InRealmCompanionBridge::getInstance().isMobileStreamActive())return; /* Chat send is intentionally not wired until channel/IM permission semantics are mapped. */ }
void InRealmCompanionSlAdapter::toggleInRealm(bool enabled)
{ if(!InRealmCompanionBridge::getInstance().isMobileStreamActive())return; auto& host=hybridworld::inrealm::InRealmSlHostBridge::instance();if(enabled)host.enableInRealmModeManually();else host.exitToStandardSlManually(); }
void InRealmCompanionSlAdapter::setQuality(StreamQualityPreset)
{ if(!InRealmCompanionBridge::getInstance().isMobileStreamActive())return; /* Preset controller still needs native window/render setting bindings. */ }
void InRealmCompanionSlAdapter::refreshConnectionStatus(){}
}
