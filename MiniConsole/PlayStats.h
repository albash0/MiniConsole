#pragma once
// Stable library IDs keep play history intact when changing firmware editions.
namespace PlayStats {
constexpr uint8_t BaseSlots=14, FriendCount=5, Slots=16, PongSlot=15;
uint32_t pongSeconds=0;
bool pongDirty=false;
#ifdef MINICONSOLE_RAIL_GAMES
uint32_t relaySeconds=0;
bool relayDirty=false;
#endif
struct Record {
  uint32_t seconds[BaseSlots]{}, wins=0, losses=0, draws=0, clears=0;
  uint32_t rivals[Together::Records]{};
  char leaders[Together::Records][ConsoleIdentity::NAME_SIZE]{};
  uint16_t badges=0;
  char peers[FriendCount][ConsoleIdentity::NAME_SIZE]{};
};
Record data;
constexpr char KeyName[]="playStats1";
uint32_t &playtime(uint8_t slot) {
  if(slot==PongSlot)return pongSeconds;
#ifdef MINICONSOLE_RAIL_GAMES
  if(slot==BaseSlots)return relaySeconds;
#endif
  if(slot<BaseSlots)return data.seconds[slot];
  static uint32_t unavailable=0;
  return unavailable;
}
constexpr const char *Goals[]={"Play for an hour","Try 5 games","Win a match","Play with 5","Clear a co-op room","Finish a lap","Reach week 10","Finish the trail"};
constexpr uint8_t GoalCount=sizeof(Goals)/sizeof(*Goals);
uint32_t tick=0,lastWrite=0;
uint16_t fraction[Slots]{};
uint8_t last=Slots,page=0,focus=0;
bool dirty=false,failed=false,scored=false;
void load(uint32_t now){
  data={};last=Slots;dirty=failed=scored=false;tick=lastWrite=now;
  memset(fraction,0,sizeof(fraction));
  pongSeconds=storageReady?prefs.getUInt("pongSeconds",0):0;
  pongDirty=false;
  if(storageReady && prefs.getBytesLength(KeyName)==sizeof(data))prefs.getBytes(KeyName,&data,sizeof(data));
#ifdef MINICONSOLE_RAIL_GAMES
  relaySeconds=storageReady?prefs.getUInt("relaySeconds",0):0;
  relayDirty=false;
#endif
  for(auto &peer:data.leaders)peer[sizeof(peer)-1]=0;
  for(auto &peer:data.peers)peer[sizeof(peer)-1]=0;
}
void flush(uint32_t now){
  if(pongDirty) pongDirty=!storageReady||prefs.putUInt("pongSeconds",pongSeconds)!=sizeof(pongSeconds);
  bool relayFailed=false;
#ifdef MINICONSOLE_RAIL_GAMES
  if(relayDirty){
    relayFailed=!storageReady||prefs.putUInt("relaySeconds",relaySeconds)!=sizeof(relaySeconds);
    relayDirty=relayFailed;
  }
#endif
  if(!dirty){failed=relayFailed||pongDirty;lastWrite=now;return;}
  failed=!storageReady || prefs.putBytes(KeyName,&data,sizeof(data))!=sizeof(data);
  dirty=failed;lastWrite=now;
  failed|=relayFailed||pongDirty;
}
void unlock(int bit) {
  if(!(data.badges&(1<<bit))){data.badges|=1<<bit;dirty=true;}
}
uint32_t total(){
  uint32_t t=0;
  for(auto n:data.seconds)t+=n;
#ifdef MINICONSOLE_RAIL_GAMES
  t+=relaySeconds;
#endif
  return t+pongSeconds;
}
void met(const char *name){
  if(!name[0])return;
  int i=0;while(i<FriendCount && strcmp(data.peers[i],name))++i;
  if(i==FriendCount)i--;
  if(!i)return;
  memmove(data.peers[1],data.peers[0],i*sizeof(data.peers[0]));
  memcpy(data.peers[0],name,sizeof(data.peers[0]));dirty=true;
}
void roster(const ConsoleRoom::Room &r){
  if(r.players()==5)unlock(3);
  for(int i=0;i<5;++i)if(r.seats[i].token && i!=r.local)met(r.seats[i].name);
}
bool soloRace(){
  using namespace SwitchbackApp;
  return screen==RACE_SCREEN && (SwitchbackApp::page==TimeTrial||SwitchbackApp::page==Endurance||SwitchbackApp::page==ChallengeRun);
}
bool playing(uint32_t now){
  if(screen==PONG_SCREEN)return PongApp::inRoom && PongApp::room.phase==ConsoleRoom::Playing &&
      !PongApp::room.stalled(now) && !PongApp::room.leaving;
  if(screen==PLAYING || screen==NEW_PLAYING)return true;
  if(screen==BLOCKS_PLAYING)return !battleMode||!battle.frozen(now);
#ifdef MINICONSOLE_GAME_BOY
  if(screen==GB_PLAY)return true;
#endif
#ifdef MINICONSOLE_SNES
  if(screen==SNES_PLAY)return true;
#endif
  if(screen==PARTNERS_ROOM)return !partnersChoosing && partners.started && !partners.paused() &&
    partners.link.phase==ConsoleRoom::Playing && !partners.stalled(now) && partners.game.stage==PocketPartners::PLAY;
  if(screen==SALVAGE_SCREEN)return !SalvageApp::choosing && SalvageApp::game.phase!=SalvageDive::Phase::Results &&
    (!SalvageApp::wireless || (SalvageApp::network.link.phase==ConsoleRoom::Playing && !SalvageApp::network.link.stalled(now)));
#ifdef MINICONSOLE_RAIL_GAMES
  if(screen==REDLINE_SCREEN)return RedlineApp::page==RedlineApp::Running;
  if(screen==FUSE_SCREEN)return !FuseYardApp::yard.finished&&!FuseYardApp::yard.intermission&&
      (FuseYardApp::page==FuseYardApp::Solo||(FuseYardApp::page==FuseYardApp::Wireless&&
       FuseYardApp::room.phase==ConsoleRoom::Playing&&!FuseYardApp::room.stalled(now)));
#endif
  if(soloRace())return !SwitchbackApp::paused && !(SwitchbackApp::page==SwitchbackApp::TimeTrial?
      SwitchbackApp::trial.finished:SwitchbackApp::endless.car.finished);
  auto &m=SwitchbackApp::match;
  return screen==RACE_SCREEN && SwitchbackApp::page==SwitchbackApp::Wireless &&
    m.room.phase==ConsoleRoom::Playing && !m.race.paused && !m.room.stalled(now);
}
void results(){
  uint8_t winners=0,local=0;
  bool finished=false,coop=false;
  if(screen==BLOCKS_OVER && battleMode && battle.phase==BlockBattle::ENDED && battle.outcome!=BlockBattle::LINK_LOST){
    finished=true;local=battle.host?0:1;
    if(battle.outcome==BlockBattle::WIN)winners=1<<local;
    if(battle.outcome==BlockBattle::LOSS)winners=1<<(1-local);
  }else if(screen==PONG_SCREEN && PongApp::inRoom){
    local=PongApp::room.local;
    finished=local<2 && PongApp::room.phase==ConsoleRoom::Finished;
    if(finished)winners=PongApp::match.score[0]==Pong::MaxScore?1:2;
  }else if(screen==RACE_SCREEN && SwitchbackApp::page==SwitchbackApp::Wireless){
    auto &m=SwitchbackApp::match;
    finished=m.room.phase==ConsoleRoom::Finished;local=m.room.local;
    for(int i=0;i<5;++i)if(m.race.players[i].place==1)winners=1<<i;
  }else if(screen==SALVAGE_SCREEN && !SalvageApp::choosing && SalvageApp::wireless){
    auto &r=SalvageApp::network.link;
    finished=r.phase==ConsoleRoom::Finished;winners=SalvageApp::game.winners();
    for(int i=0;i<r.local && i<5;++i)if(r.seats[i].token)++local;
#ifdef MINICONSOLE_RAIL_GAMES
  }else if(screen==FUSE_SCREEN&&FuseYardApp::page==FuseYardApp::Wireless){
    finished=FuseYardApp::room.phase==ConsoleRoom::Finished;
    local=FuseYardApp::room.local;winners=FuseYardApp::yard.winners();
#endif
  }else if(screen==PARTNERS_ROOM && !partnersChoosing && partners.started){
    coop=true;
    finished=partners.game.stage==PocketPartners::CLEARED || partners.game.stage==PocketPartners::COMPLETE;
  }
  if(!finished){scored=false;return;}
  if(scored)return;
  scored=dirty=true;
  if(coop){++data.clears;unlock(4);return;}
  if(!winners || ((winners&(winners-1))&&(winners&(1<<local))))++data.draws;
  else if(winners&(1<<local)){++data.wins;unlock(2);}
  else ++data.losses;
  if(TogetherApp::activeSeed)TogetherApp::group.score(winners);
}
void service(uint32_t now){
  if(screen==GROUP_SCREEN && BattleRadio::control){
    auto &g=TogetherApp::group;
    for(int i=0;i<5;i++)if(g.room.seats[i].token && i!=g.room.local){
      for(int k=0;k<Together::Records;k++)if(g.scores[i][k]>data.rivals[k]){
        data.rivals[k]=g.scores[i][k];
        memcpy(data.leaders[k],g.room.seats[i].name,ConsoleIdentity::NAME_SIZE);
        dirty=true;
      }
    }
  }
  uint32_t elapsed=now-tick;tick=now;
  uint8_t active=playing(now)?TFTLibrary::slot(menuItem):Slots;
  if(last<Slots){
    uint64_t ms=uint64_t(elapsed)+fraction[last];
    fraction[last]=ms%1000;
    if(ms>=1000){
      playtime(last)+=ms/1000;
      if(last==PongSlot)pongDirty=true;else
#ifdef MINICONSOLE_RAIL_GAMES
      if(last==BaseSlots)relayDirty=true;else
#endif
      dirty=true;
      unsigned count=0;for(int i=0;i<Slots;++i)count+=playtime(i)!=0;
      if(count>=5)unlock(1);
      if(total()>=3600)unlock(0);
    }
  }
  if(active!=last && active<Slots){
    if(active==PongSlot)roster(PongApp::room);
    else if(active==TFTLibrary::slot(PARTNERS))roster(partners.link);
    else if(menuItem==SALVAGE && SalvageApp::wireless)roster(SalvageApp::network.link);
    else if(menuItem==SWITCHBACK && SwitchbackApp::page==SwitchbackApp::Wireless)roster(SwitchbackApp::match.room);
#ifdef MINICONSOLE_RAIL_GAMES
    else if(menuItem==FUSE_YARD&&FuseYardApp::page==FuseYardApp::Wireless)roster(FuseYardApp::room);
#endif
    else if(battleMode && TogetherApp::activeSeed)roster(TogetherApp::group.room);
  }
  if(soloRace() && SwitchbackApp::page==SwitchbackApp::TimeTrial && SwitchbackApp::trial.finished)unlock(5);
  if(screen==NEW_PLAYING && menuItem==MOTORWAYS && motorways.week()>=10)unlock(6);
  if(screen==NEW_OVER && menuItem==PINE_DIVIDE && pine.stage==PineDivide::Arrived)unlock(7);
  results();
  if((last<Slots && active==Slots) || now-lastWrite>=120000 ||
     (dirty && !failed && (screen==HOME || screen==GROUP_SCREEN)))flush(now);
  last=active;
}
void handle(){
  if(buttons[B].pressed){changeScreen(SYSTEM_MENU);return;}
  int d=int(buttons[RIGHT].pressed)-int(buttons[LEFT].pressed);
  int v=int(buttons[DOWN].pressed)-int(buttons[UP].pressed);
  if(d){page=(page+6+d)%6;focus=0;}
  int count=page==1?visibleGameRank(GAME_COUNT):page==3?GoalCount:0;
  if(v && count)focus=(focus+count+v)%count;
}
}
