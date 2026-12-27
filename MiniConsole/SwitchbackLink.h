#pragma once

#include "SwitchbackSprint.h"
#include "ConsoleRoom.h"

namespace Switchback {

constexpr uint32_t RaceTickMs = 16;
constexpr uint32_t DraftChargeMs = 960;
constexpr uint32_t RaceLimitMs = 150000;
constexpr uint32_t FinishGraceMs = 30000;
constexpr uint8_t RaceLaps = 2;
constexpr uint8_t MaxRacers = ConsoleRoom::PLAYERS;
constexpr uint8_t RacePacketSize = ConsoleRoom::PACKET_SIZE;
constexpr uint8_t DriverBytes = 19;
constexpr uint8_t CourseByte = 5 + MaxRacers * DriverBytes;
constexpr uint8_t CarBytes = CourseByte + 1;
constexpr uint8_t CarProtocolByte = CarBytes + MaxRacers;
constexpr uint8_t CarProtocol = 1;
constexpr uint8_t ShoulderByte = CarProtocolByte + 1;
constexpr uint8_t ShoulderInput = 4;
constexpr uint8_t OffRoadBit = 0x80;
static_assert(ShoulderByte < ConsoleRoom::DATA_SIZE, "Race snapshot and options fit ESP-NOW");
constexpr char RailSignature[] = "SR06";
constexpr char CourseSignature[] = "SR07";

constexpr bool carsFitSnapshot() {
  for (const auto &spec : Cars) if (spec.boostSpeed > BoostTopSpeed) return false;
  return CarCount <= OffRoadBit;
}
static_assert(carsFitSnapshot(), "Every car and speed fits the snapshot");

struct Driver {
  Trial car;
  uint32_t finishMs = 0;
  uint16_t draftMs = 0;
  uint8_t place = 0;
  bool drafting = false;
};

struct Race {
  Driver players[MaxRacers];
  uint32_t clock = 0, firstFinish = 0;
  uint8_t active = 0, finishCount = 0;
  bool done = false, paused = false, wideShoulder = true;
  CourseId courseId = CourseId::RailYard;

  void begin(uint8_t seats, CourseId id = CourseId::RailYard, const CarId *grid = nullptr,
             bool wide = true) {
    *this = Race{};
    courseId = id;
    wideShoulder = wide;
    const Point across = side(course(id).start.direction);
    active = seats;
    // Stagger laterally on one line so every racer starts the same distance back.
    int count = 0;
    for (uint8_t i = 0; i < MaxRacers; ++i) if (seats & (1 << i)) ++count;
    int column = 0;
    for (uint8_t i = 0; i < MaxRacers; ++i) {
      if (!(seats & (1 << i))) continue;
      Trial &car = players[i].car;
      car.reset(id, grid ? grid[i] : CarId::Classic);
      car.wideShoulder = wide;
      car.car = car.car + across * ((column++ - (count - 1) * 0.5f) * 8);
      car.started = true;
      car.goal = RaceLaps;
    }
  }

  bool inDraft(uint8_t follower) const {
    const Trial &car = players[follower].car;
    if (car.speed < 42 || car.finished || car.bumpMs || car.boostMs || car.drifting || car.offRoad) return false;
    const Point heading = forward(car.heading);
    for (uint8_t i = 0; i < MaxRacers; ++i) {
      if (i == follower || !(active & (1 << i))) continue;
      const Trial &leader = players[i].car;
      if (leader.finished || leader.offRoad || leader.speed < 42 || dot(heading, forward(leader.heading)) < 0.91f) continue;
      const Point gap = leader.car - car.car;
      const float ahead = dot(gap, heading);
      if (ahead >= 12 && ahead <= 64 && std::fabs(dot(gap, side(heading))) <= 9) return true;
    }
    return false;
  }

