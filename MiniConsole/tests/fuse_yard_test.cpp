#include "../FuseYard.h"
#include "../ConsoleRoom.h"
#include <cassert>
#include <cstdio>

using namespace FuseYard;
using ConsoleRoom::Room;
static_assert(SnapshotBytes<=ConsoleRoom::DATA_SIZE);

void arena() {
  Yard game;
  Controls input[Seats]{};
  for(uint32_t seed=1;seed<=20;++seed){
    game.start(31,seed);
    for(int i=0;i<Seats;++i){
      assert(game.people[i].tile==Start[i]);
      int exits=0;
      for(uint8_t dir=North;dir<=West;++dir)exits+=game.canMove(game.neighbor(Start[i],dir));
      assert(exits>=2);
    }
  }
  game.start(31,40);
  for(auto &tile:game.tiles)tile=Floor;
  game.people[0].tile=16; game.people[1].tile=18;
  game.tiles[19]=Crate;
  assert(game.place(0)&&game.place(1)&&!game.place(1));
  game.charges[0].fuse=1;
  game.step(input);
  assert(game.people[0].tile==None&&game.people[1].tile==None);
  assert(game.fire[19]&&game.tiles[19]!=Crate&&!game.fire[20]);
  assert(game.chargeAt(16)<0&&game.chargeAt(18)<0);
  game.people[2].tile=60;game.people[2].rails=1;
  assert(game.place(2,East)&&game.people[2].rails==0);
  game.step(input);
  assert(game.chargeAt(61)>=0&&game.chargeAt(60)<0);
  game.tick=76;
  assert(game.warning());
  game.tick=95;
  assert(game.onTrain(63)&&!game.warning());
  game.people[2].tile=63;
  game.step(input);
  assert(game.people[2].tile==None);

  uint8_t wire[SnapshotBytes]{};
  Yard view;
  game.encode(wire);
  assert(view.decode(wire));
  assert(view.tick==game.tick&&view.active==game.active&&view.tiles[19]==game.tiles[19]);
  wire[3]=32;
  assert(!view.decode(wire)&&view.active==31);
  wire[3]=31;
  wire[5]=255;
  assert(!view.decode(wire));

  game.start(7,44);
  uint32_t drops=0;
  for(int n=0;n<4000&&!game.finished;++n){
    input[0]=game.cpu(0); input[1]=game.cpu(1); input[2]=game.cpu(2);
    for(int i=0;i<3;++i)drops+=input[i].drop;
    game.step(input);
  }
  assert(game.finished&&game.round==RoundCount&&drops>20);
  int points=game.people[0].score+game.people[1].score+game.people[2].score;
  assert(points>=1&&points<=RoundCount);
  game.encode(wire);
  assert(view.decode(wire)&&view.finished&&view.round==RoundCount);
}

void roomDelivery(int n) {
  Room host,guests[5];
  Yard board, views[5];
  constexpr uint8_t mac[5][6]={{0x20},{0x21},{0x22},{0x23},{0x24}};
  uint8_t payload[ConsoleRoom::PACKET_SIZE]{};
  uint32_t now=0;
  auto uplink=[&](int i){
    guests[i].write(payload);
    assert(host.receive(mac[i],payload,sizeof(payload),now));
    assert(!host.receive(mac[i],payload,sizeof(payload),now));
  };
  auto broadcast=[&](bool withYard){
    host.write(payload);
    for(int i=1;i<n;++i){
      assert(guests[i].receive(mac[0],payload,sizeof(payload),now));
      assert(!guests[i].receive(mac[0],payload,sizeof(payload),now));
      if(withYard)assert(views[i].decode(guests[i].snapshot)&&views[i].active==host.active());
    }
  };
  host.open(true,77,"Yard",now,"FY01");
  for(int i=1;i<n;++i)guests[i].open(false,77+i,"Guest",now,"FY01");
  broadcast(false);
  for(int i=1;i<n;++i)uplink(i);
  ++now;broadcast(false);
  for(int i=1;i<n;++i){guests[i].action(now);uplink(i);}
  assert(host.players()==n&&host.canStart());
  host.action(now);
  now+=3000;
  for(int i=1;i<n;++i)uplink(i);
  host.update(now);
  assert(host.startEvent&&host.phase==ConsoleRoom::Playing);
  board.start(host.active(),41);
  board.encode(host.snapshot);broadcast(true);
  assert(host.inputs[1][1]==0);
  // First delivery is dropped. The next heartbeat carries the same action counter.
  guests[1].inputs[1][1]=1;guests[1].write(payload);
  now+=90;uplink(1);
  assert(host.inputs[1][1]==1);
  Controls input[Seats]{};
  input[1].drop=true;board.step(input);board.encode(host.snapshot);broadcast(true);
  for(int i=1;i<n;++i)assert(views[i].chargeAt(Start[1])>=0);
  now+=MultiplayerTiming::STALE_MS+100;
  host.update(now);assert(host.stalled(now));
  const auto frozen=board.tick;
  broadcast(true);
  assert(views[1].tick==frozen&&guests[1].stalled(now));
  for(int i=1;i<n;++i)uplink(i);
  host.update(now);assert(!host.stalled(now));
  board.step(input);board.encode(host.snapshot);broadcast(true);
  assert(views[1].tick==frozen+1&&!guests[1].stalled(now));
  host.phase=ConsoleRoom::Finished;broadcast(true);
  host.action(now);broadcast(false);
  assert(host.phase==ConsoleRoom::Lobby&&guests[1].epoch==1);
  for(int i=1;i<n;++i){guests[i].action(now);uplink(i);}
  host.action(now);
  assert(host.phase==ConsoleRoom::Countdown);
}

int main(){
  arena();
  for(int n=2;n<=5;++n)roomDelivery(n);
  puts("Fuse Yard: safe starts, chain reactions, rolling charges, freight, five CPU rounds, snapshots and simulated 2–5 console rooms passed.");
}
