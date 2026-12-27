#pragma once

namespace SwitchbackUI {
using namespace Switchback;
using TFTUI::c;

struct Pixel { int16_t x, y; };
constexpr uint16_t Yard = 0x2949, Asphalt = 0x4AB0, Edge = 0xBDD9;
constexpr uint16_t Dark = 0x1084, White = 0xF7BE, Gold = 0xFE27, Aqua = 0x5F5D;

struct CoursePaint {
  uint16_t ground, asphalt, edge, dash, accent;
};
constexpr CoursePaint Paints[] = {
  {Yard, Asphalt, Edge, 0x8392, Aqua},
  {0x7286, 0x530D, 0xF737, 0xA552, 0xFE67},
  {0x194B, 0x29AF, 0x9E1E, 0x53B9, 0x6F5F},
  {0x1B05, 0x4AAC, 0xAE19, 0x738E, 0xAFE4},
  {0xD611, 0x7BAE, 0xFFF3, 0xB5B3, 0xFDAC},
};
static_assert(sizeof(Paints) / sizeof(*Paints) == uint8_t(Terrain::Count), "Each environment has its own palette");
inline const CoursePaint &paint(Terrain terrain) { return Paints[uint8_t(terrain)]; }

struct Camera {
  Point position, ahead, across;
  float anchorY;
  explicit Camera(const Trial &race) : position(race.car), ahead(forward(race.camera)),
      across(side(ahead)), anchorY(103 + 8 * clamp(race.speed / TopSpeed, 0, 1)) {}
  float depth(Point p) const { return dot(p - position, ahead); }
  Pixel project(Point p, float height = 0) const {
    Point offset = p - position;
    // Every mark on the ground uses the same tilt and scale. Straight rails
    // stay straight and their ties meet them at any steering angle.
    const float x = 120 + dot(offset, across) * 1.10f;
    const float y = anchorY - depth(p) * 0.64f - height * 1.10f;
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

void road(const Camera &cam, const Point *p, int n, float width, bool closed, bool markings,
          const CoursePaint &palette = Paints[0]) {
  const int span = n - !closed;
  for (int i = 0; i < span; ++i) {
    int j = (i+1)%n;
    Point a = roadNormal(p,n,i,closed) * width, b = roadNormal(p,n,j,closed) * width;
    quad(cam.project(p[i]-a), cam.project(p[i]+a), cam.project(p[j]+b), cam.project(p[j]-b), palette.asphalt);
  }
  if (!markings) return;
  for (int i = 0; i < span; ++i) {
    int j = (i+1)%n;
    const Point d = p[j]-p[i];
    const float distance = length(d);
    if (length(p[i]-cam.position) > distance + 220) continue;
    Point a = roadNormal(p,n,i,closed)*(width-1.5f), b=roadNormal(p,n,j,closed)*(width-1.5f);
    line(cam.project(p[i]-a),cam.project(p[j]-b),palette.edge);
    line(cam.project(p[i]+a),cam.project(p[j]+b),palette.edge);
    for (float along = 10; along+8 < distance; along += 23) {
      line(cam.project(p[i]+d*(along/distance)),cam.project(p[i]+d*((along+8)/distance)),palette.dash);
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

void gatePost(const Camera &cam, Point p, uint16_t color) {
  Pixel foot=cam.project(p), top=cam.project(p,11);
  c().fillRect(top.x-2,top.y,5,foot.y-top.y+1,Dark);
  c().drawFastVLine(top.x,top.y,foot.y-top.y,color);
  c().drawFastHLine(top.x-2,top.y,5,color);
}

void puddle(const Camera &cam, const Puddle &pool) {
  if (dot(pool.center-cam.position,pool.center-cam.position) > 235*235) return;
  constexpr Point outline[] = {
    {1,0},{0.72f,0.72f},{0,1},{-0.72f,0.72f},{-1,0},{-0.72f,-0.72f},{0,-1},{0.72f,-0.72f}
  };
  const Pixel center = cam.project(pool.center);
  for (int i = 0; i < 8; ++i) {
    const auto a = outline[i], b = outline[(i+1)%8];
    const Pixel e = cam.project(pool.center + Point{a.x*pool.radius.x,a.y*pool.radius.y});
    const Pixel f = cam.project(pool.center + Point{b.x*pool.radius.x,b.y*pool.radius.y});
    c().fillTriangle(center.x,center.y,e.x,e.y,f.x,f.y,0x33B5);
    line(e,f,0x55FC);
  }
  line(cam.project(pool.center+Point{-pool.radius.x*0.57f,-3}),
       cam.project(pool.center+Point{pool.radius.x*0.12f,-3}),0x965F);
}

void splash(const Camera &cam, const Trial &race, uint32_t now) {
  if (race.speed < 26) return;
  const Point front = forward(race.travel), across = side(front);
  const float spray = 8 + (now / 40) % 5;
  for (int wheel : {-1,1}) {
    const Point p = race.car - front * 8 + across * (5 * wheel);
    line(cam.project(p,2),cam.project(p-front*spray+across*(wheel*4),3),0xAE9F);
  }
}

// Features share the road's world projection, so their shadows and surfaces
// stay anchored as the camera turns. They enter the same painter list as cars.
void roadsideStructure(const Camera &cam, Point p, Terrain terrain, unsigned detail) {
  const bool tower = terrain == Terrain::Rail || terrain == Terrain::Salt;
  const int width = tower ? 13 : 26;
  const int height = tower ? 24 : 12;
  const Pixel foot = cam.project(p), roof = cam.project(p,height);
  const CoursePaint &ink = paint(terrain);
  c().drawFastHLine(foot.x-width/2+5,foot.y+4,width,Dark);
  c().fillRect(foot.x-width/2,roof.y,width,foot.y-roof.y,ink.asphalt);
  c().fillTriangle(roof.x-width/2-2,roof.y,roof.x,roof.y-6,roof.x+width/2+2,roof.y,ink.edge);
  c().drawFastHLine(roof.x-3,roof.y+4,7,Gold);
  if (tower) c().fillCircle(roof.x,roof.y-8,2,detail%2?Aqua:Gold);
}

void roadsideDetail(const Camera &cam, Point p, Terrain terrain, unsigned detail) {
  const auto base=cam.project(p);
  if (terrain==Terrain::Cliff || terrain==Terrain::Salt) {
    const auto top=cam.project(p,9+detail%7);
    c().fillTriangle(base.x-7,base.y,top.x,top.y,base.x+6,base.y,terrain==Terrain::Salt?0xEFFD:0xC570);
    return;
  }
  for (int i=-1;i<=1;++i) {
    const Point q=p+Point{float(9*i),float(i*i*3)};
    const Pixel foot=cam.project(q), top=cam.project(q,terrain==Terrain::Rail?9:5+float(detail%4));
    line(foot,top,terrain==Terrain::Rail?Edge:0x5E66);
    if (terrain==Terrain::Rail) c().drawFastHLine(top.x-2,top.y,5,Gold);
    else line(foot,cam.project(q+Point{4,-4},5),0x7F48);
  }
}

void landmark(const Camera &cam, Point p, Terrain terrain, unsigned variant) {
  const Point offset = p - cam.position;
  if (dot(offset,offset) > 230*230) return;
  if (variant%7==0) { roadsideStructure(cam,p,terrain,variant); return; }
  if (variant%7==3 || variant%7==5) { roadsideDetail(cam,p,terrain,variant); return; }
  if (terrain == Terrain::Rail) {
    container(cam,{p.x-12,p.y-19,24,float(33+variant%4*6),bool(variant%3)});
  } else if (terrain == Terrain::Cliff) {
    const float w = 18 + variant % 11, height = 14 + variant % 13;
    const Point a=p+Point{-w,-21}, b=p+Point{w,-13}, d=p+Point{w+3,10}, e=p+Point{-w*0.7f,25};
    quad(cam.project(a),cam.project(b),cam.project(d),cam.project(e),0x59A3);
    quad(cam.project(a,height),cam.project(e,height),cam.project(e),cam.project(a),0x8368);
    quad(cam.project(e,height),cam.project(d,height),cam.project(d),cam.project(e),0x9C29);
    quad(cam.project(a,height),cam.project(b,height),cam.project(d,height),cam.project(e,height),0xD5CC);
    line(cam.project(a,height),cam.project(d,height),0xFF10);
  } else if (terrain == Terrain::Pine) {
    const Pixel base = cam.project(p), tip = cam.project(p, 21 + variant % 11);
    line(cam.project(p+Point{2,4}),cam.project(p+Point{17,10}),0x1082);
    c().drawFastVLine(base.x,base.y-8,9,0x8348);
    c().fillTriangle(tip.x,tip.y,base.x-11,base.y-3,base.x+11,base.y-3,0x1346);
    c().fillTriangle(tip.x,tip.y,base.x-7,base.y-10,base.x+8,base.y-11,0x3D4A);
  } else if (terrain == Terrain::Flood) {
    puddle(cam,{p,{17+float(variant%6),13}});
    const Pixel top=cam.project(p+Point{11,-5},7), bottom=cam.project(p+Point{11,-5});
    line(top,bottom,0x6BD3);
    c().drawFastHLine(top.x-3,top.y,7,Gold);
  } else {
    const Point a=p+Point{-22,0}, b=p+Point{-6,-12}, d=p+Point{18,-2}, e=p+Point{5,12};
    quad(cam.project(a),cam.project(b),cam.project(d),cam.project(e),0xF6DB);
    line(cam.project(a),cam.project(d),0xA484);
    line(cam.project(b),cam.project(e),0xEEE6);
  }
}

void car(const Camera &cam, const Trial &race, uint16_t paint, float scale = 1) {
  const auto &spec = carSpec(race.carId);
  const Point facing=forward(race.heading);
  const Point sideways=side(facing);
  auto project=[&](float x,float y,float z=0) {
    return cam.project(race.car+sideways*(x*spec.width*scale)+facing*(y*spec.length*scale),z*scale);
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
  if (race.offRoad && race.speed > 20) {
    for (int tire : {-1, 1}) {
      const Pixel plume = project(tire*7,-13-int(race.elapsed/32%6),1);
      c().drawFastHLine(plume.x,plume.y,3,0xD58B);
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
  if (race.carId == CarId::Vector) body(-1,-5,1,7,5,White);
  if (race.carId == CarId::Rocket) body(-5,-9,5,-7,6,paint);
  if (race.carId == CarId::Rally) body(-5,7,5,9,5,Dark);
  line(project(-3,5,5),project(3,5,5),Dark);
  line(project(-3,-4,5),project(3,-4,5),Dark);
  body(-5,-9,-2,-7,3,0xFA49);
  body(2,-9,5,-7,3,0xFA49);
  if(race.bumpMs>90) line(project(-7,-3),project(-11,-5),Gold);
}

enum class Prop : uint8_t { Landmark, Container, GatePost, ArrowSign, TimeSign, Car };

struct Scene {
  const Camera &cam;
  struct Object {
    float depth;
    Prop kind;
    Point base;
    unsigned detail;
    Terrain terrain;
    const Trial *driver;
  };
  // The busiest fixed track can place two props per segment, plus the
  // shortcut sign, gate posts, and all racers.
  static constexpr int Capacity = 2 * maxCoursePoints() + 3 + MaxRacers;
  Object objects[Capacity];
  int count = 0;

  void add(Prop kind, Point base, unsigned detail = 0, Terrain terrain = Terrain::Rail,
           const Trial *driver = nullptr) {
    const Point offset = base - cam.position;
    if (dot(offset, offset) > 235 * 235 || count >= Capacity) return;
    const float depth = cam.depth(base);
    // Sort by the ground anchor in camera space. Screen positions of tops
    // depend on height and cannot tell which object should cover the other.
    int at = count++;
    for (; at > 0 && objects[at-1].depth < depth; --at) objects[at] = objects[at-1];
    objects[at] = {depth, kind, base, detail, terrain, driver};
  }

  void draw() const {
    for (int i = 0; i < count; ++i) {
      const auto &object = objects[i];
      switch (object.kind) {
        case Prop::Landmark: landmark(cam,object.base,object.terrain,object.detail); break;
        case Prop::Container: container(cam,Containers[object.detail]); break;
        case Prop::GatePost: gatePost(cam,object.base,object.detail); break;
        case Prop::Car: car(cam,*object.driver,object.detail); break;
        case Prop::ArrowSign: {
          const Pixel sign = cam.project(object.base,8);
          if (object.detail) {
            c().fillRoundRect(sign.x-10,sign.y-5,22,11,2,Dark);
            TFTUI::small(sign.x-8,sign.y-3,"CUT",Gold);
          } else {
            c().fillRect(sign.x-2,sign.y-2,13,9,Dark);
            c().drawLine(sign.x,sign.y+2,sign.x+8,sign.y+2,Gold);
            c().drawLine(sign.x+5,sign.y-1,sign.x+8,sign.y+2,Gold);
            c().drawLine(sign.x+5,sign.y+5,sign.x+8,sign.y+2,Gold);
          }
          break;
        }
        case Prop::TimeSign: {
          const Pixel sign = cam.project(object.base,9);
          c().fillRoundRect(sign.x-8,sign.y-5,17,11,2,Dark);
          TFTUI::small(sign.x-5,sign.y-3,"+T",Aqua);
          break;
        }
      }
    }
  }
};

void courseScenery(Scene &scene, const Course &track) {
  for (uint8_t i = 0; i < track.roadCount; ++i) {
    const Point a = track.road[i], b = track.road[(i+1)%track.roadCount];
    const Point mid = a + (b-a)*0.52f;
    const Point offset = mid - scene.cam.position;
    if (dot(offset,offset) > 300*300) continue;
    const Point across = side(unit(b-a));
    for (int edge : {-1, 1}) {
      const Point p = mid + across * (edge * (track.half + 35 + i%4*7));
      if (roadAt(p,true,track).margin < -22) scene.add(Prop::Landmark,p,i*3+edge+1,track.terrain);
    }
  }
}

void timeText(char (&label)[20], uint32_t ms) {
  snprintf(label,sizeof(label),"%lu:%02lu.%02lu",(unsigned long)(ms/60000),
    (unsigned long)(ms/1000%60),(unsigned long)(ms/10%100));
}

constexpr uint16_t DriverColor[MaxRacers] = {Aqua, 0xFE48, 0xFA09, 0xBD3F, 0x87ED};
static_assert(sizeof(DriverColor)/sizeof(*DriverColor)==MaxRacers, "Every seat has a distinct color");

void garage() {
  using namespace SwitchbackApp;
  TFTUI::usePalette(menuTheme);
  c().fillScreen(TFTUI::BG);
  TFTUI::heading("GARAGE");

  const auto &spec = carSpec(pendingCar);
  c().fillRoundRect(7, 32, 89, 80, 6, TFTUI::PANEL);
  Trial preview;
  preview.car = {0,0};
  preview.carId = pendingCar;
  Camera cam(preview);
  cam.position.x = 62;
  cam.anchorY = 66;
  car(cam,preview,spec.paint,2.4f);
  TFTUI::text(15,98,spec.name,TFTUI::TEXT,&FreeSansBold9pt7b);

  const char *labels[] = {"Top speed", "Acceleration", "Cornering", "Dirt pace"};
  const float values[] = {
    (spec.topSpeed-145)/64, (spec.acceleration-123)/63,
    (0.5f*spec.turn+0.5f*spec.grip-0.65f)/0.63f, (1.20f-spec.dirtDrag)/0.53f
  };
  for (int i=0;i<4;++i) {
    const int y = 34+i*16;
    TFTUI::small(106,y,labels[i],TFTUI::TEXT);
    c().fillRoundRect(182,y+1,48,5,2,TFTUI::BORDER);
    const int w = int(48*clamp(values[i],0,1));
    if (w) c().fillRoundRect(182,y+1,w,5,2,TFTUI::ACCENT);
  }
  TFTUI::small(106,103,spec.description,TFTUI::MUTED);
  TFTUI::footer(garageError ? "SAVE FAILED   A: RETRY" : "L/R: CAR  A: SELECT  B: BACK");
}

bool lobby(uint32_t now) {
  using namespace SwitchbackApp;
  TFTUI::usePalette(menuTheme);
  c().fillScreen(TFTUI::BG);
  if (page==Choose) {
    TFTUI::heading("SWITCHBACK SPRINT");
    constexpr const char *Modes[ModeCount] = {"Time Trial", "Endless", "Host Race", "Join Race", "Challenges", "Garage"};
    const bool trackPicker = selected == Solo || selected == Host;
    const char *detail = trackPicker ? terrainName(course(selectedCourse).terrain) :
                         selected == Garage ? carSpec(selectedCar).name : nullptr;
    TFTUI::row(49,Modes[(selected+ModeCount-1)%ModeCount],nullptr,false);
    TFTUI::row(78,Modes[selected],detail,true);
    TFTUI::row(107,Modes[(selected+1)%ModeCount],nullptr,false);
    TFTUI::footer(radioError ? "RADIO FAILED   A: RETRY" :
      trackPicker ? "L/R: TRACK   A: OPEN   B: BACK" : "A: OPEN   B: BACK");
    return true;
  }

  const auto &room=match.room;
  if (room.phase==ConsoleRoom::Playing && !room.leaving) return false;
  TFTUI::heading(room.phase==ConsoleRoom::Finished?"RACE RESULTS":
    room.room ? terrainName(course(match.courseId).terrain) : "JOIN RACE");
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

  if(room.room) snprintf(label,sizeof(label),"ROOM %04u   %u/5   %s",unsigned(room.room%10000),room.players(),
    match.carProtocol ? "2 LAPS" : "CLASSIC ONLY");
  else snprintf(label,sizeof(label),"Looking for host...");
  TFTUI::small(12,32,label,TFTUI::MUTED);
  for(uint8_t i=0;i<MaxRacers;++i) {
    const auto &seat=room.seats[i];
    snprintf(label,sizeof(label),"%c %-10s %-7s %s",i==room.local?'>':' ',seat.token?seat.name:"-",
      seat.token?carSpec(match.cars[i]).name:"",!seat.token?"":room.ready&(1<<i)?"READY":"WAITING");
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

void queueRivals(Scene &scene, Trial (&views)[MaxRacers], const RaceSession &match, uint32_t now) {
  const float blend=match.room.host ? 1.0f : clamp((now-match.snapshotAt)/42.0f,0,1);
  for(uint8_t i=0;i<MaxRacers;++i) {
    if (i==match.room.local || !(match.race.active&(1<<i))) continue;
    const Trial &next=match.race.players[i].car, &prev=match.previous.players[i].car;
    if(next.finished) continue;
    const Point p=prev.car+(next.car-prev.car)*blend;
    Trial &view=views[i];
    view=next;
    view.car=p;
    view.heading=angle(prev.heading+angle(next.heading-prev.heading)*blend);
    scene.add(Prop::Car,p,DriverColor[i],Terrain::Rail,&view);
  }
}

void challengeMenu() {
  using namespace SwitchbackApp;
  TFTUI::usePalette(menuTheme);
  c().fillScreen(TFTUI::BG);
  TFTUI::heading("COURSE CHALLENGE");
  if (page == ChallengeMenu) {
    TFTUI::row(57, "New course", nullptr, !enterCode);
    TFTUI::row(82, "Enter code", nullptr, enterCode);
    TFTUI::center(105, "Same route and car on every console", TFTUI::MUTED, nullptr);
    TFTUI::footer("A: OPEN   B: BACK");
    return;
  }

  for (uint8_t i = 0; i < CodeLength; ++i) {
    constexpr int Width = 30;
    const int x = 15 + i * 36;
    const bool active = i == codeDigit;
    c().fillRoundRect(x, 41, Width, 33, 4, TFTUI::PANEL);
    c().drawRoundRect(x, 41, Width, 33, 4, active ? TFTUI::ACCENT : TFTUI::BORDER);
    const char digit[] = {code[i], '\0'};
    TFTUI::text(x + 11, 64, digit, TFTUI::TEXT, &FreeSansBold9pt7b);
  }
  Challenge decoded;
  if (invalidCode) TFTUI::center(92, "Check all six characters", TFTUI::AMBER);
  else if (readCode(code, decoded)) TFTUI::center(92, carSpec(decoded.car).name, TFTUI::TEXT);
  TFTUI::center(110, "L/R: DIGIT   UP/DOWN: CHANGE", TFTUI::MUTED, nullptr);
  TFTUI::footer("A: RACE   B: BACK");
}

void endlessRun(uint32_t now) {
  using namespace SwitchbackApp;
  const Trial &race = endless.car;
  const bool shared = page == ChallengeRun;
  const Camera cam(race);
  const Terrain terrain = endless.terrain();
  const auto &palette = paint(terrain);
  c().fillScreen(palette.ground);
  Scene scene{cam};
  for (int i = 1; i < EndlessRun::PointCount; ++i) {
    const Point p = endless.road[i];
    if (std::fabs(p.y - race.car.y) > 218) continue;
    const uint32_t id = endless.origin / EndlessRun::Segment + i;
    const Point across = roadNormal(endless.road,EndlessRun::PointCount,i,false);
    const float edge = id % 2 ? 65.0f : -65.0f;
    const Terrain roadside = endless.terrainAt(p.y);
    scene.add(Prop::Landmark,p+across*edge, id, roadside);
    if (id % 3 == 0) scene.add(Prop::Landmark,p-across*edge, id+1, roadside);
  }
  road(cam, endless.road, EndlessRun::PointCount, EndlessRun::Width, false, true, palette);
  for (int i = 1; i + 1 < EndlessRun::PointCount; ++i) {
    Puddle pool;
    if (endless.puddleAt(i,pool)) puddle(cam,pool);
  }
  if (endless.wet(race.car)) splash(cam,race,now);
  if (std::fabs(endless.gateY - race.car.y) < 220) {
    const Line gate = endless.checkpointLine();
    stripe(cam,gate,Aqua,true);
    scene.add(Prop::TimeSign,gate.center+Point{gate.half+7,0});
  }
  scene.add(Prop::Car,race.car,carSpec(race.carId).paint,terrain,&race);
  scene.draw();

  char label[22];
  c().fillRect(0, 0, 240, 18, Dark);
  snprintf(label, sizeof(label), "%lu M", static_cast<unsigned long>(endless.metres()));
  TFTUI::small(6, 5, label, White);
  snprintf(label, sizeof(label), "%lu.%lu S", static_cast<unsigned long>(endless.remaining / 1000),
           static_cast<unsigned long>(endless.remaining / 100 % 10));
  const uint16_t timerColor = endless.remaining < 2600 ? 0xFA49 : Aqua;
  TFTUI::small(100, 3, label, timerColor);
  c().drawFastHLine(94, 13, 52, Edge);
  c().drawFastHLine(94, 13, int(52 * endless.remaining / EndlessRun::ClockCap), timerColor);
  TFTUI::small(159, 5, "BOOST", White);
  for (int i = 0; i < 3; ++i) {
    c().drawRect(193 + i * 14, 4, 11, 9, 0x738D);
    if (i < race.charges) c().fillRect(194 + i * 14, 5, 9, 7, Gold);
  }

  c().fillRect(0, 123, 240, 12, Dark);
  if (!race.started) {
    TFTUI::small(6,126,shared ? "A: GAS   CODE" : "A: GAS    CHECKPOINTS ADD TIME",White);
    if (shared) TFTUI::small(94,126,code,Aqua);
  }
  else if (endless.checkpoints && now - checkpointAt < 1100 && endless.lastBonus) {
    snprintf(label, sizeof(label), "+%lu.%lu S", static_cast<unsigned long>(endless.lastBonus / 1000),
             static_cast<unsigned long>(endless.lastBonus / 100 % 10));
    TFTUI::small(6, 126, label, Gold);
  } else {
    snprintf(label, sizeof(label), "BEST %lu M", static_cast<unsigned long>(shared ? challengeBest : distanceRecord));
    TFTUI::small(6, 126, label, Aqua);
  }
  if (race.started) {
    TFTUI::small(100, 126, terrainName(terrain), palette.accent);
    TFTUI::small(184, 126, "DN:PAUSE", White);
  }

  if (paused || race.finished) {
    c().fillRoundRect(32, 36, 176, 72, 6, Dark);
    c().drawRoundRect(32, 36, 176, 72, 6, Aqua);
    TFTUI::center(56, paused ? "PAUSED" : newRecord ? "NEW BEST" : "TIME'S UP", Gold, &FreeSansBold9pt7b);
    if (shared && !paused)
      snprintf(label, sizeof(label), "%lu m  /  %s", static_cast<unsigned long>(endless.metres()), code);
    else snprintf(label, sizeof(label), "%lu m", static_cast<unsigned long>(endless.metres()));
    TFTUI::center(77, label, White);
    if (paused) {
      TFTUI::center(89, "A: RESUME   RIGHT: QUICK", White, nullptr);
      TFTUI::center(99, "UP: RESTART   B: BACK", White, nullptr);
    } else TFTUI::center(94, "A: RACE AGAIN    B: BACK", White, nullptr);
  }
}

bool render(uint32_t now) {
  if(screen!=RACE_SCREEN) return false;
  using namespace SwitchbackApp;
  c().setRotation(flipped ? 2 : 0);
  if (page == GaragePage) { SwitchbackUI::garage(); return true; }
  if (page == ChallengeMenu || page == ChallengeCode) { challengeMenu(); return true; }
  if (page == Endurance || page == ChallengeRun) { endlessRun(now); return true; }
  if (page != TimeTrial && lobby(now)) return true;
  const bool online=page==Wireless;
  const Driver *local=online && match.room.local<MaxRacers ? &match.race.players[match.room.local] : nullptr;
  if (online && !local) return true;
  const Trial &race=online ? (match.room.host ? local->car : match.localView) : trial;
  const auto &track = race.track();
  const auto &palette = paint(track.terrain);
  c().fillScreen(palette.ground);
  const Camera cam(race);
  Scene scene{cam};
  if (track.terrain == Terrain::Rail) scenery(cam);
  else courseScenery(scene, track);
  road(cam,track.cut,track.cutCount,track.cutHalf,false,false,palette);
  road(cam,track.road,track.roadCount,track.half,true,true,palette);
  for (uint8_t i=0;i<track.waterCount;++i) puddle(cam,track.water[i]);
  if (wetAt(track,race.car)) splash(cam,race,now);
  stripe(cam,track.start,White,true);
  const uint16_t gateInk = race.shortcut || (race.checkpoint==1 && race.boostMs) ? Aqua : Gold;
  stripe(cam,track.gate,gateInk);
  const Point across = side(track.gate.direction) * (track.gate.half+1);
  scene.add(Prop::GatePost,track.gate.center-across,gateInk);
  scene.add(Prop::GatePost,track.gate.center+across,gateInk);
  scene.add(Prop::ArrowSign,track.cut[0]+Point{26,-13},race.layout==Layout::TimeTrial && track.terrain!=Terrain::Rail);
  if (track.terrain == Terrain::Rail) {
    line(cam.project({399,521}),cam.project({398,543}),Gold);
    line(cam.project({398,547}),cam.project({409,566}),Gold);
    for(unsigned i=0;i<sizeof(Containers)/sizeof(*Containers);++i) {
      const auto &box=Containers[i];
      scene.add(Prop::Container,{box.x+box.w/2,box.y+box.h/2},i);
    }
  }
  Trial rivalViews[MaxRacers];
  if (online) queueRivals(scene,rivalViews,match,now);
  else if (trial.started && !trial.finished && ghost.view(trial.elapsed, rivalViews[0])) {
    const Point delta = rivalViews[0].car - race.car;
    if (dot(delta, delta) > 36)
      scene.add(Prop::Car, rivalViews[0].car, 0x9DB7, track.terrain, &rivalViews[0]);
  }
  scene.add(Prop::Car,race.car,online?DriverColor[match.room.local]:carSpec(race.carId).paint,track.terrain,&race);
  scene.draw();

  c().fillRect(0,0,240,18,Dark);
  char time[20];
  if (online) {
    snprintf(time,sizeof(time),"LAP %u/2",local->car.laps>=2?2:local->car.laps+1);
    TFTUI::small(6,5,time,DriverColor[match.room.local]);
    timeText(time,local->finishMs ? local->finishMs : match.race.clock);
  } else {
    TFTUI::small(6,5,terrainName(track.terrain),carSpec(race.carId).paint);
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
    TFTUI::center(56,paused?"PAUSED":newRecord?"NEW BEST":"LAP COMPLETE",Gold,&FreeSansBold9pt7b);
    timeText(time,trial.elapsed);
    TFTUI::center(76,time,White);
    if (paused) {
      TFTUI::center(89,"A: RESUME   RIGHT: QUICK",White,nullptr);
      TFTUI::center(99,"UP: RESTART   B: BACK",White,nullptr);
    } else {
      if (newGhost) TFTUI::center(88, "GHOST SAVED", Aqua, nullptr);
      TFTUI::center(newGhost ? 101 : 92, "A: RACE AGAIN    B: BACK", White, nullptr);
    }
  }
  return true;
}
} // namespace SwitchbackUI
