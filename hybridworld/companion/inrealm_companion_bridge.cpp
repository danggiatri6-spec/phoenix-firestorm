#include "inrealm_companion_bridge.h"
#include "inrealm_companion_sl_adapter.h"
#include <boost/json.hpp>
#include <boost/json/src.hpp>
#include <cmath>
#include <utility>
namespace hybridworld::companion {
namespace { bool num(const boost::json::object&o,const char*k,double&v){auto p=o.if_contains(k);if(!p||!p->is_number())return false;v=p->to_number<double>();return std::isfinite(v);} bool boo(const boost::json::object&o,const char*k){auto p=o.if_contains(k);return p&&p->is_bool();} bool str(const boost::json::object&o,const char*k,bool ne=false){auto p=o.if_contains(k);return p&&p->is_string()&&(!ne||!p->as_string().empty());}
bool valid(std::string_view t,const boost::json::value&v){if(!v.is_object())return false;auto&o=v.as_object();double x,y,z;
if(t=="move")return num(o,"x",x)&&num(o,"y",y)&&x>=-1&&x<=1&&y>=-1&&y<=1&&boo(o,"run")&&boo(o,"fly")&&boo(o,"stand_up");
if(t=="camera")return num(o,"delta_yaw",x)&&num(o,"delta_pitch",y)&&num(o,"delta_zoom",z)&&boo(o,"toggle_mouselook");
if(t=="tap_pick")return num(o,"u",x)&&num(o,"v",y)&&x>=0&&x<=1&&y>=0&&y<=1;
if(t=="object_action"){if(!str(o,"object_id",true)||!str(o,"action",true))return false;auto a=o.at("action").as_string();return a=="touch"||a=="sit"||a=="pay";}
if(t=="send_chat")return str(o,"channel")&&str(o,"target_id")&&str(o,"text",true);
if(t=="toggle_inrealm")return boo(o,"enabled");
if(t=="set_quality"){if(!str(o,"preset",true))return false;auto p=o.at("preset").as_string();return p=="480p24"||p=="540p30"||p=="720p30"||p=="idle5";}return false;}}
InRealmCompanionBridge::InRealmCompanionBridge(){handler_=[](std::string_view t,const boost::json::value&p){InRealmCompanionSlAdapter::handleCommand(t,p);};}
InRealmCompanionBridge& InRealmCompanionBridge::getInstance(){static InRealmCompanionBridge b;return b;}
void InRealmCompanionBridge::setTransport(std::unique_ptr<ICompanionTransport> t){transport_->stop();owned_=std::move(t);transport_=owned_?owned_.get():&null_;transport_->setCommandHandler([this](auto t,const auto&p){dispatch(t,p);});}
void InRealmCompanionBridge::setCommandHandler(CommandHandler h){handler_=std::move(h);} bool InRealmCompanionBridge::startTransport(uint16_t p){return transport_->start(p);} void InRealmCompanionBridge::stopTransport(){transport_->stop();mode_=ViewerControlMode::DesktopLocal;}
void InRealmCompanionBridge::dispatch(std::string_view t,const boost::json::value&p){if(isMobileStreamActive()&&handler_&&valid(t,p))handler_(t,p);}
std::string InRealmCompanionBridge::serializeMessage(std::string_view t,const boost::json::value&p){return boost::json::serialize(boost::json::object{{"v",1},{"type",std::string(t)},{"payload",p}});}
bool InRealmCompanionBridge::parseMessage(std::string_view s,std::string&t,boost::json::value&p){try{auto v=boost::json::parse(s);if(!v.is_object())return false;auto&o=v.as_object();auto n=o.if_contains("v"),a=o.if_contains("type"),b=o.if_contains("payload");if(!n||!n->is_int64()||n->as_int64()!=1||!a||!a->is_string()||!b)return false;t=a->as_string().c_str();p=*b;return true;}catch(...){return false;}}
bool InRealmCompanionBridge::handleIncomingJson(std::string_view s){std::string t;boost::json::value p;if(!parseMessage(s,t,p)||!valid(t,p))return false;dispatch(t,p);return true;}
void InRealmCompanionBridge::send(std::string_view t,const boost::json::value&p){if(isMobileStreamActive())transport_->sendJson(serializeMessage(t,p));}
void InRealmCompanionBridge::onMove(const MobileMoveCommand&c){dispatch("move",{{"x",c.x},{"y",c.y},{"run",c.run},{"fly",c.fly},{"stand_up",c.stand_up}});}
void InRealmCompanionBridge::onCamera(const MobileCameraCommand&c){dispatch("camera",{{"delta_yaw",c.delta_yaw},{"delta_pitch",c.delta_pitch},{"delta_zoom",c.delta_zoom},{"toggle_mouselook",c.toggle_mouselook}});}
void InRealmCompanionBridge::onTapPick(const MobileTapPickCommand&c){dispatch("tap_pick",{{"u",c.u},{"v",c.v}});}
void InRealmCompanionBridge::onObjectAction(const MobileObjectActionCommand&c){dispatch("object_action",{{"object_id",c.object_id},{"action",c.action}});}
void InRealmCompanionBridge::onSendChat(const MobileChatSendCommand&c){dispatch("send_chat",{{"channel",c.channel},{"target_id",c.target_id},{"text",c.text}});}
void InRealmCompanionBridge::onToggleInRealm(bool b){dispatch("toggle_inrealm",{{"enabled",b}});} void InRealmCompanionBridge::onSetQuality(StreamQualityPreset p){dispatch("set_quality",{{"preset",toString(p)}});}
void InRealmCompanionBridge::pushWorldState(const CompanionWorldState&s){if(mode_!=ViewerControlMode::MobileWebStream)return;send("world_state",{{"region",s.region},{"parcel",s.parcel},{"inrealm_active",s.inrealm_active},{"user_mode",s.user_mode},{"audio_stream_url",s.audio_stream_url}});}
void InRealmCompanionBridge::pushChatEvent(const CompanionChatEvent&e){if(mode_!=ViewerControlMode::MobileWebStream)return;send("chat",{{"channel",e.channel},{"sender_id",e.sender_id},{"sender_name",e.sender_name},{"text",e.text},{"ts",e.ts}});}
void InRealmCompanionBridge::pushRadarSnapshot(const std::vector<CompanionRadarEntry>&e){if(mode_!=ViewerControlMode::MobileWebStream)return;boost::json::array a;for(auto&v:e)a.push_back({{"avatar_id",v.avatar_id},{"name",v.name},{"pos",boost::json::array{v.pos[0],v.pos[1],v.pos[2]}},{"distance",v.distance}});send("radar",{{"entries",a}});}
void InRealmCompanionBridge::pushPickResult(const CompanionPickResult&r){if(mode_!=ViewerControlMode::MobileWebStream)return;boost::json::array a;for(auto&v:r.actions)a.push_back(v);send("pick_result",{{"object_id",r.object_id},{"name",r.name},{"actions",a}});}
}