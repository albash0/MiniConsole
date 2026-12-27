#include "../MiniConsole.ino"
#include <cassert>
#include <cstdio>

void input(Key key=KEY_COUNT,unsigned ms=20){
  for(auto &button:buttons)button={};
  if(key<KEY_COUNT)buttons[key].pressed=true;
  clockNow+=ms;
  handleInput(clockNow);render(clockNow);
}

int main(){
  Preferences::flash.clear();setup();
  assert(gameVisible(FUSE_YARD)&&gameVisible(REDLINE_RELAY));
  assert(TFTLibrary::slot(FUSE_YARD)==9&&TFTLibrary::slot(REDLINE_RELAY)==14);
  menuItem=FUSE_YARD;startSelectedGame(clockNow);render(clockNow);
  assert(screen==FUSE_SCREEN&&FuseYardApp::page==FuseYardApp::Menu);
  input(A);assert(FuseYardApp::page==FuseYardApp::Solo);
  input(A,50);assert(FuseYardApp::yard.chargeAt(FuseYard::Start[0])>=0);
  input(LEFT,50);assert(FuseYardApp::yard.people[0].tile==FuseYard::Start[0]-1);
  FuseYardApp::yard.finished=true;render(clockNow);input(A);
  assert(!FuseYardApp::yard.finished&&FuseYardApp::yard.round==1);
  input(B);buttons[B].held=true;buttons[B].heldAt=clockNow;clockNow+=700;
  handleInput(clockNow);assert(FuseYardApp::page==FuseYardApp::Menu);
  input(B);assert(screen==HOME);

  menuItem=REDLINE_RELAY;startSelectedGame(clockNow);render(clockNow);
  assert(screen==REDLINE_SCREEN&&RedlineApp::page==RedlineApp::Campaign);
  input(A);input();assert(RedlineApp::page==RedlineApp::Running);
  const auto start=RedlineApp::run.x;
  input(RIGHT,60);assert(RedlineApp::run.x>start);
  input(UP);assert(RedlineApp::page==RedlineApp::Paused);
  input(A);input();assert(RedlineApp::page==RedlineApp::Running);
  PlayStats::service(clockNow);PlayStats::service(clockNow+1200);
  assert(PlayStats::playtime(TFTLibrary::slot(REDLINE_RELAY))>=1);
  RedlineApp::run.x=Redline::Finish*Redline::Unit;
  input(RIGHT,40);assert(RedlineApp::page==RedlineApp::Results);
  input(B);input(B);assert(screen==HOME);
  setup();menuItem=REDLINE_RELAY;startSelectedGame(clockNow);
  assert(RedlineApp::progress.unlocked==2&&RedlineApp::progress.best[0]>0&&RedlineApp::stage==1);
  testWebPresetData[0]=42;
  testWebPresetData[4]=1<<SNAKE;
  testWebPresetData[5]=FUSE_MASK>>8;
  testWebPresetData[6]=1|128;
  setup();assert(gameVisible(FUSE_YARD)&&!gameVisible(REDLINE_RELAY));
  for(int i=0;i<6;++i){PlayStats::page=i;changeScreen(STATISTICS);render(clockNow);}
  puts("TFT rail games: launcher, Fuse Yard input and restart, Redline pause/progress, stats and installer visibility passed.");
}
