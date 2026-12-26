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
    if(target+1<points.size() && length(points[target]-trial.car)<(useCut&&target<5?9:15))
      ++target;
    Point offset=points[target]-trial.car;
    float error=angle(std::atan2(offset.x,-offset.y)-trial.heading);
    const int steer=error>0.075f?1:error<-0.075f?-1:0;
    const bool boost=useCut && trial.checkpoint==1 && trial.car.x>=193 &&
      trial.car.x<Gate.x && trial.car.y<183 && trial.car.y>159 &&
      std::fabs(angle(trial.heading-1.57f))<0.35f && !trial.shortcut;
    // Carry more speed out of the opening turn now that the shoulder no
    // longer dumps speed as soon as the tires cross the edge.
    const bool approach=useCut&&target>=1&&target<=5&&trial.car.y<325;
    const bool brake=(std::fabs(error)>0.58f && trial.speed>58 || approach&&trial.speed>116) && !boost;
    const bool gas=boost || (std::fabs(error)<0.35f && (!approach || trial.speed<112)) || trial.speed<38;
    trial.step({steer,gas,boost,brake});
  }
  assert(trial.finished && trial.checkpoint==3 && trial.rewarded);
  return trial;
}

int main() {
  Trial idle;
  for(int i=0;i<100;++i) idle.step({});
  assert(!idle.started && idle.elapsed==0 && idle.charges==1);
  idle.heading=idle.travel=3.14159265f;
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
  locked.heading=locked.travel=1.57079632f;
  for(int i=0;i<100;++i) locked.step({0,true,false});
  assert(locked.car.x<Gate.x && !locked.shortcut && locked.bumpMs);
  locked.step({0,true,true});
  for(int i=0;i<50;++i) locked.step({0,true,false});
  assert(locked.shortcut && locked.car.x>Gate.x && locked.charges==0);

  Trial regular, drift, coastingDrift, straightBrake;
  regular.speed=drift.speed=coastingDrift.speed=straightBrake.speed=TopSpeed;
  for(int i=0;i<13;++i) {
    regular.step({1,true,false,false});
    drift.step({1,true,false,true});
    coastingDrift.step({1,false,false,true});
    straightBrake.step({0,true,false,true});
  }
  assert(drift.drifting && drift.speed<regular.speed && drift.heading>regular.heading);
  assert(!straightBrake.drifting && !straightBrake.bumpMs && !drift.bumpMs);
  assert(TopSpeed-drift.speed < 0.35f*(TopSpeed-straightBrake.speed));
  assert(coastingDrift.drifting && !coastingDrift.bumpMs && coastingDrift.speed<drift.speed);
  assert(TopSpeed-coastingDrift.speed < 0.65f*(TopSpeed-straightBrake.speed));
  assert(drift.heading>0.40f && drift.heading<0.43f);
  assert(std::fabs(angle(drift.heading-drift.travel))>0.1f);
  for(int i=0;i<24;++i) drift.step({0,true,false,false});
  assert(!drift.drifting && std::fabs(angle(drift.heading-drift.travel))<0.02f);

  // Test clean turns away from the wall. The same input turns the body
  // promptly at both speeds, with more sideways carry at full throttle.
  Trial slowTurn, fastTurn, leftTurn;
  slowTurn.car=fastTurn.car={130,620};
  leftTurn.car={150,620};
  slowTurn.speed=40;
  fastTurn.speed=leftTurn.speed=TopSpeed;
  for(int i=0;i<14;++i) {
    slowTurn.step({1,true});
    fastTurn.step({1,true});
    leftTurn.step({-1,true});
  }
  const float fastSlip=angle(fastTurn.heading-fastTurn.travel);
  assert(!slowTurn.bumpMs && !fastTurn.bumpMs && !leftTurn.bumpMs);
  assert(fastTurn.heading>0.25f && fastTurn.heading<0.29f);
  assert(std::fabs(fastTurn.heading-slowTurn.heading)<0.001f);
  assert(fastSlip>0.1f && fastSlip<0.2f);
  assert(fastSlip>1.5f*angle(slowTurn.heading-slowTurn.travel));
  assert(std::fabs(fastSlip+angle(leftTurn.heading-leftTurn.travel))<0.001f);
  assert(fastTurn.speed==TopSpeed && !fastTurn.drifting);
  for(int i=0;i<20;++i) fastTurn.step({0,true});
  assert(!fastTurn.bumpMs && std::fabs(angle(fastTurn.heading-fastTurn.travel))<0.02f);

  Trial pacing;
  pacing.car={140,650};
  for(int i=0;i<80;++i) pacing.step({0,true,false});
  assert(pacing.speed==TopSpeed);
  pacing.step({0,true,true});
  for(int i=0;i<30;++i) pacing.step({0,true,false});
  assert(pacing.speed==BoostTopSpeed && pacing.charges==0);
  pacing.boostMs=0;
  pacing.step({0,true,false});
  assert(pacing.speed>TopSpeed && pacing.speed<BoostTopSpeed);

  Trial main=driveLap(false), cut=driveLap(true);
  assert(!main.shortcut && cut.shortcut);
  assert(main.elapsed>=10000 && main.elapsed<19000 && cut.elapsed<main.elapsed);
  std::printf("Rail Yard replay: main %lu ms, shortcut %lu ms. Directional checkpoints, boost lock and clean corner pass.\n",
      (unsigned long)main.elapsed,(unsigned long)cut.elapsed);
}
