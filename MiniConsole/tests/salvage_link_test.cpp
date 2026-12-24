#include "../SalvageLink.h"
#include <cassert>
#include <cstdio>
using SalvageDive::Phase;
using SalvageLink::Session;
constexpr uint8_t macs[6][6]={{2,0,0,0,0,1},{2,0,0,0,0,2},{2,0,0,0,0,3},{2,0,0,0,0,4},{2,0,0,0,0,5},{2,0,0,0,0,6}};
struct Network {
  Session host,guests[4];uint32_t now=0,rng=123;int count;bool losses=false;
  Network(int n):count(n){host.open(true,101,"Host",now);for(int i=0;i<4;++i)guests[i].open(false,200+i,"Guest",now);}
  bool drop(){return losses&&PartyGames::randomStep(rng)%3==0;}
  void tick(int missing=-1){
    now+=50;uint8_t data[ConsoleRoom::PACKET_SIZE];host.write(data);
    for(int i=0;i<count-1;++i){
      if(i==missing)continue;
      if(!drop()){bool accepted=guests[i].receive(macs[0],data,sizeof(data),now);if(accepted)assert(!guests[i].receive(macs[0],data,sizeof(data),now));}
      guests[i].update(now);
      if(!guests[i].link.room)continue;
      uint8_t input[ConsoleRoom::PACKET_SIZE];guests[i].write(input);
      if(!drop()){bool accepted=host.receive(macs[i+1],input,sizeof(input),now);if(accepted)assert(!host.receive(macs[i+1],input,sizeof(input),now));}
    }
    host.update(now);
  }
  void advance(int n,int missing=-1){while(n--)tick(missing);}
  void start(){advance(5);for(int i=0;i<count-1;++i)guests[i].link.action(now);advance(5);assert(host.link.canStart());host.link.action(now);advance(65);assert(host.link.phase==ConsoleRoom::Playing);advance(5);}
  Session &turn(){return host.game.player?guests[host.game.player-1]:host;}
  void act(SalvageLink::Action action,uint8_t tag=0){assert(turn().request(action,tag,now));advance(12);}
};
int main(){
  for(int count=2;count<=5;++count){
    Network n(count);n.start();assert(n.host.link.players()==count);
    assert(!n.guests[0].request(SalvageLink::Hit,0,n.now));
    n.host.game.deck[n.host.game.used]=3;n.act(SalvageLink::Hit);assert(n.host.game.pot==3);
    n.act(SalvageLink::Stay);n.act(SalvageLink::Next);assert(n.host.game.player==1);
    n.host.game.deck[n.host.game.used]=4;
    Session &g=n.guests[0];assert(g.request(SalvageLink::Hit,0,n.now));
    uint8_t retry[ConsoleRoom::PACKET_SIZE];g.write(retry);
    assert(n.host.receive(macs[1],retry,sizeof(retry),n.now));n.host.update(n.now);
    const uint8_t used=n.host.game.used;assert(n.host.game.pot==4);
    // A fresh radio sequence still cannot repeat the same draw command.
    g.write(retry);assert(n.host.receive(macs[1],retry,sizeof(retry),n.now));n.host.update(n.now);assert(n.host.game.used==used);
    n.advance(4);assert(!g.pending&&g.game.pot==4);
    n.advance(25,0);assert(n.host.link.stalled(n.now));
    assert(!n.host.request(SalvageLink::Hit,0,n.now));
    n.advance(5);assert(!n.host.link.stalled(n.now));
    // CRC rejects every single-byte corruption without changing room/game.
    n.host.write(retry);
    for(int i=0;i<ConsoleRoom::PACKET_SIZE;++i){retry[i]^=1;assert(!g.receive(macs[0],retry,sizeof(retry),n.now));retry[i]^=1;}
    assert(!g.receive(macs[5],retry,sizeof(retry),n.now));assert(g.receive(macs[0],retry,sizeof(retry),n.now));
    n.losses=true;
    for(int turns=0;n.host.link.phase==ConsoleRoom::Playing&&turns<2000;++turns){
      n.advance(8);
      if(n.host.link.stalled(n.now)||n.turn().link.stalled(n.now))continue;
      switch(n.host.game.phase){
        case Phase::Playing:n.act(n.host.game.unique()>=3?SalvageLink::Stay:SalvageLink::Hit);break;
        case Phase::Release:n.act(SalvageLink::Release,0);break;
        default:n.act(SalvageLink::Next);break;
      }
    }
    n.losses=false;n.advance(10);assert(n.host.link.phase==ConsoleRoom::Finished);
    for(int i=0;i<count-1;++i){auto &p=n.guests[i];assert(p.link.phase==ConsoleRoom::Finished);for(int j=0;j<count;++j)assert(p.game.scores[j]==n.host.game.scores[j]);}
    n.host.link.action(n.now);n.advance(5);assert(n.host.link.phase==ConsoleRoom::Lobby);
    for(int i=0;i<count-1;++i){assert(!n.guests[i].link.localReady);n.guests[i].link.action(n.now);}
    n.advance(5);n.host.link.action(n.now);n.advance(70);assert(n.host.link.phase==ConsoleRoom::Playing);
    n.guests[0].link.leaving=true;n.advance(3);assert(n.host.link.phase==ConsoleRoom::Closed);
  }
  Network timeout(2);timeout.start();timeout.advance(305,0);assert(timeout.host.link.phase==ConsoleRoom::Closed);
  Network full(5);full.advance(5);Session sixth;sixth.open(false,999,"Sixth",full.now);uint8_t data[ConsoleRoom::PACKET_SIZE];full.host.write(data);assert(!sixth.receive(macs[0],data,sizeof(data),full.now));
  puts("Card wireless: 2-5 seats, ready/start, host-only turns, reliable draws, CRC, replay/MAC checks, 33% packet loss, full matches, recovery, rematch, timeout and exit passed.");
}
