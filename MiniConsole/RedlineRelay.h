#pragma once
#include <stdint.h>

namespace Redline {
constexpr int Unit=64, Segment=168, Sections=24, Finish=Segment*Sections-20, Ground=107;
constexpr uint8_t DistrictSize=6, StageCount=18, SaveVersion=1;
constexpr int MaxTicks=36000;
struct Stage { const char *name; const char *track; uint16_t gold; };
// A track is read from left to right. Every 6th segment starts with
// a safe checkpoint approach, regardless of that segment's feature.
constexpr Stage Stages[StageCount]={
  {"Signal School","..a.ba..a.ab..ba.a..b.a.",1620},
  {"Market Roofs",".ba.cabd..a.cb.ad.bcd.a.",1560},
  {"Tin Viaduct","..cad.be.a.b.dba.cb.adb.",1520},
  {"Switch House",".dc.aeba.bcd.cae.da.bca.",1470},
  {"Cable Alley",".caeb.dab.eb.cbe.bdaecb.",1420},
  {"Last Train",".cea.dbadc.e.bca.ebd.ac.",1370},
  {"Salt Piers",".eabf.befa.b.dce.bdfcae.",1500},
  {"Tide Locks",".fabc.eh.aed.fba.gbcfe..",1460},
  {"Anchor Works",".egca.bhf.ea.gdcb.fheab.",1430},
  {"Flood Wall",".fdb.egace.h.adbhe.ched.",1380},
  {"Ferry Break",".hgac.befa.h.dgbc.agehb.",1340},
  {"Storm Span",".ecgh.dbee.g.hbef.cghae.",1290},
  {"Cinder Rise",".icdh.bjca.g.idhb.jeaca.",1420},
  {"Furnace Belt",".jeic.fgba.i.ecjh.dhjbe.",1380},
  {"Ash Junction",".idhf.ejbj.c.hgif.aeihj.",1340},
  {"Overhead Burn",".jage.ihbg.d.fije.hgjif.",1300},
  {"Black Signal",".ighj.fcih.e.jifh.gjhei.",1240},
  {"Final Relay",".jige.hfjb.i.hgjf.ijghj.",1190},
};
constexpr bool validTracks() {
  for(const auto &stage:Stages)for(int i=0;i<=Sections;++i){
    char cell=stage.track[i];
    if(i==Sections){if(cell)return false;}
    else if(cell!='.'&&(cell<'a'||cell>'j'))return false;
  }
  return true;
}
static_assert(validTracks(),"Every campaign stage needs a complete track");

struct Feature {
  static constexpr uint8_t Missing=255;
  uint8_t gapFrom=Missing,gapTo=Missing,deckFrom=Missing,deckTo=Missing,deckY=Missing,
    archFrom=Missing,archTo=Missing,anchor=Missing,anchorY=Missing;
};
constexpr uint8_t Missing=Feature::Missing;
constexpr Feature Features[]={
  {},
  {70,120},
  {Missing,Missing,Missing,Missing,Missing,68,107,Missing,Missing},
  {73,147,58,103,80,Missing,Missing,105,54},
  {Missing,Missing,68,132,76,72,105,Missing,Missing},
  {64,144,Missing,Missing,Missing,Missing,Missing,101,57},
  {85,139,61,127,76,Missing,Missing,Missing,Missing},
  {71,154,Missing,Missing,Missing,Missing,Missing,113,51},
  {88,143,60,122,72,Missing,Missing,115,47},
  {97,154,Missing,Missing,Missing,51,76,113,56},
  {70,154,58,103,70,Missing,Missing,119,43},
};

const Feature &feature(uint8_t stage,int section) {
  if(section<0||section>=Sections)return Features[0];
  const char spec=Stages[stage].track[section];
  return Features[spec=='.'?0:1+spec-'a'];
}

struct Input { int8_t axis=0; bool jump=false, hold=false, slide=false, grapple=false; };
struct Run {
  int32_t x=20*Unit,y=Ground*Unit,surge=-125*Unit;
  int16_t vx=0,vy=0;
  uint16_t ticks=0, retries=0;
  uint8_t stage=0, checkpoint=0, recovery=0, grip=0, coyote=4;
  bool grounded=true, sliding=false, spent=false, done=false, died=false, marker=false;

