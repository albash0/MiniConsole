#include "../MiniConsole.ino"
#include <cassert>
#include <cstdio>

int main() {
  setup();
  menuItem=SWITCHBACK;
  changeScreen(HOME);
  buttons[A].pressed=true;
  handleInput(1);
  buttons[A]=Button{};
  handleInput(2);
  assert(screen==RACE_SCREEN && SwitchbackApp::page==SwitchbackApp::Choose);
  buttons[A].pressed=true;
  handleInput(3);
  buttons[A]=Button{};
  assert(SwitchbackApp::page==SwitchbackApp::TimeTrial);
  render(2);
  assert(oled.nativeCanvas().getPixel(0,0)==SwitchbackUI::Dark);

  buttons[A].held=true;
  for(uint32_t now=18;now<900;now+=16) handleInput(now);
  assert(SwitchbackApp::trial.started);
  buttons[UP].pressed=true;
  handleInput(900);
  buttons[UP]=Button{};
  auto elapsed=SwitchbackApp::trial.elapsed;
  handleInput(1250);
  assert(SwitchbackApp::paused && SwitchbackApp::trial.elapsed==elapsed);
  buttons[DOWN].pressed=true;
  handleInput(1260);
  buttons[DOWN]=Button{};
  assert(!SwitchbackApp::paused && !SwitchbackApp::trial.started);

  auto &trial=SwitchbackApp::trial;
  trial.car={140,540.2f};
  trial.started=true;
  trial.checkpoint=3;
  trial.elapsed=25500;
  trial.speed=80;
  handleInput(1276);
  assert(trial.finished && prefs.getUInt(SwitchbackApp::RecordKey,0)==25516);
  buttons[B].pressed=true;
  handleInput(1290);
  assert(SwitchbackApp::page==SwitchbackApp::Choose);
  buttons[B].pressed=false;
  buttons[A].pressed=true;
  handleInput(1300);
  assert(SwitchbackApp::record==25516 && !trial.finished);
  buttons[A]=Button{};
  buttons[UP].pressed=true;
  handleInput(1310);
  buttons[UP]=Button{};
  buttons[B].pressed=true;
  handleInput(1320);
  buttons[B]=Button{};
  buttons[DOWN].pressed=true;
  handleInput(1330);
  buttons[DOWN]=Button{};
  buttons[A].pressed=true;
  handleInput(1340);
  buttons[A]=Button{};
  assert(SwitchbackApp::page==SwitchbackApp::Wireless && BattleRadio::running);

  auto &host=SwitchbackApp::match;
  Switchback::RaceSession guest;
  guest.open(false,773,"Guest",1340);
  const uint8_t hostMac[]={2,0,0,0,0,1},guestMac[]={2,0,0,0,0,2};
  uint8_t packet[Switchback::RacePacketSize];
  auto exchange=[&](uint32_t time){
    host.write(packet);
    assert(guest.receive(hostMac,packet,sizeof(packet),time));
    guest.write(packet);
    assert(host.receive(guestMac,packet,sizeof(packet),time));
  };
  exchange(1350);
  exchange(1360);
  guest.room.action(1370);
  exchange(1375);
  buttons[A].pressed=true;
  handleInput(1380);
  buttons[A]=Button{};
  assert(host.room.phase==ConsoleRoom::Countdown);
  render(1380);
  exchange(4350);
  handleInput(4400);
  assert(host.room.phase==ConsoleRoom::Playing);
  render(4400);

  host.race.clock=60000;
  host.race.done=true;
  for(uint8_t i=0;i<2;++i){
    auto &driver=host.race.players[i];
    driver.finishMs=57900+i*1250;
    driver.place=i+1;
    driver.car.finished=true;
    driver.car.laps=2;
  }
  host.race.finishCount=2;
  handleInput(4440);
  assert(host.room.phase==ConsoleRoom::Finished);
  render(4440);
  buttons[A].pressed=true;
  handleInput(4450);
  buttons[A]=Button{};
  assert(host.room.phase==ConsoleRoom::Countdown);
  buttons[B].pressed=true;
  handleInput(4460);
  buttons[B]=Button{};
  handleInput(4860);
  assert(SwitchbackApp::page==SwitchbackApp::Choose && !BattleRadio::running);
  assert(prefs.getUInt(SwitchbackApp::RecordKey,0)==25516);
  std::puts("Switchback UI: mode picker, solo lap and saved record, wireless lobby, results, rematch and radio shutdown passed.");
}
