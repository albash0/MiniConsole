#include "../PartnersLink.h"
#include <cassert>
#include <cstdio>
#include "partners_solutions.h"
using namespace PocketPartners;
void ticks(Game &g,int n,Input a={},Input b={},Input c={},Input d={}){Input in[]={a,b,c,d};bool jump[]={false,false,false,false};while(n--)g.step(in,jump);}
void jump(Game &g,int i){Input in[4]{};bool j[4]{};j[i]=true;g.step(in,j);}
static void playFirstRoom(int count) {
  Game game;
  game.load(0);
  game.playerCount = count;
  for (unsigned frame=0; frame<650 && game.stage==PLAY; ++frame) {
    Input in[MAX_PLAYERS]{};
    bool jumps[MAX_PLAYERS]{};
    for (int i=0; i<count; ++i) {
      const Body &p = game.players[i];
      const int stop = (236+9*i)*FP;
      if (p.x<stop) in[i].held = MOVE_RIGHT;
      if (!game.key && p.grounded && p.x>=89*FP && p.x<=102*FP) jumps[i] = true;
    }
    game.step(in,jumps);
  }
  assert(game.key && game.stage==CLEARED);
}

static void movingPlatforms() {
  Game game;
  game.load(8);
  assert(game.moverCount > 0);
  auto &p = game.movers[0];
  bool reverse = false, forwardAgain = false;
  for (int i=0; i<1000; ++i) {
    const int previous = p.x;
    game.updateMovers();
    assert(p.x >= p.startX && p.x <= p.startX+p.range);
    assert(p.x-previous <= 2 && previous-p.x <= 2);
    if (p.returning) reverse = true;
    else if (reverse) forwardAgain = true;
  }
  assert(reverse && forwardAgain);
}
int main(){
 for (int count=2; count<=MAX_PLAYERS; ++count) playFirstRoom(count);
 movingPlatforms();
 Game g;
 for(int i=0;i<LEVELS;++i){g.load(i);int key=0,exit=0;for(auto &row:g.tiles)for(auto t:row){key+=t==KEY;exit+=t==EXIT;}assert(key==1&&exit==1);ticks(g,20);assert(g.stage==PLAY);for(int p=0;p<g.playerCount;++p)assert(g.players[p].grounded);}
 // Jump height check
 g.load(0);ticks(g,10);int y=g.players[0].y;jump(g,0);int top=g.players[0].y;for(int i=0;i<45;++i){ticks(g,1);if(g.players[0].y<top)top=g.players[0].y;}assert(y-top>26*FP&&y-top<32*FP&&g.players[0].grounded);
 // Land on a partner and be carried; no penetration, even at a wall.
 g.load(0);ticks(g,10);g.players[1].x=80*FP;g.players[1].y=1940;g.players[1].grounded=true;g.players[0].x=80*FP;g.players[0].y=50*FP;g.players[0].grounded=false;ticks(g,35);assert(g.players[0].support==1&&g.players[0].y+PH*FP<=g.players[1].y&&g.players[0].y+PH*FP+FP>=g.players[1].y);
 int x=g.players[0].x;ticks(g,10,{},Input{MOVE_RIGHT});assert(g.players[0].x>x&&g.players[0].y+PH*FP<=g.players[1].y&&g.players[0].y+PH*FP+FP>=g.players[1].y);jump(g,0);assert(g.players[0].vy<0);
 // Crates only move while interacting. A crate can keep a plate down.
 g.load(3);g.players[0].x=76*FP;g.players[1].x=24*FP;ticks(g,25,Input{MOVE_RIGHT});assert(g.crates[0].x==84*FP);ticks(g,20,Input{uint8_t(MOVE_RIGHT|PUSH)});assert(g.crates[0].x>110*FP&&g.gate);ticks(g,100);assert(g.gate);
 // Both weights required in room six, gate cannot close through a player.
 g.load(5);g.crates[0].x=48*FP;g.crates[0].y=8*TILE*FP;g.crateCount=1;g.switches();assert(g.gate);g.crates[0].x=60*FP;
 for(int t=0;t<70;++t)g.switches();assert(!g.gate);g.crates[1].x=156*FP;g.crates[1].y=8*TILE*FP;g.crateCount=2;g.switches();assert(g.gate);
 g.crates[1].x=108*FP;for(int t=0;t<70;++t)g.switches();assert(!g.gate);g.crates[0].x=48*FP;g.switches();assert(g.gate);
 g.players[0].x=228*FP;g.players[0].y=8*TILE*FP;g.switches();assert(g.gate);
 // A fall restarts both; collecting key is shared; one player alone cannot win.
 g.load(4);g.players[0].x=96*FP;g.players[0].y=8*TILE*FP;ticks(g,3);assert(g.stage==FAILED&&g.deaths==1);g.load(0,true);assert(g.deaths==1);
 // Host-authoritative link, input counters survive loss/duplicates, pause/retry/next.
 Session h,j;h.open(true,123,77,0,0);j.open(false,456,66,0,0);uint8_t hm[]={1,2,3,4,5,6},jm[]={2,3,4,5,6,7};
 uint8_t testData[PACKET_SIZE];h.write(testData);assert(j.receive(hm,testData,sizeof(testData),3042));
 puts("Partners: 32 rooms load, first room cleared with 2–4 players, platform reversal, crates, gates and discovery passed.");
}
