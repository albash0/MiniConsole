#include "../SwitchbackLink.h"
#include <cassert>
#include <cstdio>

using namespace Switchback;

constexpr uint8_t MAC[MaxRacers][6] = {{2,0,0,0,0,40},{2,0,0,0,0,41},
  {2,0,0,0,0,42},{2,0,0,0,0,43},{2,0,0,0,0,44}};
constexpr const char *Names[] = {"Host","Guest A","Guest B","Guest C","Guest D"};

struct Network {
  RaceSession consoles[MaxRacers];
  uint8_t count;
  uint32_t now=100;
  uint32_t step=0;

  explicit Network(uint8_t n):count(n) {
    for(uint8_t i=0;i<n;++i) consoles[i].open(i==0,1000+i,Names[i],now);
  }

  void tick(int missing=-1,bool lossy=false) {
    now+=40;
    ++step;
    auto &host=consoles[0];
    host.update(now);
    uint8_t packet[RacePacketSize];
    host.write(packet);
    for(uint8_t i=1;i<count;++i) {
      if(i==missing) continue;
      auto &guest=consoles[i];
      if(!lossy || (step+3*i)%7!=0) {
        assert(guest.receive(MAC[0],packet,sizeof(packet),now));
        assert(!guest.receive(MAC[0],packet,sizeof(packet),now));
      }
      guest.update(now);
      uint8_t input[RacePacketSize];
      guest.write(input);
      if(guest.room.room && (!lossy || (step+i)%5!=0)) {
        assert(host.receive(MAC[i],input,sizeof(input),now));
        assert(!host.receive(MAC[i],input,sizeof(input),now));
      }
    }
  }

  void ticks(int n,int missing=-1,bool lossy=false) { while(n--)tick(missing,lossy); }
  void start() {
    ticks(4);
    for(uint8_t i=1;i<count;++i) consoles[i].room.action(now);
    ticks(3);
    assert(consoles[0].room.canStart());
    consoles[0].room.action(now);
    ticks(83,-1,true);
    for(uint8_t i=0;i<count;++i) {
      assert(consoles[i].room.phase==ConsoleRoom::Playing);
      assert(consoles[i].race.active==(1<<count)-1);
      assert(consoles[i].room.local==i);
    }
  }
};

static void placeAtLine(Driver &driver) {
  driver.car.car={140,540.2f};
  driver.car.heading=driver.car.travel=0;
  driver.car.speed=80;
  driver.car.checkpoint=3;
}

int main() {
  Race test;
  test.begin(3);
  Input inputs[MaxRacers]{};
  test.players[0].car.car={140,450};
  test.players[1].car.car={140,480};
  for(int i=0;i<2;++i){test.players[i].car.speed=88;inputs[i].gas=true;}
  for(unsigned tick=0;tick<DraftChargeMs/RaceTickMs;++tick)test.step(inputs);
  assert(!test.players[0].drafting && test.players[0].car.charges==1);
  assert(test.players[1].drafting && test.players[1].car.charges==2);
  test.players[1].car.heading=3.14159f;
  assert(!test.inDraft(1));

  for(uint8_t n=2;n<=MaxRacers;++n) {
    Network network(n);
    network.start();
    auto &host=network.consoles[0];
    // A one-frame remote boost survives retransmission and spends just once.
    auto &guest=network.consoles[n-1];
    guest.controls[n-1].boost++;
    for(uint8_t i=0;i<n;++i) network.consoles[i].controls[i].held=4;
    network.ticks(9,-1,true);
    assert(host.race.players[n-1].car.boostMs && host.race.players[n-1].car.charges==0);
    assert(guest.race.players[n-1].car.charges==0);
    auto &fastCar=host.race.players[n-1].car;
    fastCar.speed=BoostTopSpeed;
    fastCar.boostMs=16;
    fastCar.car={140,430};
    fastCar.heading=fastCar.travel=0;
    uint8_t fastPacket[RacePacketSize];
    host.write(fastPacket);
    assert(guest.receive(MAC[0],fastPacket,sizeof(fastPacket),network.now));
    assert(guest.race.players[n-1].car.speed==BoostTopSpeed);
    guest.controls[n-1].held|=8;
    ++guest.controls[n-1].pause;
    network.ticks(9,-1,true);
    assert(host.race.paused && guest.race.paused);
    const auto pausedClock=host.race.clock;
    network.ticks(7);
    assert(host.race.paused && host.race.clock==pausedClock);
    ++guest.controls[n-1].pause;
    guest.controls[n-1].held&=~8;
    network.ticks(9,-1,true);
    assert(!host.race.paused && !guest.race.paused && host.race.clock>pausedClock);
    network.ticks(31,1);
    auto frozen=host.race.clock;
    network.ticks(7,1);
    assert(host.room.stalled(network.now) && frozen==host.race.clock);
    network.ticks(4);
    assert(!host.room.stalled(network.now) && host.race.clock>frozen);

    for(uint8_t i=0;i<n;++i) {
      Driver &driver=host.race.players[i];
      const uint8_t charge=driver.car.charges;
      placeAtLine(driver);
      network.ticks(2);
      assert(driver.car.laps==1 && driver.car.checkpoint==0 && !driver.car.finished);
      assert(driver.car.charges==charge);
    }
    for(int i=n-1;i>=0;--i) {
      placeAtLine(host.race.players[i]);
      network.ticks(3,-1,true);
      const auto &driver=host.race.players[i];
      assert(driver.car.laps==2 && driver.place==n-i && driver.finishMs);
    }
    network.ticks(6);
    assert(host.room.phase==ConsoleRoom::Finished && host.race.finishCount==n);
    for(uint8_t i=1;i<n;++i) {
      auto &peer=network.consoles[i];
      assert(peer.room.phase==ConsoleRoom::Finished && peer.race.finishCount==n);
      for(uint8_t j=0;j<n;++j) {
        assert(peer.race.players[j].place==host.race.players[j].place);
        assert(peer.race.players[j].finishMs==host.race.players[j].finishMs);
      }
    }
    // Save a pre-rematch input to verify delayed boosts cannot cross epochs.
    uint8_t oldPacket[RacePacketSize];
    guest.write(oldPacket);
    auto oldEpoch=host.room.epoch;
    assert(host.rematch(network.now));
    assert(host.room.phase==ConsoleRoom::Countdown && host.room.epoch!=oldEpoch);
    host.receive(MAC[n-1],oldPacket,sizeof(oldPacket),network.now);
    network.ticks(85,-1,true);
    for(uint8_t i=0;i<n;++i) {
      auto &peer=network.consoles[i];
      assert(peer.room.phase==ConsoleRoom::Playing && peer.room.epoch==host.room.epoch);
      assert(peer.race.players[i].car.laps==0 && peer.race.players[i].car.charges==1);
      assert(peer.controls[i].boost==0);
    }
  }

  Race timeout;
  timeout.begin(3);
  timeout.clock=RaceLimitMs-RaceTickMs;
  timeout.step(inputs);
  assert(timeout.done && timeout.finishCount==0);
  std::puts("Switchback wireless: drafting, 2–5 seats, boost replay rejection, two laps, finish order, reconnect, timeout and one-press rematch passed.");
}
