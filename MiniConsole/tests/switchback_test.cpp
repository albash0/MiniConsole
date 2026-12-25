#include "../SwitchbackSprint.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace Switchback;

// A steering replay uses the same throttle and turn inputs as the handheld.
static Trial driveLap(bool useCut) {
  Trial trial;
  std::vector<Point> points={Main[1],{140,247}};
  if(useCut) for(Point p : Shortcut) points.push_back(p);
  else for(int i=2;i<8;++i) points.push_back(Main[i]);
  for(int i=8;i<MainCount;++i) points.push_back(Main[i]);
  points.push_back(Main[0]);
  points.push_back({140,470});

  size_t target=0;
  for(int i=0;i<2400&&!trial.finished;++i) {
    if(target+1<points.size() && length(points[target]-trial.car)<(useCut&&target<5?8:15))
      ++target;
    Point offset=points[target]-trial.car;
    float error=angle(std::atan2(offset.x,-offset.y)-trial.heading);
    const int steer=error>0.045f?1:error<-0.045f?-1:0;
    const bool boost=useCut && trial.checkpoint==1 && trial.car.x>=200 &&
      trial.car.x<Gate.x && trial.car.y<185 && trial.car.y>157 && !trial.shortcut;
    trial.step({steer,std::fabs(error)<0.45f||trial.speed<30,boost});
  }
  assert(trial.finished && trial.checkpoint==3 && trial.rewarded);
  return trial;
}

int main() {
  Trial idle;
  for(int i=0;i<100;++i) idle.step({});
  assert(!idle.started && idle.elapsed==0 && idle.charges==1);
  idle.heading=3.14159265f;
  idle.car={140,539};
  idle.speed=80;
  idle.step({0,true,false});
  assert(!idle.started);

  Trial invalid;
  invalid.car={140,540.2f};
  invalid.started=true;
  invalid.speed=70;
  invalid.step({0,true,false});
  assert(!invalid.finished && invalid.checkpoint==0);

  Trial locked;
  locked.started=true;
  locked.checkpoint=1;
  locked.car={208,173};
  locked.heading=1.57079632f;
  for(int i=0;i<100;++i) locked.step({0,true,false});
  assert(locked.car.x<Gate.x && !locked.shortcut && locked.bumpMs);
  locked.step({0,true,true});
  for(int i=0;i<50;++i) locked.step({0,true,false});
  assert(locked.shortcut && locked.car.x>Gate.x && locked.charges==0);

  Trial main=driveLap(false), cut=driveLap(true);
  assert(!main.shortcut && cut.shortcut);
  assert(main.elapsed>=25000 && main.elapsed<35000 && cut.elapsed<main.elapsed);
  std::printf("Rail Yard replay: main %lu ms, shortcut %lu ms. Directional checkpoints, boost lock and clean corner pass.\n",
      (unsigned long)main.elapsed,(unsigned long)cut.elapsed);
}