  void step(const Input (&inputs)[MaxRacers]) {
    if (done || paused) return;
    clock += RaceTickMs;
    for (uint8_t i = 0; i < MaxRacers; ++i) {
      if (!(active & (1 << i))) continue;
      Driver &driver = players[i];
      driver.drafting = inDraft(i);
      if (driver.car.finished || driver.car.charges == 3) driver.draftMs = 0;
      else if (driver.drafting) {
        driver.draftMs += RaceTickMs;
        if (driver.draftMs >= DraftChargeMs) {
          ++driver.car.charges;
          driver.draftMs = 0;
        }
      } else if (driver.draftMs) {
        driver.draftMs = driver.draftMs > RaceTickMs ? driver.draftMs - RaceTickMs : 0;
      }
    }
    // Crossings in the same simulation step are ranked by their sub-step time.
    uint8_t finishedNow[MaxRacers], count = 0;
    const Line &finish = course(courseId).start;
    for (uint8_t i = 0; i < MaxRacers; ++i) {
      Driver &driver = players[i];
      if (!(active & (1 << i)) || driver.car.finished) continue;
      const Point before = driver.car.car;
      driver.car.step(inputs[i], RaceTickMs);
      if (!driver.car.finished) continue;
      const float fraction = clamp(dot(finish.center - before, finish.direction) /
                                   dot(driver.car.car - before, finish.direction), 0, 1);
      driver.finishMs = clock - RaceTickMs + uint32_t(fraction * RaceTickMs);
      uint8_t position = count++;
      while (position && players[finishedNow[position-1]].finishMs > driver.finishMs) {
        finishedNow[position] = finishedNow[position-1];
        --position;
      }
      finishedNow[position] = i;
    }
    for (uint8_t i = 0; i < count; ++i) {
      Driver &driver = players[finishedNow[i]];
      driver.place = ++finishCount;
      driver.drafting = false;
      if (!firstFinish) firstFinish = driver.finishMs;
    }
    const uint8_t finishers = finishCount;
    uint8_t seats = 0;
    for (uint8_t i = 0; i < MaxRacers; ++i) if (active & (1 << i)) ++seats;
    done = finishers == seats || clock >= RaceLimitMs ||
           (firstFinish && clock - firstFinish >= FinishGraceMs);
  }
};

inline void write16(uint8_t *data, uint16_t value) {
  data[0] = value;
  data[1] = value >> 8;
}
inline uint16_t read16(const uint8_t *data) { return uint16_t(data[0]) | (uint16_t(data[1]) << 8); }

struct Controls {
  uint8_t held = 0, boost = 0, pause = 0;
  Input input(bool edge = false) const {
    return {int(bool(held & 2)) - int(bool(held & 1)), bool(held & 4), edge, bool(held & 8)};
  }
};

struct RaceSession {
  ConsoleRoom::Room room;
  Race race, previous;
  Trial localView;
  Controls controls[MaxRacers]{};
  uint8_t applied[MaxRacers]{}, pauseApplied[MaxRacers]{};
  uint32_t frameAt = 0, viewAt = 0, snapshotAt = 0;
  bool haveSnapshot = false, carProtocol = false;
  CourseId courseId = CourseId::RailYard;
  CarId localCar = CarId::Classic, cars[MaxRacers]{};

  void open(bool host, uint32_t id, const char *name, uint32_t now,
            CourseId track = CourseId::RailYard, CarId vehicle = CarId::Classic) {
    *this = RaceSession{};
    localCar = vehicle;
    if (host) {
      courseId = track;
      cars[0] = vehicle;
      carProtocol = true;
    }
    room.open(host, id, name, now, courseId == CourseId::RailYard ? RailSignature : CourseSignature, MaxRacers);
  }

  bool rematch(uint32_t now) {
    if (!room.host || room.phase != ConsoleRoom::Finished || room.players() < 2) return false;
    // With an intact room one host button goes straight to a new countdown.
    room.action(now);
    room.ready = room.active();
    memset(controls,0,sizeof(controls));
    for (uint8_t i=1; i<MaxRacers; ++i) {
      if (room.seats[i].token && now-room.seats[i].heard >= MultiplayerTiming::LOBBY_MS)
        room.remove(i);
    }
    room.action(now);
    return room.phase == ConsoleRoom::Countdown;
  }

  void update(uint32_t now) {
    room.update(now);
    if (room.startEvent) {
      room.startEvent = false;
      const uint8_t seats = room.active();
      bool wide = true;
      // The host and all guests must predict the same drivable road edge.
      // Older guests leave this previously unused input byte at zero.
      for (uint8_t i=1;i<MaxRacers;++i)
        if ((seats & (1<<i)) && room.inputs[i][ShoulderInput]!=1) wide=false;
      race.begin(seats, courseId, cars, wide);
      previous = race;
      for (uint8_t i=0;i<MaxRacers;++i) {
        applied[i]=controls[i].boost;
        pauseApplied[i]=controls[i].pause;
      }
      frameAt = now;
    }
    if (room.phase != ConsoleRoom::Playing || room.stalled(now)) {
      frameAt = viewAt = now;
      return;
    }
    if (!room.host) {
      if (!haveSnapshot || race.paused) { viewAt = now; return; }
      if (now-viewAt>80) viewAt=now-80;
      while (now-viewAt>=RaceTickMs) {
        localView.step(controls[room.local].input());
        viewAt+=RaceTickMs;
      }
      return;
    }
    bool pauseRequested=false;
    for (uint8_t i=0;i<MaxRacers;++i) {
      if (!(race.active & (1<<i))) continue;
      const bool fresh=i==0 || now-room.seats[i].heard<MultiplayerTiming::INPUT_STALE_MS;
      if (fresh && controls[i].pause!=pauseApplied[i]) pauseRequested=true;
      pauseApplied[i]=controls[i].pause;
    }
    if (pauseRequested && !race.done) race.paused=!race.paused;
    if (race.paused || pauseRequested) {
      for (uint8_t i=0;i<MaxRacers;++i) applied[i]=controls[i].boost;
      frameAt=now;
      return;
    }
    if (now-frameAt>96) frameAt=now-96;
    while(now-frameAt>=RaceTickMs && !race.done) {
      Input inputs[MaxRacers]{};
      for (uint8_t i=0;i<MaxRacers;++i) {
        if (!(race.active & (1<<i))) continue;
        const bool fresh = i==0 || now-room.seats[i].heard < MultiplayerTiming::INPUT_STALE_MS;
        if (fresh) inputs[i]=controls[i].input(controls[i].boost!=applied[i]);
        applied[i]=controls[i].boost;
      }
      race.step(inputs);
      frameAt+=RaceTickMs;
    }
    if (race.done) room.phase=ConsoleRoom::Finished;
  }

