#include "../MiniConsole.ino"
#include <cassert>
#include <cstdio>

int main() {
  setup();
#ifdef MINICONSOLE_TFT114
  TFTLibrary::shelf = TFTLibrary::All;
#endif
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
  // Projecting the middle of a rail and the finish stripe must agree with
  // projecting their endpoints at any steering angle.
  for (float heading : {-2.4f,-0.68f,0.25f,1.5f,2.9f}) {
    Switchback::Trial pose;
    pose.car={142,534};pose.camera=heading;
    const SwitchbackUI::Camera camera(pose);
    const auto a=camera.project({42,115}), b=camera.project({42,715}), midpoint=camera.project({42,415});
    assert(std::abs(2*midpoint.x-a.x-b.x)<=2 && std::abs(2*midpoint.y-a.y-b.y)<=2);
    const auto c=camera.project({116,540}), d=camera.project({164,540}), center=camera.project({140,540});
    assert(std::abs(2*center.x-c.x-d.x)<=2 && std::abs(2*center.y-c.y-d.y)<=2);

    const auto near = pose.car + camera.ahead * 20;
    const auto far = pose.car + camera.ahead * 27;
    const auto overlap = camera.project(near,5);
    for (bool nearFirst : {false,true}) {
      SwitchbackUI::Scene scene{camera};
      using SwitchbackUI::Prop;
      using SwitchbackUI::Aqua;
      using SwitchbackUI::Gold;
      scene.add(Prop::GatePost,nearFirst?near:far,nearFirst?Gold:Aqua);
      scene.add(Prop::GatePost,nearFirst?far:near,nearFirst?Aqua:Gold);
      scene.draw();
      assert(oled.nativeCanvas().getPixel(overlap.x,overlap.y)==Gold);
    }
  }
  render(2);
  assert(oled.nativeCanvas().getPixel(0,0)==SwitchbackUI::Dark);

  buttons[A].held=true;
  for(uint32_t now=18;now<900;now+=16) handleInput(now);
  assert(SwitchbackApp::trial.started);
  buttons[UP].pressed=true;
  sound.update(900);
  handleInput(900);
  buttons[UP]=Button{};
  assert(SwitchbackApp::trial.boostMs && SwitchbackApp::trial.charges==0);
  assert(sound.current()==Sound::RaceBoost);
  buttons[DOWN].pressed=true;
  handleInput(920);
  buttons[DOWN]=Button{};
  auto elapsed=SwitchbackApp::trial.elapsed;
  handleInput(1250);
  assert(SwitchbackApp::paused && SwitchbackApp::trial.elapsed==elapsed);
  buttons[UP].pressed=true;
  handleInput(1260);
  buttons[UP]=Button{};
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
  buttons[DOWN].pressed=true;
  handleInput(1310);
  buttons[DOWN]=Button{};
  buttons[B].pressed=true;
  handleInput(1320);
  buttons[B]=Button{};
  buttons[DOWN].pressed=true;
  handleInput(1330);
  buttons[DOWN]=Button{};
  assert(SwitchbackApp::selected==SwitchbackApp::Endless);
  buttons[A].pressed=true;
  handleInput(1340);
  buttons[A]=Button{};
  assert(SwitchbackApp::page==SwitchbackApp::Endurance && !BattleRadio::running);
  render(1340);
  auto &endless=SwitchbackApp::endless;
  buttons[A].held=true;
  handleInput(1356);
  buttons[A]=Button{};
  buttons[DOWN].pressed=true;
  handleInput(1372);
  buttons[DOWN]=Button{};
  const auto timeLeft=endless.remaining;
  handleInput(1490);
  assert(SwitchbackApp::paused && endless.remaining==timeLeft);
  buttons[A].pressed=true;
  handleInput(1500);
  buttons[A]=Button{};
  assert(!SwitchbackApp::paused);
  endless.distance=23450;
  endless.remaining=16;
  handleInput(1516);
  assert(endless.car.finished && prefs.getUInt(SwitchbackApp::DistanceKey,0)==2345);
  render(1516);
  buttons[A].pressed=true;
  handleInput(1532);
  buttons[A]=Button{};
  assert(!endless.car.finished && !endless.distance && SwitchbackApp::distanceRecord==2345);
  buttons[DOWN].pressed=true;
  handleInput(1548);
  buttons[DOWN]=Button{};
  buttons[B].pressed=true;
  handleInput(1564);
  buttons[B]=Button{};
  assert(SwitchbackApp::page==SwitchbackApp::Choose);

  buttons[DOWN].pressed=true;
  handleInput(1570);
  buttons[DOWN]=Button{};
  assert(SwitchbackApp::selected==SwitchbackApp::Host);
  buttons[A].pressed=true;
  handleInput(1640);
  buttons[A]=Button{};
  assert(SwitchbackApp::page==SwitchbackApp::Wireless && BattleRadio::running);

  auto &host=SwitchbackApp::match;
  Switchback::RaceSession guest;
  guest.open(false,773,"Guest",1640);
  const uint8_t hostMac[]={2,0,0,0,0,1},guestMac[]={2,0,0,0,0,2};
  uint8_t packet[Switchback::RacePacketSize];
  auto exchange=[&](uint32_t time){
    host.write(packet);
    assert(guest.receive(hostMac,packet,sizeof(packet),time));
    guest.write(packet);
    assert(host.receive(guestMac,packet,sizeof(packet),time));
  };
  exchange(1650);
  exchange(1660);
  guest.room.action(1670);
  exchange(1675);
  buttons[A].pressed=true;
  handleInput(1680);
  buttons[A]=Button{};
  assert(host.room.phase==ConsoleRoom::Countdown);
  render(1680);
  exchange(4650);
  handleInput(4700);
  assert(host.room.phase==ConsoleRoom::Playing);
  render(4700);
  buttons[DOWN].pressed=true;
  handleInput(4705);
  buttons[DOWN]=Button{};
  assert(host.race.paused);
  render(4705);
  buttons[DOWN].pressed=true;
  handleInput(4710);
  buttons[DOWN]=Button{};
  assert(!host.race.paused);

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
  handleInput(4740);
  assert(host.room.phase==ConsoleRoom::Finished);
  render(4740);
  buttons[A].pressed=true;
  handleInput(4750);
  buttons[A]=Button{};
  assert(host.room.phase==ConsoleRoom::Countdown);
  buttons[B].pressed=true;
  handleInput(4760);
  buttons[B]=Button{};
  handleInput(5160);
  assert(SwitchbackApp::page==SwitchbackApp::Choose && !BattleRadio::running);
  assert(prefs.getUInt(SwitchbackApp::RecordKey,0)==25516);
  // Courses are selectable before starting Time Trial or hosting. Its best
  // lap remains independent from the original record and Endless distance.
  using namespace SwitchbackApp;
  using namespace Switchback;
  auto press = [&](Key key, uint32_t now) {
    for (auto &button : buttons) button = {};
    buttons[key].pressed = true;
    handleInput(now);
    buttons[key] = {};
  };
  press(UP, 5200);
  press(UP, 5220);
  assert(selected == Solo && selectedCourse == CourseId::RailYard);
  prefs.putUInt("cliffBest",12345);
  press(RIGHT, 5240);
  assert(selectedCourse == CourseId::CliffRoad);
  press(A, 5260);
  assert(page == TimeTrial && trial.courseId == CourseId::CliffRoad && !record);
  assert(&trial.track() == &course(CourseId::CliffRoad,Layout::TimeTrial));
  auto checkStartPavement = [&](uint32_t now) {
    render(now);
    const SwitchbackUI::Camera cam(trial);
    const auto sample = cam.project(trial.car+cam.ahead*32+cam.across*9);
    assert(oled.nativeCanvas().getPixel(sample.x,sample.y) == SwitchbackUI::paint(trial.track().terrain).asphalt);
  };
  checkStartPavement(5260);
  const auto &finish = trial.track().start;
  trial.car = finish.center - finish.direction * 0.2f;
  trial.started = true;
  trial.checkpoint = 3;
  trial.elapsed = 20000;
  trial.speed = 80;
  handleInput(5276);
  assert(trial.finished && prefs.getUInt("cliffBest2",0) == 20016);
  assert(prefs.getUInt("cliffBest",0) == 12345);
  assert(prefs.getUInt(RecordKey,0) == 25516 && prefs.getUInt(DistanceKey,0) == 2345);
  press(B, 5300);
  press(RIGHT, 5320);
  press(A, 5340);
  assert(trial.courseId == CourseId::Floodway && !record);
  checkStartPavement(5340);
  press(DOWN, 5350);
  press(B, 5360);
  press(DOWN, 5370);
  press(A, 5380);
  assert(page == Endurance && !BattleRadio::running);
  endless.origin = 4 * EndlessRun::ZoneLength + 64;
  render(5380);
  assert(oled.nativeCanvas().getPixel(0,18) == SwitchbackUI::paint(Terrain::Salt).ground);

  // The garage can cancel or retry a failed save. A different model loads
  // independent records and drives the actual Time Trial and Endless car.
  press(DOWN,5400);
  press(B,5420);
  press(UP,5440);
  press(UP,5460);
  assert(page == Choose && selected == Garage);
  press(A,5480);
  assert(page == GaragePage && pendingCar == CarId::Classic);
  press(LEFT,5500);
  assert(pendingCar == CarId::Rally);
  render(5500);
  press(B,5520);
  assert(page == Choose && selectedCar == CarId::Classic);
  press(A,5540);
  press(LEFT,5560);
  Preferences::failNextWrite = true;
  press(A,5580);
  assert(page == GaragePage && garageError && selectedCar == CarId::Classic);
  press(A,5600);
  assert(page == Choose && selectedCar == CarId::Rally);
  assert(prefs.getUChar(CarKey,0) == uint8_t(CarId::Rally));
  selectedCar = CarId::Classic;
  open(5620);
  assert(selectedCar == CarId::Rally && record == 0 && distanceRecord == 0);
  press(DOWN,5640);
  press(A,5660);
  assert(page == TimeTrial && trial.carId == CarId::Rally && trial.courseId == CourseId::Floodway);
  const auto &floodFinish = trial.track().start;
  trial.car = floodFinish.center - floodFinish.direction * 0.2f;
  trial.started = true;
  trial.checkpoint = 3;
  trial.elapsed = 19000;
  trial.speed = 80;
  handleInput(5676);
  assert(trial.finished && prefs.getUInt("floodRally2",0) == 19016 && prefs.getUInt("floodBest2",0) == 0);
  press(B,5680);
  press(DOWN,5700);
  press(A,5720);
  assert(page == Endurance && endless.car.carId == CarId::Rally && !BattleRadio::running);

  std::puts("Switchback UI: affine rail/line projection, boost and SFX, solo lap and record, course selection and per-course records, Endless terrain/timer/distance record, garage selection and saves, wireless lobby, shared pause, rematch and radio shutdown passed.");
}
