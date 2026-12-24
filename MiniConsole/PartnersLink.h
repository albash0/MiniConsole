#pragma once
#include "PartnersGame.h"
#include "ConsoleRoom.h"
namespace PocketPartners {
constexpr uint8_t PACKET_SIZE=ConsoleRoom::PACKET_SIZE;
static_assert(ConsoleRoom::DATA_SIZE>=45,"Partners snapshots fit the room payload");
inline void put16(uint8_t *b,int16_t v){b[0]=v;b[1]=uint16_t(v)>>8;}
inline int16_t get16(const uint8_t *b){return int16_t(uint16_t(b[0])|uint16_t(b[1])<<8);}
inline void encodeWorld(const Game &g,bool paused,uint8_t *b){
  memset(b,0,ConsoleRoom::DATA_SIZE);b[0]=g.level;b[1]=g.stage;b[2]=(g.key?1:0)|(g.gate?2:0)|(paused?4:0);b[3]=g.crateCount;
  put16(b+4,g.deaths);put16(b+6,g.gateGrace);BlockBattle::put32(b+8,g.ticks);
  for(int i=0;i<4;++i){const Body &v=i<2?g.players[i]:g.crates[i-2];int o=12+i*8;put16(b+o,v.x);put16(b+o+2,v.y);put16(b+o+4,v.vx);put16(b+o+6,v.vy);}
  b[44]=(g.players[0].grounded?1:0)|(g.players[1].grounded?2:0);
}
inline bool decodeWorld(const uint8_t *b,Game &g){
  if(b[0]>=LEVELS||b[1]>CLOSED||b[2]>7||b[3]>2||b[44]>3||get16(b+6)<0||get16(b+6)>45)return false;
  g.load(b[0]);if(g.crateCount!=b[3])return false;
  g.stage=Stage(b[1]);g.key=b[2]&1;g.gate=b[2]&2;g.deaths=uint16_t(get16(b+4));g.gateGrace=get16(b+6);g.ticks=BlockBattle::get32(b+8);
  for(int i=0;i<4;++i){Body &v=i<2?g.players[i]:g.crates[i-2];int o=12+i*8;v.x=get16(b+o);v.y=get16(b+o+2);v.vx=get16(b+o+4);v.vy=get16(b+o+6);if(v.x<0||v.x>240*FP||v.y<0||v.y>160*FP||v.vx<-100||v.vx>100||v.vy<-100||v.vy>100)return false;}
  g.players[0].grounded=b[44]&1;g.players[1].grounded=b[44]&2;return true;
}
struct Session {
  ConsoleRoom::Room link;
  Game game,previous;Input inputs[2],consumed[2];
  uint32_t frameAt=0,interpolationAt=0;bool started=false,pauseState=false;
  void open(bool host,uint32_t nonce,uint32_t seed,uint32_t now,uint8_t level,const char *name="Console"){
    *this=Session{};link.open(host,nonce,name,now,"PP02",2);game.load(level);previous=game;frameAt=interpolationAt=now;
  }
  int local()const{return link.host?0:1;}
  bool paired()const{return link.players()==2&&link.local<2;}
  bool receive(const uint8_t *mac,const uint8_t *data,uint8_t size,uint32_t now){
    ConsoleRoom::Room next=link;if(!next.receive(mac,data,size,now))return false;
    Game view;
    if(!link.host&&(next.phase==ConsoleRoom::Playing||next.phase==ConsoleRoom::Finished)){
      if(!decodeWorld(next.snapshot,view))return false;
    }
    if(link.host&&next.inputs[1][0]>7)return false;
    link=next;
    if(link.host){const uint8_t *b=link.inputs[1];inputs[1]={b[0],b[1],b[2],b[3],b[4]};}
    else if(link.phase==ConsoleRoom::Playing||link.phase==ConsoleRoom::Finished){
      bool discontinuity=game.level!=view.level||game.deaths!=view.deaths||game.stage!=view.stage||!started;
      if(discontinuity||game.ticks!=view.ticks){previous=discontinuity?view:game;interpolationAt=now;}
      game=view;pauseState=link.snapshot[2]&4;started=true;
    }
    return true;
  }
  bool disconnected(uint32_t)const{return link.phase==ConsoleRoom::Closed;}
  bool stalled(uint32_t now)const{return link.stalled(now);}
  bool paused()const{return pauseState;}
  void write(uint8_t *data){
    if(link.host)encodeWorld(game,pauseState,link.snapshot);
    else if(link.local<2){uint8_t *b=link.inputs[link.local];const Input &i=inputs[local()];b[0]=i.held;b[1]=i.jump;b[2]=i.pause;b[3]=i.retry;b[4]=i.quit;}
    link.write(data);
  }
  void update(uint32_t now){
    link.update(now);
    if(link.startEvent){link.startEvent=false;started=true;frameAt=interpolationAt=now;consumed[0]=inputs[0];consumed[1]=inputs[1];previous=game;}
    if(!started||!link.host||link.phase!=ConsoleRoom::Playing)return;
    if(stalled(now)){frameAt=now;return;}
    if(now-frameAt<33)return;if(now-frameAt>100)frameAt=now-33;frameAt+=33;interpolationAt=frameAt;previous=game;
    bool jumps[2]{},pauseRequest=false,retryRequest=false,quitRequest=false;
    for(int i=0;i<2;++i){jumps[i]=inputs[i].jump!=consumed[i].jump;pauseRequest|=inputs[i].pause!=consumed[i].pause;retryRequest|=inputs[i].retry!=consumed[i].retry;quitRequest|=inputs[i].quit!=consumed[i].quit;consumed[i]=inputs[i];}
    if(quitRequest){game.stage=CLOSED;return;}
    if(pauseRequest){pauseState=!pauseState;return;}
    if(pauseState){if(jumps[0]||jumps[1])pauseState=false;else if(retryRequest){game.load(game.level,true);previous=game;pauseState=false;}return;}
    if(game.stage==FAILED&&(jumps[0]||jumps[1])){game.load(game.level,true);previous=game;return;}
    if((game.stage==CLEARED||game.stage==COMPLETE)&&(jumps[0]||jumps[1])){game.load(game.stage==COMPLETE?0:game.level+1,true);previous=game;return;}
    Input movement[2]={inputs[0],inputs[1]};
    if(now-link.seats[1].heard>=MultiplayerTiming::INPUT_STALE_MS)movement[1].held=0;
    game.step(movement,jumps);
  }
};
}