  void write(uint8_t *packet) {
    if (room.host) encode();
    else if (room.local<MaxRacers) {
      const auto &keys=controls[room.local];
      room.inputs[room.local][0]=keys.held;
      room.inputs[room.local][1]=keys.boost;
      room.inputs[room.local][2]=keys.pause;
      room.inputs[room.local][3]=uint8_t(localCar);
      room.inputs[room.local][ShoulderInput]=1;
    }
    room.write(packet);
  }

  bool receive(const uint8_t *mac, const uint8_t *packet, uint8_t size, uint32_t now) {
    ConsoleRoom::Room next=room;
    if (!room.host && !room.room && size == RacePacketSize) {
      // Rail Yard sessions retain SR06. Older games never join SR07 rooms.
      if (!memcmp(packet, CourseSignature, 4)) memcpy(next.magic, CourseSignature, 4);
      else if (!memcmp(packet, RailSignature, 4)) memcpy(next.magic, RailSignature, 4);
    }
    if (!next.receive(mac,packet,size,now)) return false;
    if (room.host) {
      for (uint8_t i=1;i<MaxRacers;++i)
        if (next.inputs[i][0]>15 || next.inputs[i][3]>=CarCount) return false;
      room=next;
      for (uint8_t i=1;i<MaxRacers;++i) {
        controls[i]={room.inputs[i][0],room.inputs[i][1],room.inputs[i][2]};
        // Default zero is Classic, including packets from older guests.
        if (room.phase==ConsoleRoom::Lobby || room.phase==ConsoleRoom::Countdown) cars[i]=CarId(room.inputs[i][3]);
      }
      return true;
    }
    const uint8_t advertised = next.snapshot[CourseByte];
    if (advertised >= CourseCount ||
        (memcmp(next.magic, RailSignature, 4) == 0) != (advertised == 0) ||
        (room.room && advertised != uint8_t(courseId))) return false;
    const auto track = CourseId(advertised);
    const uint8_t protocol = next.snapshot[CarProtocolByte];
    if (protocol != 0 && protocol != CarProtocol) return false;
    CarId advertisedCars[MaxRacers]{};
    if (protocol == CarProtocol) {
      for (uint8_t i = 0; i < MaxRacers; ++i) {
        const uint8_t vehicle = next.snapshot[CarBytes + i] & ~OffRoadBit;
        if (vehicle >= CarCount) return false;
        advertisedCars[i] = CarId(vehicle);
      }
    }

    if (next.epoch!=room.epoch) {
      haveSnapshot=false;
      memset(controls,0,sizeof(controls));
      if (next.phase==ConsoleRoom::Countdown) next.localReady=true;
    }
    if (next.phase==ConsoleRoom::Playing || next.phase==ConsoleRoom::Finished) {
      Race snapshot;
      if (!decode(next, snapshot, track, advertisedCars, protocol == CarProtocol) || next.local>=MaxRacers) return false;
      previous=haveSnapshot ? race : snapshot;
      race=snapshot;
      const Trial &car=race.players[next.local].car;
      const bool first=!haveSnapshot;
      if (first || car.finished || next.frozen || race.paused || !localView.started) localView=car;
      else {
        // Keep steering responsive between snapshots. The host owns position and
        // race rules, so every snapshot pulls the local prediction back in line.
        const Point error=car.car-localView.car;
        const float estimate=dot(error,error)>18*18 ? 1.0f : 0.36f;
        const Point position=localView.car+error*estimate;
        const float heading=angle(localView.heading+angle(car.heading-localView.heading)*estimate);
        const float camera=localView.camera;
        localView=car;
        localView.car=position;
        localView.heading=heading;
        localView.camera=camera;
      }
      haveSnapshot=true;
      snapshotAt=viewAt=now;
    }
    room=next;
    courseId=track;
    carProtocol=protocol==CarProtocol;
    memcpy(cars,advertisedCars,sizeof(cars));
    return true;
  }

private:
  void encode() {
    uint8_t *b=room.snapshot;
    memset(b,0,ConsoleRoom::DATA_SIZE);
    BlockBattle::put32(b,race.clock);
    b[4]=race.active | (race.paused ? 128 : 0);
    b[CourseByte]=uint8_t(courseId);
    b[CarProtocolByte]=CarProtocol;
    b[ShoulderByte]=race.wideShoulder;
    for (uint8_t i=0;i<MaxRacers;++i) {
      const bool racing = room.phase==ConsoleRoom::Playing || room.phase==ConsoleRoom::Finished;
      const auto &car = race.players[i].car;
      b[CarBytes+i] = racing ? uint8_t(car.carId) | (car.offRoad ? OffRoadBit : 0) : uint8_t(cars[i]);
    }
    for(uint8_t i=0;i<MaxRacers;++i) {
      if (!(race.active & (1<<i))) continue;
      const Driver &driver=race.players[i];
      const Trial &car=driver.car;
      uint8_t *p=b+5+i*DriverBytes;
      write16(p,uint16_t(car.car.x*16));
      write16(p+2,uint16_t(car.car.y*16));
      write16(p+4,uint16_t(int16_t(car.heading*8192)));
      p[6]=car.speed;
      p[7]=car.boostMs/16;
      p[8]=car.bumpMs/16;
      p[9]=car.laps | (car.checkpoint<<2) | (car.shortcut?16:0) |
        (car.rewarded?32:0) | (driver.drafting?64:0) | (car.drifting?128:0);
      p[10]=car.charges;
      p[11]=driver.draftMs*100/DraftChargeMs;
      BlockBattle::put32(p+12,driver.finishMs);
      p[16]=driver.place;
      write16(p+17,uint16_t(int16_t(car.travel*8192)));
    }
  }

