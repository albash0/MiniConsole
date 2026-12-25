#pragma once
#include "ConsoleRoom.h"
#include "SalvageDive.h"

namespace SalvageLink {
constexpr uint8_t PACKET_SIZE=ConsoleRoom::PACKET_SIZE;
static_assert(ConsoleRoom::DATA_SIZE>=29,"Card snapshots fit the room payload");
enum Action:uint8_t { None,Hit,Stay,Release,Next };
inline void put16(uint8_t *b,uint16_t v){b[0]=v;b[1]=v>>8;}
inline uint16_t get16(const uint8_t *b){return uint16_t(b[0])|uint16_t(b[1])<<8;}
struct Session {
  ConsoleRoom::Room link;
  SalvageDive::Game game;
  uint32_t revision=0;
  uint16_t serial=0;
  bool pending=false;
  void open(bool host,uint32_t token,const char *name,uint32_t now){*this=Session{};link.open(host,token,name,now,"SD01");}
  uint8_t playerSlot()const{uint8_t n=0;for(uint8_t i=0;i<ConsoleRoom::PLAYERS;++i)if(link.seats[i].token){if(n++==game.player)return i;}return ConsoleRoom::NONE;}
  bool ownTurn()const{return link.local==playerSlot()&&link.phase==ConsoleRoom::Playing;}
  const char *playerName(uint8_t player)const{uint8_t n=0;for(const auto &s:link.seats)if(s.token&&n++==player)return s.name;return "Player";}
  bool apply(uint8_t slot,Action action,uint8_t tag,uint32_t expected,uint32_t now){
    if(link.phase!=ConsoleRoom::Playing||link.stalled(now)||slot!=playerSlot()||expected!=revision)return false;
    bool changed=false;
    switch(action){
      case Hit:changed=game.hit();break;
      case Stay:changed=game.stay();break;
      case Release:changed=game.release(tag);break;
      case Next:changed=game.advance();if(changed&&game.phase==SalvageDive::Phase::Handoff)game.startDive();break;
      default:break;
    }
    if(changed){++revision;if(game.phase==SalvageDive::Phase::Results)link.phase=ConsoleRoom::Finished;}
    return changed;
  }
  bool request(Action action,uint8_t tag,uint32_t now){
    if(!ownTurn()||link.stalled(now)||pending||link.leaving)return false;
    if(link.host)return apply(link.local,action,tag,revision,now);
    uint8_t *data=link.inputs[link.local];if(!++serial)++serial;
    put16(data,serial);BlockBattle::put32(data+2,revision);data[6]=action;data[7]=tag;pending=true;return true;
  }
  void snapshot(){
    uint8_t *b=link.snapshot;memset(b,0,ConsoleRoom::DATA_SIZE);BlockBattle::put32(b,revision);
    for(int i=0;i<SalvageDive::MAX_PLAYERS;++i)put16(b+4+2*i,game.scores[i]);
    put16(b+14,game.tags);put16(b+16,game.pot);put16(b+18,game.dive);
    b[20]=uint8_t(game.phase);b[21]=game.player;b[22]=game.players;b[23]=game.target;
    b[24]=game.lastCard;b[25]=game.lastGain;b[26]=game.cutTag;b[27]=(game.sonar?1:0)|(game.coil?2:0)|(game.bonusBanked?4:0);b[28]=game.peek();
  }
  static bool readGame(const uint8_t *b,uint8_t players,SalvageDive::Game &g){
    if(b[20]>uint8_t(SalvageDive::Phase::Release)||b[21]>=players||b[22]!=players||!SalvageDive::validTarget(b[23])||b[24]>SalvageDive::CargoLink||b[26]>SalvageDive::TAGS||b[27]>7||b[28]>SalvageDive::CargoLink||(get16(b+14)>>SalvageDive::TAGS)||!get16(b+18))return false;
    g=SalvageDive::Game{};for(int i=0;i<SalvageDive::MAX_PLAYERS;++i)g.scores[i]=get16(b+4+2*i);
    g.tags=get16(b+14);g.pot=get16(b+16);g.dive=get16(b+18);g.phase=SalvageDive::Phase(b[20]);g.player=b[21];g.players=players;g.target=b[23];
    g.lastCard=b[24];g.lastGain=b[25];g.cutTag=b[26];g.sonar=b[27]&1;g.coil=b[27]&2;g.bonusBanked=b[27]&4;
    // Only expose a preview when the drawn special card permits one. Never send the deck.
    g.deckSize=b[28]?1:0;g.deck[0]=b[28];return true;
  }
  bool receive(const uint8_t *mac,const uint8_t *data,uint8_t size,uint32_t now){
    ConsoleRoom::Room next=link;if(!next.receive(mac,data,size,now))return false;
    SalvageDive::Game view;
    if(!link.host&&(next.phase==ConsoleRoom::Playing||next.phase==ConsoleRoom::Finished)){
      if(!readGame(next.snapshot,next.players(),view)||(next.phase==ConsoleRoom::Finished)!=(view.phase==SalvageDive::Phase::Results))return false;
    }
    const uint8_t oldEpoch=link.epoch;link=next;
    if(!link.host){
      if(oldEpoch!=link.epoch){pending=false;serial=0;}
      if(link.phase==ConsoleRoom::Playing||link.phase==ConsoleRoom::Finished){game=view;revision=BlockBattle::get32(link.snapshot);}
      if(link.local<ConsoleRoom::PLAYERS&&link.seats[link.local].ack==serial)pending=false;
      // Another action / turn invalidates an in-flight input, including a delayed retry.
      if(pending&&(link.local>=ConsoleRoom::PLAYERS||BlockBattle::get32(link.inputs[link.local]+2)!=revision))pending=false;
    }
    return true;
  }
  void update(uint32_t now){
    link.update(now);
    if(!link.host)return;
    if(link.startEvent){link.startEvent=false;game.begin(link.players(),SalvageDive::DEFAULT_TARGET,link.token^now^link.epoch);game.startDive();++revision;}
    if(link.phase==ConsoleRoom::Playing&&!link.stalled(now)){
      for(uint8_t i=1;i<ConsoleRoom::PLAYERS;++i)if(link.seats[i].token){
        const uint8_t *b=link.inputs[i];uint16_t seq=get16(b);
        if(!seq||int16_t(seq-link.seats[i].ack)<=0)continue;
        apply(i,Action(b[6]),b[7],BlockBattle::get32(b+2),now);link.seats[i].ack=seq;
      }
    }
    snapshot();
  }
  void write(uint8_t *data){if(link.host)snapshot();link.write(data);}
};
}
