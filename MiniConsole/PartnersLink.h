#pragma once
#include "PartnersGame.h"
#include "ConsoleRoom.h"
namespace PocketPartners {
constexpr uint8_t PACKET_SIZE=ConsoleRoom::PACKET_SIZE;
constexpr int SNAPSHOT_SIZE=119;
static_assert(ConsoleRoom::DATA_SIZE>=SNAPSHOT_SIZE,"Four-player world fits the room payload");
inline void put16(uint8_t *b,int16_t v){b[0]=v;b[1]=uint16_t(v)>>8;}
inline int16_t get16(const uint8_t *b){return int16_t(uint16_t(b[0])|uint16_t(b[1])<<8);}
inline void encodeWorld(const Game &g,bool paused,uint8_t *b){
 memset(b,0,ConsoleRoom::DATA_SIZE);
 b[0]=g.level;b[1]=g.stage;b[2]=g.playerCount;b[3]=(g.key?1:0)|(g.gate?2:0)|(paused?4:0);b[4]=g.crateCount;
 put16(b+5,g.deaths);put16(b+7,g.gateGrace);BlockBattle::put32(b+9,g.ticks);
 for(int i=0;i<4;++i){b[13]|=(g.ckeys[i]&1)<<i;const Body &p=g.players[i];int o=14+i*8;put16(b+o,p.x);put16(b+o+2,p.y);b[o+4]=uint8_t(p.vx+128);b[o+5]=uint8_t(p.vy+128);b[o+6]=uint8_t(p.grabTarget);b[o+7]=(p.grounded?1:0)|(p.faceDir?2:0);put16(b+46+i*4,g.crates[i].x);put16(b+48+i*4,g.crates[i].y);}
 for(int m=0;m<g.moverCount;++m){put16(b+62+m*3,g.movers[m].traveled);b[64+m*3]=(g.movers[m].dx<0?1:0)|(g.movers[m].dy<0?2:0);}
 // Preserve removed colored keys and broken blocks after reloading the base map.
 for(int y=0;y<H;++y)for(int x=0;x<W;++x)if(g.tiles[y][x]==AIR){int i=y*W+x;b[74+i/8]|=1<<(i%8);}
}
inline bool decodeWorld(const uint8_t *b,Game &g){
 if(b[0]>=LEVELS||b[1]>CLOSED||b[2]<2||b[2]>MAX_PLAYERS||b[3]>7||b[4]>MAX_CRATES||b[13]>15||get16(b+7)<0||get16(b+7)>45)return false;
 Game v;v.load(b[0]);if(b[4]!=v.crateCount)return false;
 v.stage=Stage(b[1]);v.playerCount=b[2];v.key=b[3]&1;v.gate=b[3]&2;v.deaths=uint16_t(get16(b+5));v.gateGrace=get16(b+7);v.ticks=BlockBattle::get32(b+9);
 for(int i=0;i<4;++i){v.ckeys[i]=(b[13]>>i)&1;Body &p=v.players[i];int o=14+i*8;
 p.x=get16(b+o);p.y=get16(b+o+2);p.vx=int(b[o+4])-128;p.vy=int(b[o+5])-128;p.grabTarget=b[o+6]==255?-1:int8_t(b[o+6]);
 if(p.x<0||p.x>W*TILE*FP||p.y<0||p.y>(H*TILE+16)*FP||p.vx<-100||p.vx>100||p.vy<-100||p.vy>100||b[o+7]>3||p.grabTarget < -1||p.grabTarget>=v.playerCount)return false;
 p.grounded=b[o+7]&1;p.faceDir=(b[o+7]>>1)&1;
 if(p.grabTarget>=0){if(p.grabTarget==i||v.players[p.grabTarget].grabbedBy>=0)return false;v.players[p.grabTarget].grabbedBy=i;}
 v.crates[i].x=get16(b+46+i*4);v.crates[i].y=get16(b+48+i*4);
 if(i<v.crateCount&&(v.crates[i].x<0||v.crates[i].x>W*TILE*FP||v.crates[i].y<0||v.crates[i].y>(H*TILE+16)*FP))return false;
 }
 for(int m=0;m<v.moverCount;++m){auto &p=v.movers[m];p.traveled=get16(b+62+m*3);uint8_t dir=b[64+m*3];if(dir>3||p.traveled<0||p.traveled>p.range)return false;if(dir&1)p.dx=-p.dx;if(dir&2)p.dy=-p.dy;p.x=p.startX+p.dx*p.traveled;p.y=p.startY+p.dy*p.traveled;}
 for(int y=0;y<H;++y)for(int x=0;x<W;++x){int i=y*W+x;if(b[74+i/8]&(1<<(i%8))){if(v.tiles[y][x]!=AIR&&v.tiles[y][x]!=BREAKABLE&&!(v.tiles[y][x]>=CKEY1&&v.tiles[y][x]<=CKEY4))return false;v.tiles[y][x]=AIR;}}
 g=v;return true;
}
struct Session {
  ConsoleRoom::Room link;
  ::PocketPartners::Game game, previous;
  ::PocketPartners::Input inputs[::PocketPartners::MAX_PLAYERS], consumed[::PocketPartners::MAX_PLAYERS];
  uint8_t playerCount = 2;
  uint32_t frameAt = 0, interpolationAt = 0;
  bool started = false, pauseState = false;

