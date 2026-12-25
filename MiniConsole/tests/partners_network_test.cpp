#include "../PartnersLink.h"
#include <cassert>
#include <cstdio>
using namespace PocketPartners;
constexpr uint8_t mac[4][6]={{2,0,0,0,0,1},{2,0,0,0,0,2},{2,0,0,0,0,3},{2,0,0,0,0,4}};
int main(){
 for(int n=2;n<=4;++n){
  for(int level=0;level<LEVELS;++level){
   Game g,v;g.load(level);g.playerCount=n;g.players[0].vx=32;g.players[0].vy=-69;
   uint8_t guarded[ConsoleRoom::DATA_SIZE+2];guarded[0]=0xA5;guarded[sizeof(guarded)-1]=0x5A;
   encodeWorld(g,true,guarded+1);assert(guarded[0]==0xA5&&guarded[sizeof(guarded)-1]==0x5A);
   assert(decodeWorld(guarded+1,v));assert(v.playerCount==n&&v.crateCount==g.crateCount&&v.moverCount==g.moverCount&&v.fanCount==g.fanCount);
   assert(v.players[0].vx==32&&v.players[0].vy==-69);assert(!memcmp(v.tiles,g.tiles,sizeof(g.tiles)));
   guarded[1]=255;assert(!decodeWorld(guarded+1,v));
  }
  Session host,guests[3];host.playerCount=n;host.open(true,123,77,0,0,"Host");for(int i=0;i<n-1;++i)guests[i].open(false,200+i,66,0,0,"Guest");uint32_t now=0;
  auto tick=[&](int missing=-1){now+=40;uint8_t b[PACKET_SIZE];host.write(b);for(int i=0;i<n-1;++i){if(i==missing)continue;assert(guests[i].receive(mac[0],b,sizeof(b),now));guests[i].update(now);guests[i].write(b);bool accepted=host.receive(mac[i+1],b,sizeof(b),now);assert(accepted);assert(!host.receive(mac[i+1],b,sizeof(b),now));host.write(b);}host.update(now);};
  for(int i=0;i<4;++i)tick();assert(host.link.players()==n);for(int i=0;i<n-1;++i)guests[i].link.action(now);for(int i=0;i<4;++i)tick();assert(host.link.canStart());host.link.action(now);for(int i=0;i<80;++i)tick();assert(host.started&&host.game.playerCount==n);
  for(int i=0;i<n-1;++i)assert(guests[i].started&&guests[i].game.playerCount==n);
  host.inputs[0].held=MOVE_RIGHT;int x=host.game.players[0].x;for(int i=0;i<4;++i)tick();assert(host.game.players[0].x>x);host.inputs[0].held=0;
  for(int i=0;i<n-1;++i){++guests[i].inputs[i+1].jump;for(int k=0;k<3;++k)tick();assert(host.consumed[i+1].jump==1);}
  ++guests[n-2].inputs[n-1].pause;for(int i=0;i<4;++i)tick();assert(host.paused());auto t=host.game.ticks;for(int i=0;i<4;++i)tick();assert(host.game.ticks==t);
  ++guests[n-2].inputs[n-1].retry;for(int i=0;i<4;++i)tick();assert(!host.paused()&&host.game.playerCount==n);
  for(int i=0;i<35;++i)tick(0);assert(host.stalled(now));t=host.game.ticks;for(int i=0;i<10;++i)tick(0);assert(host.game.ticks==t);for(int i=0;i<5;++i)tick();assert(!host.stalled(now));
  host.game.stage=CLEARED;++host.inputs[0].jump;for(int i=0;i<4;++i)tick();assert(host.game.level==1&&host.game.playerCount==n);
  ++host.inputs[0].pause;for(int i=0;i<3;++i)tick();assert(host.paused());++host.inputs[0].quit;for(int i=0;i<3;++i)tick();assert(host.game.stage==CLOSED);
 }
 puts("Partners expansion: 32 rooms, snapshot bounds/round trips, 2-4 consoles, all input slots, host movement, pause/retry/next/quit, duplicates and recovery passed.");
}
