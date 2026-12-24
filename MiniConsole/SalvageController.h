#pragma once
#include "SalvageLink.h"
namespace SalvageApp {
using SalvageDive::Phase;
constexpr uint32_t EXIT_HOLD_MS=650;
SalvageDive::Game game;
SalvageLink::Session network;
uint8_t seats=2,releaseTag=0,row=0;
bool choosing=true,staying=false,wireless=false,hosting=true,radioError=false;
uint32_t sentAt=0,leftAt=0,shownRevision=0;
uint8_t playerCount(){return seats;}
bool ownTurn(){return !wireless||network.ownTurn();}
void close(){BattleRadio::stop();staying=false;changeScreen(HOME);}
void open(){BattleRadio::stop();battleMode=false;network=SalvageLink::Session{};choosing=true;staying=false;row=0;radioError=false;shownRevision=0;changeScreen(SALVAGE_SCREEN);}
void leave(uint32_t now){
  staying=false;
  if(!wireless||!network.link.room||network.link.phase==ConsoleRoom::Closed){close();return;}
  network.link.leaving=true;if(network.link.host)network.link.phase=ConsoleRoom::Closed;
  leftAt=now;sentAt=now-150;
}
void selectRelease(){releaseTag=1;while(releaseTag<SalvageDive::TAGS&&!(game.tags&SalvageDive::tagBit(releaseTag)))++releaseTag;}
bool action(SalvageLink::Action action,uint8_t tag,uint32_t now){
  if(wireless)return network.request(action,tag,now);
  bool changed=false;
  switch(action){
    case SalvageLink::Hit:changed=game.hit();break;
    case SalvageLink::Stay:changed=game.stay();break;
    case SalvageLink::Release:changed=game.release(tag);break;
    case SalvageLink::Next:changed=game.advance();break;
    default:break;
  }
  if(changed){if(game.phase==Phase::Release)selectRelease();playSound(game.phase==Phase::Bust?Sound::Hurt:game.bonusBanked?Sound::Win:Sound::Deal,now);}
  return changed;
}
void handle(uint32_t now){
  if(choosing){
    if(buttons[B].pressed){close();return;}
    if(buttons[UP].repeated||buttons[DOWN].repeated)row^=1;
    int dir=buttons[RIGHT].repeated?1:buttons[LEFT].repeated?-1:0;
    if(dir){if(!row)wireless=!wireless;else if(wireless)hosting=!hosting;else{int n=int(seats)+dir;seats=n<2?2:n>5?5:n;}}
    if(buttons[A].pressed){
      if(wireless){
        radioError=!BattleRadio::begin(SalvageLink::PACKET_SIZE);
        if(radioError)return;
        network.open(hosting,esp_random(),consoleName,now);sentAt=now-150;
      }else{game.begin(seats,SalvageDive::DEFAULT_TARGET,esp_random());playSound(Sound::Start,now);}
      choosing=false;staying=false;
    }
    return;
  }
  if(wireless){
    auto &link=network.link;
    if(link.leaving)return;
    if(link.phase==ConsoleRoom::Lobby||link.phase==ConsoleRoom::Countdown||link.phase==ConsoleRoom::Closed){
      if(buttons[B].pressed){leave(now);return;}
      if(buttons[A].pressed)link.action(now);
      return;
    }
    if(buttons[B].held&&now-buttons[B].heldAt>=EXIT_HOLD_MS){leave(now);return;}
    if(link.phase==ConsoleRoom::Finished){if(buttons[A].pressed&&link.host)link.action(now);return;}
    if(!ownTurn()||link.stalled(now)||network.pending)return;
  }
  if(game.phase==Phase::Release){
    int dir=buttons[RIGHT].repeated||buttons[DOWN].repeated?1:buttons[LEFT].repeated||buttons[UP].repeated?-1:0;
    if(dir){do{releaseTag=uint8_t((int(releaseTag)-1+dir+SalvageDive::TAGS)%SalvageDive::TAGS+1);}while(!(game.tags&SalvageDive::tagBit(releaseTag)));}
    if(buttons[A].pressed)action(SalvageLink::Release,releaseTag,now);
    if(buttons[B].pressed)action(SalvageLink::Release,0,now);
    return;
  }
  if(game.phase!=Phase::Playing){
    if(buttons[B].pressed&&!wireless){close();return;}
    if(buttons[A].pressed){
      if(game.phase==Phase::Handoff){game.startDive();playSound(Sound::Start,now);}
      else if(game.phase==Phase::Results)choosing=true;
      else action(SalvageLink::Next,0,now);
    }
    return;
  }
  if(buttons[B].pressed)staying=true;
  if(staying){
    if(buttons[B].held&&now-buttons[B].heldAt>=EXIT_HOLD_MS){leave(now);return;}
    if(!buttons[B].held){staying=false;action(SalvageLink::Stay,0,now);}
  }
  if(buttons[A].pressed&&!staying)action(SalvageLink::Hit,0,now);
}
void service(uint32_t now){
  if(screen!=SALVAGE_SCREEN||choosing||!wireless)return;
  uint32_t old=shownRevision;Phase oldPhase=game.phase;
  BattleRadio::Message message;
  while(BattleRadio::poll(message))if(!network.link.leaving)network.receive(message.mac,message.data,message.length,now);
  if(!network.link.leaving)network.update(now);
  game=network.game;shownRevision=network.revision;
  if(network.revision!=old){
    staying=false;if(game.phase==Phase::Release)selectRelease();
    playSound(game.phase==Phase::Bust?Sound::Hurt:game.phase==Phase::Results||game.bonusBanked?Sound::Win:Sound::Deal,now);
  }
  if(oldPhase!=game.phase)staying=false;
  auto &link=network.link;
  if(link.room&&now-sentAt>=link.period()&&(link.host||link.phase!=ConsoleRoom::Closed||link.leaving)){
    uint8_t data[SalvageLink::PACKET_SIZE];network.write(data);
    if(BattleRadio::sendRaw(link.host?nullptr:link.hostMac,data,sizeof(data)))sentAt=now;
  }
  if(link.leaving&&now-leftAt>=400)close();
}
}
