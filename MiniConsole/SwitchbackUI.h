#pragma once

namespace SwitchbackUI {
using namespace Switchback;
using TFTUI::c;

struct Pixel { int16_t x, y; };
constexpr uint16_t Yard = 0x2949, Asphalt = 0x4AB0, Edge = 0xBDD9;
constexpr uint16_t Dark = 0x1084, White = 0xF7BE, Gold = 0xFE27, Aqua = 0x5F5D;

struct Camera {
  Point position, ahead, across;
  float anchorY;
  explicit Camera(const Trial &race) : position(race.car), ahead(forward(race.camera)),
      across(side(ahead)), anchorY(103 + 8 * clamp(race.speed / TopSpeed, 0, 1)) {}
  Pixel project(Point p, float height = 0) const {
    Point offset = p - position;
    // Every mark on the ground uses the same tilt and scale. Straight rails
    // stay straight and their ties meet them at any steering angle.
    const float x = 120 + dot(offset, across) * 1.10f;
    const float y = anchorY - dot(offset, ahead) * 0.64f - height * 1.10f;
    return {int16_t(std::lround(x)), int16_t(std::lround(y))};
  }
};

inline void line(Pixel a, Pixel b, uint16_t ink) {
  c().drawLine(a.x, a.y, b.x, b.y, ink);
}
inline void quad(Pixel a, Pixel b, Pixel d, Pixel e, uint16_t ink) {
  if ((a.x < 0 && b.x < 0 && d.x < 0 && e.x < 0) ||
      (a.x >= 240 && b.x >= 240 && d.x >= 240 && e.x >= 240) ||
      (a.y < 0 && b.y < 0 && d.y < 0 && e.y < 0) ||
      (a.y >= 135 && b.y >= 135 && d.y >= 135 && e.y >= 135)) return;
  c().fillTriangle(a.x,a.y,b.x,b.y,d.x,d.y,ink);
  c().fillTriangle(a.x,a.y,d.x,d.y,e.x,e.y,ink);
}

inline Point roadNormal(const Point *p, int n, int i, bool closed) {
  if (!closed && i == 0) return side(unit(p[1] - p[0]));
  if (!closed && i == n - 1) return side(unit(p[n-1] - p[n-2]));
  Point before = side(unit(p[i] - p[(i+n-1)%n]));
  Point after = side(unit(p[(i+1)%n] - p[i]));
  return (before + after) * (1.0f / (1 + dot(before, after)));
}

void road(const Camera &cam, const Point *p, int n, float width, bool closed, bool markings) {
  const int span = n - !closed;
  for (int i = 0; i < span; ++i) {
    int j = (i+1)%n;
    Point a = roadNormal(p,n,i,closed) * width, b = roadNormal(p,n,j,closed) * width;
    quad(cam.project(p[i]-a), cam.project(p[i]+a), cam.project(p[j]+b), cam.project(p[j]-b), Asphalt);
  }
  if (!markings) return;
  for (int i = 0; i < span; ++i) {
    int j = (i+1)%n;
    const Point d = p[j]-p[i];
    const float distance = length(d);
    if (length(p[i]-cam.position) > distance + 220) continue;
    Point a = roadNormal(p,n,i,closed)*(width-1.5f), b=roadNormal(p,n,j,closed)*(width-1.5f);
    line(cam.project(p[i]-a),cam.project(p[j]-b),Edge);
    line(cam.project(p[i]+a),cam.project(p[j]+b),Edge);
    for (float along = 10; along+8 < distance; along += 23) {
      line(cam.project(p[i]+d*(along/distance)),cam.project(p[i]+d*((along+8)/distance)),0x8392);
    }
  }
}

void stripe(const Camera &cam, Line across, uint16_t ink, bool checks = false) {
  Point right = side(across.direction);
  constexpr int Tiles = 10;
  float tile = 2 * across.half / Tiles;
  for (int i = 0; i < Tiles; ++i) {
    Point a = across.center + right * (i * tile - across.half);
    Point b = a + right * tile;
    Point advance = across.direction * (checks ? 3 : 2);
    quad(cam.project(a),cam.project(b),cam.project(b+advance),cam.project(a+advance),checks && i%2 ? Dark : ink);
    if (checks)
      quad(cam.project(a+advance), cam.project(b+advance), cam.project(b+advance*2),
           cam.project(a+advance*2), i%2 ? ink : Dark);
  }
}

struct Cargo { float x,y,w,h; bool blue; };
constexpr Cargo Containers[] = {
  {65,425,29,65,false}, {65,336,29,65,false}, {65,247,29,65,true},
  {183,440,44,27,false}, {183,390,67,32,true}, {191,310,65,30,false},
  {240,200,72,24,false}, {337,200,79,24,true},
  {259,83,86,27,false}, {358,83,85,27,false}, {461,91,44,25,true},
  {631,238,25,84,false}, {631,343,25,63,true}, {482,340,63,26,false},
  {286,668,29,71,true}, {326,722,75,25,false}, {452,665,35,74,false}
};

void container(const Camera &cam, Cargo box) {
  const Point p[] = {{box.x,box.y},{box.x+box.w,box.y},{box.x+box.w,box.y+box.h},{box.x,box.y+box.h}};
  Pixel ground[4], roof[4], shadow[4];
  constexpr float Height=12;
  for(int i=0;i<4;++i) {
    ground[i]=cam.project(p[i]);
    roof[i]=cam.project(p[i], Height);
    shadow[i]=cam.project(p[i]+Point{7,6});
  }
  quad(shadow[0],shadow[1],shadow[2],shadow[3],0x18C7);
  const Point corners[] = {{0,-1},{1,0},{0,1},{-1,0}};
  for(int i=0;i<4;++i) {
    int j=(i+1)%4;
    if(dot(cam.ahead,corners[i])>=0) continue;
    const uint16_t face = box.blue ? (i%2?0x2331:0x3352) : (i%2?0x6207:0x8207);
    quad(ground[i],ground[j],roof[j],roof[i],face);
    line(ground[i],roof[i],Dark);
  }
  quad(roof[0],roof[1],roof[2],roof[3],box.blue?0x4474:0xC409);
  const uint16_t trim = box.blue ? 0x6D99 : 0xE52A;
  for(int i=0;i<4;++i) line(roof[i],roof[(i+1)%4],trim);
  const bool wide = box.w >= box.h;
  for(float notch=9; notch < (wide?box.w:box.h)-4; notch+=9) {
    Point a={box.x+(wide?notch:3),box.y+(wide?3:notch)};
    Point b=a+(wide?Point{0,box.h-6}:Point{box.w-6,0});
    line(cam.project(a,Height),cam.project(b,Height),box.blue?0x3351:0xA2A8);
  }
}

void scenery(const Camera &cam) {
  for(int y=115;y<=715;y+=15) {
    if(std::fabs(y-cam.position.y)>200 || cam.position.x>320) continue;
    line(cam.project({38,float(y)}),cam.project({59,float(y)}),0x62A9);
  }
  if(cam.position.x < 320) {
    line(cam.project({42,115}),cam.project({42,715}),0x9C51);
    line(cam.project({55,115}),cam.project({55,715}),0x9C51);
  }
  for(int i=0;i<35;++i) {
    Point p={float(72+(i*97)%570),float(58+(i*139)%740)};
    if(dot(p-cam.position,p-cam.position)>180*180 || roadAt(p,true).margin>-9) continue;
    Pixel a=cam.project(p);
    c().drawFastHLine(a.x,a.y,3,i%3?0x3B4B:0x52C9);
  }
}

void gate(const Camera &cam, bool open) {
  uint16_t color=open?Aqua:Gold;
  stripe(cam,BoostGate,color);
  for(int sideIndex : {-1, 1}) {
    Point p=Gate+Point{0,sideIndex*(CutHalf+1)};
    Pixel foot=cam.project(p), top=cam.project(p,11);
    c().fillRect(top.x-2,top.y,5,foot.y-top.y+1,Dark);
    c().drawFastVLine(top.x,top.y,foot.y-top.y,color);
    c().drawFastHLine(top.x-2,top.y,5,color);
  }
}

void car(const Camera &cam, const Trial &race, uint16_t paint) {
  const Point facing=forward(race.heading);
  const Point sideways=side(facing);
  auto project=[&](float x,float y,float z=0) {
    return cam.project(race.car+sideways*x+facing*y,z);
  };
  auto body=[&](float x1,float y1,float x2,float y2,float z,uint16_t ink) {
    quad(project(x1,y1,z),project(x2,y1,z),project(x2,y2,z),project(x1,y2,z),ink);
  };
  if(race.drifting) {
    const Point rear=race.car-facing*9;
    const Point behind=forward(race.travel)*8;
    for(int tire : {-1,1}) {
      Point wheel=rear+sideways*(tire*5);
      line(cam.project(wheel),cam.project(wheel-behind),Dark);
      Pixel dust=cam.project(wheel-behind*1.2f,1);
      c().drawPixel(dust.x,dust.y,Edge);
    }
  }
  if(race.boostMs) {
    for(int i=-1;i<=1;++i) {
      float length=4+int((race.elapsed/16+i+4)%6);
      line(project(i*3,-10,2),project(i*3,-10-length,1),i==0?Gold:0xFD44);
    }
  }
  body(-6,-10,6,10,0,Dark);
  body(-7,-7,-5,7,2,0);
  body(5,-7,7,7,2,0);
  body(-5,-9,5,10,3,0x25BA);
  body(-4,-6,4,8,5,paint);
  line(project(-3,5,5),project(3,5,5),Dark);
  line(project(-3,-4,5),project(3,-4,5),Dark);
  body(-5,-9,-2,-7,3,0xFA49);
  body(2,-9,5,-7,3,0xFA49);
  if(race.bumpMs>90) line(project(-7,-3),project(-11,-5),Gold);
}

void timeText(char (&label)[20], uint32_t ms) {
  snprintf(label,sizeof(label),"%lu:%02lu.%02lu",(unsigned long)(ms/60000),
    (unsigned long)(ms/1000%60),(unsigned long)(ms/10%100));
}

constexpr uint16_t DriverColor[MaxRacers] = {Aqua, 0xFE48, 0xFA09, 0xBD3F, 0x87ED};
static_assert(sizeof(DriverColor)/sizeof(*DriverColor)==MaxRacers, "Every seat has a distinct color");

bool lobby(uint32_t now) {
  using namespace SwitchbackApp;
  TFTUI::usePalette(menuTheme);
  c().fillScreen(TFTUI::BG);
  if (page==Choose) {
    TFTUI::heading("RAIL YARD");
    TFTUI::row(44,"Time Trial","SOLO",selected==Solo);
    TFTUI::row(72,"Host Race","2-5",selected==Host);
    TFTUI::row(100,"Join Race","ESP-NOW",selected==Join);
    TFTUI::footer(radioError?"RADIO FAILED   A: RETRY":"U/D: SELECT   A: OPEN   B: BACK");
    return true;
  }

  const auto &room=match.room;
  if (room.phase==ConsoleRoom::Playing && !room.leaving) return false;
  TFTUI::heading(room.phase==ConsoleRoom::Finished?"RACE RESULTS":"RAIL YARD / TWO LAPS");
  char label[32];
  if(room.leaving || room.phase==ConsoleRoom::Closed) {
    TFTUI::center(70,room.leaving?"Leaving room...":"Room closed",TFTUI::TEXT);
    TFTUI::footer("B: BACK");
    return true;
  }

  if(room.phase==ConsoleRoom::Finished) {
    uint8_t row=0;
    if (match.race.finishCount) {
      for(uint8_t place=1;place<=match.race.finishCount;++place) {
        for(uint8_t i=0;i<MaxRacers;++i) {
          const Driver &driver=match.race.players[i];
          if(driver.place!=place) continue;
          char time[20];timeText(time,driver.finishMs);
          snprintf(label,sizeof(label),"%u  %-10s %s",place,room.seats[i].name,time);
          TFTUI::small(14,37+row++*15,label,DriverColor[i]);
        }
      }
    }
    for(uint8_t i=0;i<MaxRacers;++i) {
      if(!room.seats[i].token || match.race.players[i].place) continue;
      snprintf(label,sizeof(label),"   %-10s DNF",room.seats[i].name);
      TFTUI::small(14,37+row++*15,label,DriverColor[i]);
    }
    TFTUI::footer(room.host?"A: REMATCH     B: BACK":"WAIT FOR HOST     B: BACK");
    return true;
  }

  if(room.room) snprintf(label,sizeof(label),"ROOM %04u   %u/5",unsigned(room.room%10000),room.players());
  else snprintf(label,sizeof(label),"Looking for host...");
  TFTUI::small(12,32,label,TFTUI::MUTED);
  for(uint8_t i=0;i<MaxRacers;++i) {
    const auto &seat=room.seats[i];
    snprintf(label,sizeof(label),"%c %-10s  %s",i==room.local?'>':' ',seat.token?seat.name:"-",
      !seat.token?"":room.ready & (1<<i)?"READY":"WAITING");
    TFTUI::small(12,46+i*13,label,seat.token?DriverColor[i]:TFTUI::MUTED);
  }
  if(room.phase==ConsoleRoom::Countdown) {
    snprintf(label,sizeof(label),"STARTING IN %u",(room.countdown+9)/10);
    TFTUI::footer(label);
  } else if(room.host) TFTUI::footer(room.canStart()?"A: START       B: BACK":"WAITING FOR READY      B: BACK");
  else TFTUI::footer(room.local>=MaxRacers?"JOINING...     B: BACK":
    room.localReady?"A: CANCEL READY    B: BACK":"A: READY       B: BACK");
  return true;
}

void drawRivals(const Camera &cam, const RaceSession &match, uint32_t now) {
  const float blend=match.room.host ? 1.0f : clamp((now-match.snapshotAt)/42.0f,0,1);
  for(uint8_t i=0;i<MaxRacers;++i) {
    if (i==match.room.local || !(match.race.active&(1<<i))) continue;
    const Trial &next=match.race.players[i].car, &prev=match.previous.players[i].car;
    if(next.finished) continue;
    const Point p=prev.car+(next.car-prev.car)*blend;
    if(dot(p-cam.position,p-cam.position)>205*205) continue;
    const Point front=forward(angle(prev.heading+angle(next.heading-prev.heading)*blend));
    const Point across=side(front);
    const Point nose=p+front*6, rear=p-front*6;
    quad(cam.project(nose-across*5),cam.project(nose+across*5),
         cam.project(rear+across*5),cam.project(rear-across*5),Dark);
    quad(cam.project(nose-across*4,4),cam.project(nose+across*4,4),
         cam.project(rear+across*4,4),cam.project(rear-across*4,4),DriverColor[i]);
    const Point glass=p+front*2;
    line(cam.project(glass-across*3,4),cam.project(glass+across*3,4),Dark);
    if(next.boostMs) line(cam.project(rear),cam.project(rear-front*4),Gold);
  }
}

bool render(uint32_t now) {
  if(screen!=RACE_SCREEN) return false;
  using namespace SwitchbackApp;
  c().setRotation(flipped ? 2 : 0);
  if(page!=TimeTrial && lobby(now)) return true;
  const bool online=page==Wireless;
  const Driver *local=online && match.room.local<MaxRacers ? &match.race.players[match.room.local] : nullptr;
  if (online && !local) return true;
  const Trial &race=online ? (match.room.host ? local->car : match.localView) : trial;
  c().fillScreen(Yard);
  const Camera cam(race);
  scenery(cam);
  road(cam,Shortcut,CutCount,CutHalf,false,false);
  road(cam,Main,MainCount,RoadHalf,true,true);
  // Amber dashes lead around the corner that awards a charge.
  line(cam.project({399,521}),cam.project({398,543}),Gold);
  line(cam.project({398,547}),cam.project({409,566}),Gold);
  stripe(cam,StartLine,White,true);
  gate(cam,race.shortcut || (race.checkpoint==1 && race.boostMs));
  // The approach marker enters view before the gate itself.
  Pixel sign=cam.project({166,239},8);
  c().fillRect(sign.x-2,sign.y-2,13,9,Dark);
  c().drawLine(sign.x,sign.y+2,sign.x+8,sign.y+2,Gold);
  c().drawLine(sign.x+5,sign.y-1,sign.x+8,sign.y+2,Gold);
  c().drawLine(sign.x+5,sign.y+5,sign.x+8,sign.y+2,Gold);

  int order[sizeof(Containers)/sizeof(*Containers)], count=0;
  for(int i=0;i<int(sizeof(Containers)/sizeof(*Containers));++i) {
    const auto &box=Containers[i];
    Point delta=Point{box.x+box.w/2,box.y+box.h/2}-cam.position;
    if(dot(delta,delta)>235*235) continue;
    float depth=dot(delta,cam.ahead);
    int at=count++;
    while(at>0) {
      const auto &other=Containers[order[at-1]];
      if(dot(Point{other.x+other.w/2,other.y+other.h/2}-cam.position,cam.ahead)>=depth) break;
      order[at]=order[at-1];--at;
    }
    order[at]=i;
  }
  for(int i=0;i<count;++i) container(cam,Containers[order[i]]);
  if (online) drawRivals(cam,match,now);
  car(cam,race,online?DriverColor[match.room.local]:Aqua);

  c().fillRect(0,0,240,18,Dark);
  char time[20];
  if (online) {
    snprintf(time,sizeof(time),"LAP %u/2",local->car.laps>=2?2:local->car.laps+1);
    TFTUI::small(6,5,time,DriverColor[match.room.local]);
    timeText(time,local->finishMs ? local->finishMs : match.race.clock);
  } else {
    TFTUI::small(6,5,"RAIL YARD",Aqua);
    timeText(time,trial.elapsed);
  }
  TFTUI::small(94,5,time,White);
  TFTUI::small(159,5,"BOOST",White);
  for(int i=0;i<3;++i) {
    c().drawRect(193+i*14,4,11,9,0x738D);
    if(i<(online?local->car.charges:trial.charges)) c().fillRect(194+i*14,5,9,7,Gold);
  }
  c().fillRect(0,123,240,12,Dark);
  if (online) {
    if (local->drafting && local->car.charges<3) {
      TFTUI::small(6,126,"DRAFT",Gold);
      c().drawRect(42,125,69,8,0x738D);
      c().fillRect(43,126,67*local->draftMs/DraftChargeMs,6,Gold);
    } else if (local->place) {
      snprintf(time,sizeof(time),"FINISHED %u/%u",local->place,match.room.players());
      TFTUI::small(6,126,time,Gold);
    } else TFTUI::small(6,126,"UP:BOOST B:BRAKE",White);
    TFTUI::small(183,126,"DN:PAUSE",White);
    if (local->place || match.room.stalled(now) || match.race.paused) {
      const bool waitingForLink=match.room.stalled(now);
      const char *title=waitingForLink?"RECONNECTING":match.race.paused?"RACE PAUSED":"FINISHED";
      const char *help=waitingForLink?"Race paused for the group":
        match.race.paused?"DOWN: RESUME   B: LEAVE":"Waiting for the other cars";
      c().fillRoundRect(35,40,170,54,6,Dark);
      c().drawRoundRect(35,40,170,54,6,Gold);
      TFTUI::center(59,title,Gold,&FreeSansBold9pt7b);
      TFTUI::center(76,help,White,nullptr);
    }
    return true;
  }
  if(!trial.started) {
    TFTUI::small(6,126,"A:GAS  B:BRAKE  UP:BOOST  DN:PAUSE",White);
  } else {
    timeText(time,record);
    TFTUI::small(6,126,record?"BEST":"NO BEST YET",Aqua);
    if(record) TFTUI::small(37,126,time,White);
    TFTUI::small(86,126,"UP:BOOST B:BRAKE DN:PAUSE",White);
  }
  if(paused || trial.finished) {
    c().fillRoundRect(32,37,176,70,6,Dark);
    c().drawRoundRect(32,37,176,70,6,Aqua);
    TFTUI::center(56,paused?"PAUSED":bestLap?"NEW BEST":"LAP COMPLETE",Gold,&FreeSansBold9pt7b);
    timeText(time,trial.elapsed);
    TFTUI::center(76,time,White);
    if (paused) {
      TFTUI::center(89,"A / DOWN: RESUME",White,nullptr);
      TFTUI::center(99,"UP: RESTART   B: BACK",White,nullptr);
    } else TFTUI::center(92,"A: RACE AGAIN    B: BACK",White,nullptr);
  }
  return true;
}
} // namespace SwitchbackUI
