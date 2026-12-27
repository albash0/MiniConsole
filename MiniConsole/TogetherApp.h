#pragma once
#include "Together.h"

namespace TogetherApp {
using namespace Together;
constexpr uint8_t Games[] = {SWITCHBACK,SALVAGE,PARTNERS,BLOCKS};
constexpr const char *Titles[] = {"Switchback","Flip 7","Partners","Block Battle"};
constexpr const char *Short[] = {"RACE","FLIP","COOP","DUEL"};
Session group;
enum Page : uint8_t { Choose, Lobby, Closing };
Page page=Choose;
uint32_t sentAt=0,closeAt=0,activeSeed=0,frameAt=0;
bool hosting=true,error=false;
uint8_t previousGame=0;
uint8_t available() {
  uint8_t mask=0;
  for(int i=0;i<Count;++i)if(gameVisible(Games[i]))mask|=1<<i;
  return mask;
}
void open() {
  previousGame=menuItem;
  group=Session{};
  page=Choose;error=false;activeSeed=0;
  changeScreen(GROUP_SCREEN);
}
void exitHub() {
  BattleRadio::control=nullptr;
  BattleRadio::stop();
  battleMode=false;activeSeed=0;
  menuItem=previousGame;
  changeScreen(HOME);
}
bool consume(const BattleRadio::Message &m) {
  if(m.length!=ConsoleRoom::PACKET_SIZE || memcmp(m.data,Magic,4))return false;
  if(page!=Closing)group.receive(m.mac,m.data,m.length,m.rssi,frameAt);
  return true;
}
void enterGame(uint32_t now) {
  auto &r=group.room;
  if(!group.allowed() || r.local>=5 || r.players()<2 || !group.seed)return;
  const bool host=r.host;
  activeSeed=group.seed;
  menuItem=Games[group.choice];TFTLibrary::record(menuItem);
  battleMode=false;partnersClosing=false;
  if(group.choice==Race){
    namespace S=SwitchbackApp;
    S::open(now);
    S::page=S::Wireless;
    S::selectedCourse=Switchback::CourseId(group.option%Switchback::CourseCount);
    S::match.open(host,r.token,consoleName,now,S::selectedCourse,S::selectedCar);
    S::match.courseId=S::selectedCourse;
    memcpy(S::match.room.magic,group.option?Switchback::CourseSignature:Switchback::RailSignature,4);
    group.bind(S::match.room,now);
    S::sentAt=now-200;
  }else if(group.choice==Cards){
    namespace C=SalvageApp;
    C::wireless=true;C::hosting=host;C::choosing=C::staying=false;
    C::shownRevision=0;C::sentAt=now-200;
    C::network.open(host,r.token,consoleName,now);
    group.bind(C::network.link,now);
    changeScreen(SALVAGE_SCREEN);
  }else if(group.choice==Partners){
    partnersChoosing=false;partnersHost=host;partnersError=false;
    partnersPlayerCount=r.players();partners.playerCount=partnersPlayerCount;
    partnersLevel=group.option%PocketPartners::LEVELS;
    partners.open(host,r.token,activeSeed,now,partnersLevel,consoleName);
    group.bind(partners.link,now);partnersSentAt=now-200;
    changeScreen(PARTNERS_ROOM);
  }else{
    battleMode=true;battleChoosing=battleLeaving=battleRadioError=battleFrozen=clearAnimating=false;
    battle.open(host,r.token,activeSeed,now,group.option%3);
    battle.session=activeSeed;battle.phase=BlockBattle::LOBBY;
    battle.paired=battle.ready=true;
    uint8_t other=0;
    if(host)while(++other<5 && !r.seats[other].token){}
    if(other>=5){battleMode=false;group.back();return;}
    battle.peerNonce=r.seats[other].token;
    memcpy(battle.peer,host?r.seats[other].mac:r.hostMac,6);
    battleSentAt=now-200;
    changeScreen(BATTLE_LOBBY);
  }
}
void returnGroup(){
  group.back();
  battleMode=false;partnersClosing=false;
  activeSeed=0;
  changeScreen(GROUP_SCREEN);
  sentAt-=500;
}
void handle(uint32_t now) {
  if(page==Closing)return;
  auto &r=group.room;
  int d=int(buttons[RIGHT].pressed)-int(buttons[LEFT].pressed);
  int v=int(buttons[DOWN].pressed)-int(buttons[UP].pressed);
  if(page==Choose) {
    if(buttons[B].pressed){exitHub();return;}
    if(d||v)hosting=!hosting;
    if(buttons[A].pressed){
      error=!available()||!BattleRadio::begin(ConsoleRoom::PACKET_SIZE);
      if(error)return;
      group.open(hosting,esp_random(),consoleName,available(),now);
      const uint32_t records[]={best,blocksBest,breakoutBest,invadersBest,motorBest};
      memcpy(group.personal,records,sizeof(records));
      BattleRadio::control=consume;
      sentAt=now-200;page=Lobby;
    }
    return;
  }
  if(buttons[B].pressed){
    if(!r.room||r.phase==ConsoleRoom::Closed){exitHub();return;}
    page=Closing;closeAt=now;r.leaving=true;if(r.host)r.phase=ConsoleRoom::Closed;
    return;
  }
  if(r.phase!=ConsoleRoom::Lobby || r.local>=5)return;
  if(d){
    auto &selected=r.host?group.choice:group.vote;
    do{selected=(selected+Count+d)%Count;}while(!(group.installed&(1<<selected)));
    if(r.host){group.option=0;group.back();}
  }
  if(v && r.host){
    int count=group.choice==Race?Switchback::CourseCount:group.choice==Partners?partnersUnlocked+1:group.choice==Battle?3:1;
    group.option=(group.option+count+v)%count;
    if(count>1)group.back();
  }
  if(buttons[A].pressed){
    if(!r.host)r.action(now);
    else {
      uint32_t seed=esp_random();
      // The game's host token is the round seed. Keep it distinct from guest IDs.
      for(;;){
        bool taken=!seed;
        for(const auto &s:r.seats)taken|=s.token==seed;
        if(!taken)break;
        ++seed;
      }
      if(!group.start(seed,now))playSound(Sound::Error,now);
      else sentAt=now-500;
    }
  }
}
// Intercept game exits before the standalone controllers can stop Wi-Fi.
// The guest repeats its return request until the host acknowledges with a new epoch.
bool gameExit() {
  if(!activeSeed)return false;
  bool leave=false;
  if(group.choice==Battle)leave=battleLeaving || (screen==BATTLE_LOBBY&&buttons[B].pressed) ||
    (screen==BLOCKS_OVER && (buttons[A].pressed||buttons[LEFT].pressed||buttons[B].pressed));
  if(group.choice==Partners)leave=partnersClosing || partners.link.phase==ConsoleRoom::Closed;
  if(group.choice==Cards)leave=SalvageApp::network.link.leaving||SalvageApp::network.link.phase==ConsoleRoom::Closed;
  if(group.choice==Race)leave=SwitchbackApp::match.room.leaving||SwitchbackApp::match.room.phase==ConsoleRoom::Closed;
  if(leave)returnGroup();
  return leave;
}
void service(uint32_t now){
  if(!BattleRadio::control)return;
  auto &r=group.room;
  if(screen==GROUP_SCREEN){BattleRadio::Message m;while(BattleRadio::poll(m)){}}
  if(page==Closing){
    if(now-closeAt>=460){exitHub();return;}
  }else{
    group.update(now);
    if(activeSeed && (r.phase!=ConsoleRoom::Playing || group.seed!=activeSeed)){
      activeSeed=0;battleMode=false;partnersClosing=false;
      changeScreen(GROUP_SCREEN);
    }
    if(!activeSeed && !group.returning && r.phase==ConsoleRoom::Playing)enterGame(now);
  }
  const uint32_t interval=activeSeed?310+r.token%53:r.period();
  if(r.room && now-sentAt>=interval){
    uint8_t data[ConsoleRoom::PACKET_SIZE];
    group.write(data);
    if(BattleRadio::sendRaw(r.host?nullptr:r.hostMac,data,sizeof(data)))sentAt=now;
  }
}
}
