#pragma once
#include "RedlineRelay.h"

namespace RedlineApp {
enum Page:uint8_t { Campaign, Running, Paused, Results };
Page page=Campaign;
Redline::Progress progress;
Redline::Run run;
uint8_t stage=0;
uint32_t frameUs=0;
uint16_t camera=0;
bool lateStart=false, saveFailed=false, best=false, jump=false, grapple=false;
constexpr char SaveKey[]="redlineV1";

void open(uint32_t) {
  progress={};
  if(storageReady&&prefs.getBytesLength(SaveKey)==sizeof(progress)){
    Redline::Progress saved;
    if(prefs.getBytes(SaveKey,&saved,sizeof(saved))==sizeof(saved)&&saved.valid())progress=saved;
  }
  stage=progress.unlocked-1; page=Campaign; saveFailed=false;
  changeScreen(REDLINE_SCREEN);
}

void begin(uint32_t now) {
  run.begin(stage); page=Running; frameUs=micros(); camera=0;
  lateStart=true; best=jump=grapple=false; playSound(Sound::Start,now);
}

void save() {
  saveFailed=!storageReady||prefs.putBytes(SaveKey,&progress,sizeof(progress))!=sizeof(progress);
}
void handle(uint32_t now) {
  if(page==Campaign){
    if(buttons[B].pressed){changeScreen(HOME);return;}
    int change=int(buttons[RIGHT].pressed)-int(buttons[LEFT].pressed)
      +Redline::DistrictSize*(int(buttons[DOWN].pressed)-int(buttons[UP].pressed));
    if(change){
      int next=stage+change;
      stage=next<0?0:next>=progress.unlocked?progress.unlocked-1:next;
      playSound(Sound::Navigate,now);
    }
    if(buttons[A].pressed)begin(now);
    return;
  }
  if(page==Results){
    if(buttons[B].pressed){page=Campaign;return;}
    if(buttons[LEFT].pressed){begin(now);return;}
    if(buttons[A].pressed){
      if(saveFailed)save();
      if(stage+1<progress.unlocked){++stage;begin(now);}
      else page=Campaign;
    }
    return;
  }
  if(page==Paused){
    if(buttons[B].pressed){page=Campaign;return;}
    if(buttons[LEFT].pressed){begin(now);return;}
    if(buttons[A].pressed||buttons[UP].pressed){
      page=Running;frameUs=micros();lateStart=true;playSound(Sound::Resume,now);
    }
    return;
  }
  const uint32_t time=micros();
  if(lateStart){
    frameUs=time;
    if(!buttons[A].held&&!buttons[A].raw)lateStart=false;
    return;
  }
  if(buttons[UP].pressed){page=Paused;jump=grapple=false;playSound(Sound::Pause,now);return;}
  jump|=buttons[A].pressed;grapple|=buttons[B].pressed;
  if(time-frameUs>100000)frameUs=time-100000;
  while(time-frameUs>=16667){
    frameUs+=16667;
    const int8_t direction=int(buttons[RIGHT].held||buttons[RIGHT].pressed)-
      int(buttons[LEFT].held||buttons[LEFT].pressed);
    const bool gripping=run.grip!=0, standing=run.grounded;
    run.step({direction,jump,buttons[A].held,buttons[DOWN].held,grapple});
    jump=grapple=false;
    const int target=run.x/Redline::Unit-67;
    camera=Redline::Run::approach(camera,target>=0?target:0,8);
    if(run.died){camera=target>=0?target:0;playSound(Sound::Hurt,now);}
    else if(run.marker)playSound(Sound::Target,now);
    else if(run.grip&&!gripping)playSound(Sound::RaceBoost,now);
    else if(standing&&run.vy<-80)playSound(Sound::Bounce,now);
    if(run.done){
      best=progress.record(stage,run.ticks);
      if(best||saveFailed)save();
      page=Results;playSound(Sound::Win,now);break;
    }
  }
}
}
