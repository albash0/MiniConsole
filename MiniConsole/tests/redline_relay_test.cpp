#include "../RedlineRelay.h"
#include <cassert>
#include <cstdio>
using namespace Redline;
bool segment(Run &start, int section) {
  const auto &f=feature(start.stage,section);
  const int jump=f.gapFrom==Missing?-1:f.gapFrom;
  bool found=false;
  Run best;
  for(int j=0;j<11;++j)for(int g=0;g<15;++g){
    Run attempt=start;
    bool jumped=false,grappled=false;
    const int J=j==0?-1:jump-(j-1)*4;
    const int G=g==0?-1:f.anchor-12-(g-1)*5;
    for(int n=0;n<240;++n){
      int offset=attempt.x/Unit-section*Segment;
      bool jumpNow=!jumped&&jump>=0&&J>=0&&offset>=J;
      bool gripNow=!grappled&&f.anchor!=Missing&&G>=0&&offset>=G;
      attempt.step({1,jumpNow,jumped||jumpNow,f.archFrom!=Missing&&offset>=f.archFrom-18&&offset<f.archTo+6,gripNow});
      jumped|=jumpNow;grappled|=gripNow;
      if(attempt.died)break;
      if(attempt.done||attempt.x/Unit>=(section+1)*Segment){
        const int rank=attempt.ticks+(attempt.grounded?0:75)+(attempt.spent?100:0);
        const int incumbent=best.ticks+(best.grounded?0:75)+(best.spent?100:0);
        if(!found||rank<incumbent){found=true;best=attempt;}
        break;
      }
    }
  }
  if(found)start=best;
  return found;
}
int main(){
  Progress campaign;
  assert(campaign.valid()&&campaign.unlocked==1);
  for(int stage=0;stage<StageCount;++stage){
    Run run;run.begin(stage);
    for(int s=0;s<Sections&&!run.done;++s)assert(segment(run,s));
    assert(run.done&&run.x/Unit>=Finish&&run.retries==0&&run.checkpoint==18);
    assert(campaign.record(stage,run.ticks)&&campaign.valid());
    assert(!campaign.record(stage,run.ticks+1)&&Progress::medal(stage,run.ticks)>=2);
  }
  assert(campaign.unlocked==StageCount&&!campaign.record(StageCount,1400));
  Progress corrupted=campaign;corrupted.best[2]=0;assert(!corrupted.valid());
  Run run;
  run.begin(StageCount-1);
  run.checkpoint=12;run.x=(12*Segment+87)*Unit;run.y=145*Unit;run.grounded=false;
  run.step({});assert(run.died&&run.retries==1&&run.recovery==18);
  assert(run.x==(12*Segment+20)*Unit&&run.y==Ground*Unit&&run.surge<run.x);
  for(int i=0;i<18;++i)run.step({});
  assert(!run.recovery&&run.y==Ground*Unit&&run.checkpoint==12);
  puts("Redline Relay: all 18 stages complete with normal inputs, checkpoint retry, medals and saved progression passed.");
}