  static bool decode(const ConsoleRoom::Room &from, Race &out, CourseId id, const CarId *grid, bool modern) {
    const uint8_t *b=from.snapshot;
    if ((b[4]&127)!=from.active()) return false;
    out.begin(b[4]&127, id, grid, modern && b[ShoulderByte]==1);
    out.paused=b[4]&128;
    out.clock=BlockBattle::get32(b);
    out.done=from.phase==ConsoleRoom::Finished;
    if (out.clock>RaceLimitMs+RaceTickMs) return false;
    uint8_t places=0;
    for(uint8_t i=0;i<MaxRacers;++i) {
      if (!(out.active & (1<<i))) continue;
      const uint8_t *p=b+5+i*DriverBytes;
      Driver &driver=out.players[i];
      Trial &car=driver.car;
      const uint16_t x=read16(p), y=read16(p+2);
      const int16_t heading=int16_t(read16(p+4)), travel=int16_t(read16(p+17));
      const uint8_t flags=p[9];
      driver.finishMs=BlockBattle::get32(p+12);
      driver.place=p[16];
      if(x>720*16 || y>890*16 || heading<-25737 || heading>25737 ||
         travel<-25737 || travel>25737 || p[6]>carSpec(car.carId).boostSpeed ||
         p[7]>79 || p[8]>10 || (flags&3)>RaceLaps || p[10]>3 || p[11]>100 ||
         driver.finishMs>out.clock || driver.place>from.players() ||
         bool(driver.place)!=bool(driver.finishMs) || bool(driver.place)!=((flags&3)==RaceLaps) ||
         (driver.place && (places & (1<<(driver.place-1))))) return false;
      if (driver.place) {
        places|=1<<(driver.place-1);
        ++out.finishCount;
        if (driver.place==1) out.firstFinish=driver.finishMs;
      }
      car.car={x/16.0f,y/16.0f};
      car.heading=heading/8192.0f;
      car.travel=travel/8192.0f;
      car.camera=angle(car.travel+0.35f*angle(car.heading-car.travel));
      car.speed=p[6];
      car.boostMs=p[7]*16;
      car.bumpMs=p[8]*16;
      car.laps=flags&3;
      car.checkpoint=(flags>>2)&3;
      car.shortcut=flags&16;
      car.rewarded=flags&32;
      car.charges=p[10];
      car.elapsed=driver.finishMs ? driver.finishMs : out.clock;
      car.finished=driver.place!=0;
      car.drifting=flags&128;
      car.legacyEdge=!modern;
      car.offRoad=modern && (b[CarBytes+i]&OffRoadBit);
      driver.drafting=flags&64;
      driver.draftMs=uint32_t(p[11])*DraftChargeMs/100;
    }
    return places==uint8_t((1<<out.finishCount)-1);
  }
};
} // namespace Switchback
