#include "../MiniConsole.ino"
#include <cassert>

static void key(Key k){
  for(auto &b:buttons)b={};
  buttons[k].pressed=true;
  handleInput(clockNow+=20);
  render(clockNow);
  buttons[k]={};
}
void saves(){
  Preferences::flash.clear();setup();
  menuItem=SNAKE;startGame(900);clockNow=1000;key(A);
  assert(pauseSaved);auto snake=Preferences::flash.at("miniconsole/suspend");
  key(RIGHT);assert(QuickPanel::visible);key(LEFT);assert(TFTDisplayOptions::brightness==90);
  key(DOWN);key(A);assert(soundMuted);key(B);assert(!QuickPanel::visible&&screen==PAUSED);key(B);
  menuItem=BLOCKS;startBlocks(1300);blocks.score=789;clockNow=1400;
  Preferences::failNextWrite=true;key(A);assert(!pauseSaved && Preferences::flash.at("miniconsole/suspend")==snake);
  key(A);key(A);assert(pauseSaved);key(B);
  setup();assert(screen==HOME);SaveBrowser::open();assert(SaveBrowser::count==2);key(A);
  assert(screen==PLAYING&&menuItem==SNAKE);setup();assert(screen==CONTINUE_PROMPT && menuItem==SNAKE);
  key(A);key(A);key(B);SaveBrowser::open();assert(SaveBrowser::count==2);key(DOWN);key(A);
  assert(menuItem==BLOCKS && blocks.score==789);key(A);key(B);
  for(int id:{int(BREAKOUT),int(INVADERS),int(SOKOBAN),int(MOTORWAYS),int(PINE_DIVIDE)}){
    menuItem=id;startSelectedGame(clockNow);
    assert(saveCheckpoint(clockNow));
    changeScreen(HOME);
  }
  SaveBrowser::open();assert(SaveBrowser::count==7);
  for(int i=0;i<7;i++)assert(loadGameSave(checkpointId(SaveBrowser::ids[i])));
  auto visible=visibleGames;visibleGames &= ~(1<<SNAKE); SaveBrowser::open();assert(SaveBrowser::count==6);
  visibleGames=visible;menuItem=SNAKE;clearCheckpoint();SaveBrowser::open();assert(SaveBrowser::count==6);
  assert(!loadGameSave(SNAKE) && loadGameSave(BLOCKS));
}
void stats(){
  Preferences::flash.clear();setup();menuItem=SNAKE;startGame(0);
  PlayStats::load(0xfffffe00); PlayStats::service(0xfffffe00);PlayStats::service(488);
  assert(PlayStats::data.seconds[0]==1);
  changeScreen(PAUSED);PlayStats::service(1488);PlayStats::service(45100);
  PlayStats::load(45100);assert(PlayStats::total()==2);
  menuItem=BLOCKS;battleMode=true;battle.phase=BlockBattle::ENDED;battle.outcome=BlockBattle::WIN;
  changeScreen(BLOCKS_OVER);PlayStats::service(46000);PlayStats::service(48000);assert(PlayStats::data.wins==1);
  battleMode=false;changeScreen(HOME);PlayStats::service(49000);PlayStats::load(49100);
  assert(PlayStats::data.wins==1 && (PlayStats::data.badges&4));
  changeScreen(STATISTICS);for(int i=0;i<8;i++){key(RIGHT);key(DOWN);}
  key(B);assert(screen==SYSTEM_MENU);
}
uint8_t mac[5][6]={{0},{1},{2},{3},{4}};
void transfer(Together::Session &from,Together::Session &to,int src,uint32_t now){
  uint8_t p[240];from.write(p);assert(to.receive(mac[src],p,sizeof(p),-57,now));
  assert(!to.receive(mac[src],p,sizeof(p),-57,now+1));
}
void groups(int n){
  using namespace TogetherApp;
  Together::Session peers[5];auto &h=group;
  h.open(true,500,"Host",15,0);
  for(int i=1;i<n;++i)peers[i].open(false,500+i,"Guest",15,0);
  uint32_t now=40;
  auto sync=[&]{
    for(int i=1;i<n;++i){transfer(h,peers[i],0,now);transfer(peers[i],h,i,now+1);}
    h.update(now+2);now+=90;
  };
  sync();sync();
  assert(h.room.players()==n && h.common==15);
  uint32_t token=900;
  for(uint8_t id=0;id<Together::Count;++id){
    h.choice=id;h.option=id==0?2:0;
    sync();
    for(int i=1;i<n;++i){peers[i].vote=1;if(!peers[i].room.localReady)peers[i].room.action(now);}
    sync();assert(h.votes[1]==1&&h.room.canStart());
    if(n>Together::Limit[id]){assert(!h.start(token,now));continue;}
    assert(h.start(++token,now));sync();assert(peers[1].room.phase==ConsoleRoom::Playing);
    enterGame(now);assert(activeSeed==token);
    uint8_t packet[240];
    if(id==Together::Race){
      Switchback::RaceSession client;client.open(false,501,"Guest",now);
      client.courseId=Switchback::CourseId::Floodway;
      memcpy(client.room.magic,Switchback::CourseSignature,4);
      peers[1].bind(client.room,now);
      auto &host=SwitchbackApp::match;
      for(int i=0;i<35;++i){
        now+=100;client.write(packet);assert(host.receive(mac[1],packet,240,now));
        for(int j=2;j<n;j++)host.room.seats[j].heard=now;
        host.update(now);host.write(packet);assert(client.receive(mac[0],packet,240,now));
      }
      assert(client.room.phase==ConsoleRoom::Playing && client.race.active==((1<<n)-1));
    }else if(id==Together::Cards){
      SalvageLink::Session client;client.open(false,501,"Guest",now);peers[1].bind(client.link,now);
      auto &host=SalvageApp::network;
      now+=3100;for(int j=1;j<n;j++)host.link.seats[j].heard=now;
      host.update(now);host.write(packet);assert(client.receive(mac[0],packet,240,now));
      assert(client.game.players==n&&client.link.phase==ConsoleRoom::Playing);
    }else if(id==Together::Partners){
      PocketPartners::Session client;client.open(false,501,0,now,0,"Guest");peers[1].bind(client.link,now);
      now+=3100;for(int j=1;j<n;j++)partners.link.seats[j].heard=now;
      partners.update(now);partners.write(packet);assert(client.receive(mac[0],packet,240,now));
      assert(client.started&&client.game.playerCount==n);
    }else{
      BlockBattle::Match client;client.open(false,501,token,now);
      client.session=token;client.phase=BlockBattle::LOBBY;client.ready=client.paired=true;client.peerNonce=500;
      for(int i=0;i<35;i++){
        now+=100;
        assert(battle.receive(mac[1],client.packet(now),now));battle.tick(now);
        assert(client.receive(mac[0],battle.packet(now),now));client.tick(now);
      }
      assert(client.phase==BlockBattle::RUNNING && battle.seed==client.seed);
    }
    h.score(2);peers[1].back();sync();sync();
    assert(h.room.phase==ConsoleRoom::Lobby && peers[1].wins[1]==id+1 && !peers[1].returning);
    assert(h.room.ready==1 && h.room.players()==n);
  }
  peers[1].installed=2;sync();h.choice=Together::Race;assert(!h.allowed());
  h.room.remove(1);h.update(now);
  if(n>2){ConsoleRoom::Room game;game.open(true,500,"Host",now,"TEST");h.seed=800;h.bind(game,now);assert(game.seats[1].token==502);}
  exitHub();
}
void integratedLobby(){
  using namespace TogetherApp;
  Preferences::flash.clear();setup();clockNow=100;
  changeScreen(SYSTEM_MENU);systemItem=SYSTEM_HUB;key(A);hosting=true;key(A);
  assert(screen==GROUP_SCREEN&&BattleRadio::control&&BattleRadio::running);
  Together::Session other;other.open(false,799,"Charlie",15,clockNow);
  other.personal[1]=12345;
  auto pump=[&]{
    clockNow+=150;
    transfer(group,other,0,clockNow);
    BattleRadio::Message m{};m.length=240;memcpy(m.mac,mac[1],6);
    other.write(m.data);frameAt=clockNow;
    assert(BattleRadio::control(m));
    service(clockNow);PlayStats::service(clockNow);
  };
  pump();pump();pump();
  assert(PlayStats::data.rivals[1]==12345 && !strcmp(PlayStats::data.leaders[1],"Charlie"));
  other.room.action(clockNow);pump();assert(group.room.canStart());
  key(RIGHT);assert(group.choice==Together::Cards&&!group.room.canStart());
  pump();pump();assert(!other.room.localReady);
  other.room.action(clockNow);pump();key(A);service(clockNow);
  assert(activeSeed && screen==SALVAGE_SCREEN&&SalvageApp::network.link.players()==2);
  pump();other.back();pump();pump();
  assert(screen==GROUP_SCREEN && !activeSeed && group.room.players()==2 && !other.returning);
  key(B);service(clockNow+600);assert(!BattleRadio::control&&!BattleRadio::running&&screen==HOME);
  Together::Session host,guest;
  host.open(true,20,"A",15,0);guest.open(false,25,"B",15,0);
  transfer(host,guest,0,10);transfer(guest,host,1,11);transfer(host,guest,0,20);
  guest.room.action(30);transfer(guest,host,1,40);host.update(42);
  assert(!host.start(900,2000)); // a disconnected player cannot silently start a game
  transfer(guest,host,1,2080);host.update(2100);
  assert(host.start(900,2100));transfer(host,guest,0,2200);
  host.update(4000);assert(host.room.frozen);
  transfer(guest,host,1,4500);host.update(4600);assert(!host.room.frozen);
  host.update(22000);assert(host.room.phase==ConsoleRoom::Lobby);
  host.update(22100);assert(host.room.players()==1);
}
int main(){
  saves();stats();integratedLobby();
  for(int n=2;n<=5;++n)groups(n);
  puts("v5: seven independent saves, wake, quick panel, statistics, party handoffs, votes and 2-5 seat limits passed.");
}