  static int approach(int value,int target,int amount) {
    if(value<target)return value+amount>target?target:value+amount;
    return value-amount<target?target:value-amount;
  }
  void begin(uint8_t level) { *this=Run{};stage=level<StageCount?level:0; }
  void retry() {
    x=(checkpoint*Segment+20)*Unit;
    y=Ground*Unit; vx=0; vy=0; grip=0; coyote=4;
    surge=x-145*Unit; recovery=18;
    grounded=true; sliding=false; spent=false; died=true;
    if(retries<999)++retries;
    ticks=ticks>MaxTicks-120?MaxTicks:ticks+120;
  }
  int floor(int at)const {
    const int section=at/Segment, offset=at%Segment;
    const auto &f=feature(stage,section);
    return offset>=f.gapFrom&&offset<f.gapTo?163:Ground;
  }
  void step(Input in) {
    died=marker=false;
    if(done)return;
    if(recovery){--recovery;return;}
    if(ticks<MaxTicks)++ticks;
    const int speed=stage/6;
    const int section=x/(Segment*Unit), offset=(x/Unit)%Segment;
    if(section>checkpoint&&section<Sections&&section%6==0&&offset>=20&&offset<=53&&grounded){
      checkpoint=section;marker=true;
    }
    if(in.grapple&&!spent){
      for(int candidate=section;candidate<=section+1;++candidate){
        const auto &f=feature(stage,candidate);
        if(f.anchor==Feature::Missing)continue;
        const int ahead=(candidate*Segment+f.anchor)*Unit-x;
        if(ahead<-12*Unit||ahead>112*Unit||y-f.anchorY*Unit<10*Unit)continue;
        vx=vx<225?225:vx;
        vy=-245; grip=17; spent=true; grounded=false; coyote=0;
        break;
      }
    }
    sliding=in.slide&&grounded&&(vx>=64||vx<=-64);
    const int target=in.axis*(sliding?237:196);
    if(!grip){
      if(in.axis)vx=approach(vx,target,grounded?14:8);
      else vx=approach(vx,0,grounded?(sliding?3:13):3);
    }else {
      --grip;
      vx=approach(vx,264,8);
    }
    if(grounded)coyote=4;
    if(in.jump&&coyote){
      vy=sliding?-232:-268;
      grounded=false;sliding=false;coyote=0;
    }else if(!grounded&&coyote)--coyote;
    if(!grounded)vy=approach(vy,420,grip?9:in.hold&&vy<0?12:22);
    const int32_t previousY=y;
    x+=vx;
    if(x<8*Unit)x=8*Unit;
    y+=vy;
    const int pixel=x/Unit, base=floor(pixel)*Unit;
    int surface=base;
    const auto &f=feature(stage,pixel/Segment);
    const int local=pixel%Segment;
    if(local>=f.deckFrom&&local<f.deckTo&&previousY<=f.deckY*Unit)surface=f.deckY*Unit;
    if(vy>=0&&y>=surface&&previousY<=surface){
      y=surface;vy=0;grounded=true;spent=false;grip=0;
    }else {
      if(grounded)vy=20;
      grounded=false;
    }
    if(local+3>=f.archFrom&&local-3<f.archTo&&y>(Ground-32)*Unit&&
        y-(sliding?6:14)*Unit<(Ground-8)*Unit){
      retry();return;
    }
    // The lead opens as you gain speed, but even the easy districts catch a stopped runner.
    surge+=94+speed*11+(stage%6)*3;
    if(surge<x-270*Unit)surge=x-270*Unit;
    if(y>139*Unit||surge>x-5*Unit){retry();return;}
    if(pixel>=Finish)done=true;
  }
};

struct Progress {
  uint8_t version=SaveVersion, unlocked=1;
  uint16_t best[StageCount]{};

  bool valid()const {
    if(version!=SaveVersion||unlocked<1||unlocked>StageCount)return false;
    for(int i=0;i<StageCount;++i){
      if(best[i]>MaxTicks||(i<unlocked-1&&!best[i])||(i>=unlocked&&best[i]))return false;
    }
    return true;
  }
  bool record(uint8_t stage,uint16_t elapsed) {
    if(stage>=unlocked||!elapsed||elapsed>MaxTicks)return false;
    if(best[stage]&&best[stage]<=elapsed)return false;
    best[stage]=elapsed;
    if(stage+1==unlocked&&unlocked<StageCount)++unlocked;
    return true;
  }
  static uint8_t medal(uint8_t stage,uint16_t time) {
    if(!time)return 0;
    const uint16_t gold=Stages[stage].gold;
    return time<=gold?3:time<=gold+360?2:1;
  }
};
}