  void open(bool host, uint32_t nonce, uint32_t seed, uint32_t now, uint8_t level, const char *name = "Console") {
    const uint8_t requested=playerCount;
    *this = Session{};playerCount=requested>=2&&requested<=MAX_PLAYERS?requested:2;
    link.open(host, nonce, name, now, "PP04", host?playerCount:MAX_PLAYERS);
    link.minimum=host?playerCount:2;
    game.load(level);
    game.playerCount = playerCount;
    previous = game;
    frameAt = interpolationAt = now;
  }
  int local() const { return link.local; }
  bool paired() const { return link.players() >= 2 && link.local < ::PocketPartners::MAX_PLAYERS; }
  bool receive(const uint8_t *mac, const uint8_t *data, uint8_t size, uint32_t now) {
    ConsoleRoom::Room next = link;
    if (!next.receive(mac, data, size, now)) return false;
    ::PocketPartners::Game view;
    if (!link.host && (next.phase == ConsoleRoom::Playing || next.phase == ConsoleRoom::Finished)) {
      if (!decodeWorld(next.snapshot, view)) return false;
    }
    if(link.host)for(int i=1;i<MAX_PLAYERS;++i)if(next.inputs[i][0]>15)return false;
    if(!link.host&&(next.phase==ConsoleRoom::Playing||next.phase==ConsoleRoom::Finished)&&view.playerCount!=next.players())return false;
    link=next;
    if(link.host){
      for(int i=1;i<MAX_PLAYERS;++i){const uint8_t *b=link.inputs[i];inputs[i]={b[0],b[1],b[2],b[3],b[4]};}
    } else if (link.phase == ConsoleRoom::Playing || link.phase == ConsoleRoom::Finished) {
      bool discontinuity = game.level != view.level || game.deaths != view.deaths || game.stage != view.stage || !started;
      if (discontinuity || game.ticks != view.ticks) {
        previous = discontinuity ? view : game;
        interpolationAt = now;
      }
      game = view;playerCount=game.playerCount;
      pauseState = link.snapshot[3] & 4;
      started = true;
    }
    return true;
  }
  bool disconnected(uint32_t) const { return link.phase == ConsoleRoom::Closed; }
  bool stalled(uint32_t now) const { return link.stalled(now); }
  bool paused() const { return pauseState; }
  void write(uint8_t *data) {
    if (link.host) {
      encodeWorld(game, pauseState, link.snapshot);
    } else if (link.local < ::PocketPartners::MAX_PLAYERS) {
      uint8_t *b = link.inputs[link.local];
      const ::PocketPartners::Input &i = inputs[local()];
      b[0] = i.held;
      b[1] = i.jump;
      b[2] = i.pause;
      b[3] = i.retry;
      b[4] = i.quit;
    }
    link.write(data);
  }
  void update(uint32_t now) {
    link.update(now);
    if (link.startEvent) {
      link.startEvent = false;
      playerCount=link.players();game.playerCount=playerCount;
      started = true;
      frameAt = interpolationAt = now;
      for (int i = 0; i < ::PocketPartners::MAX_PLAYERS; ++i) consumed[i] = inputs[i];
      previous = game;
    }
    if (!started || !link.host || link.phase != ConsoleRoom::Playing) return;
    if (stalled(now)) { frameAt = now; return; }
    if (now - frameAt < 33) return;
    if (now - frameAt > 100) frameAt = now - 33;
    frameAt += 33;
    interpolationAt = frameAt;
    previous = game;

    bool jumps[MAX_PLAYERS]{},pauseRequest=false,retryRequest=false,quitRequest=false;
    for(int i=0;i<game.playerCount;++i){jumps[i]=inputs[i].jump!=consumed[i].jump;pauseRequest|=inputs[i].pause!=consumed[i].pause;retryRequest|=inputs[i].retry!=consumed[i].retry;quitRequest|=inputs[i].quit!=consumed[i].quit;consumed[i]=inputs[i];}
    auto reload=[&](uint8_t level){game.load(level,true);game.playerCount=playerCount;previous=game;};
    if(quitRequest){game.stage=CLOSED;return;}
    if(pauseRequest){pauseState=!pauseState;return;}
    bool jump=false;for(int i=0;i<game.playerCount;++i)jump|=jumps[i];
    if(pauseState){if(jump)pauseState=false;else if(retryRequest){reload(game.level);pauseState=false;}return;}
    if(game.stage==FAILED&&jump){reload(game.level);return;}
    if((game.stage==CLEARED||game.stage==COMPLETE)&&jump){reload(game.stage==COMPLETE?0:game.level+1);return;}
    Input movement[MAX_PLAYERS]={inputs[0],inputs[1],inputs[2],inputs[3]};
    // The host has no remote heartbeat; never time out its own movement.
    for(int i=1;i<game.playerCount;++i)if(now-link.seats[i].heard>=MultiplayerTiming::INPUT_STALE_MS)movement[i].held=0;
    game.step(movement,jumps);
  }
};
} // namespace PocketPartners
