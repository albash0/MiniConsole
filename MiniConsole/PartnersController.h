#pragma once
uint8_t partnersSetupRow=0;
void openPartners(uint32_t now){
  BattleRadio::stop();battleMode=false;partners=PocketPartners::Session{};partnersChoosing=true;partnersError=false;partnersClosing=false;partnersLevel=0;partnersPlayerCount=2;partnersSetupRow=0;changeScreen(PARTNERS_ROOM);
}
void closePartners(){BattleRadio::stop();partnersClosing=false;changeScreen(HOME);}
void handlePartnersInput(uint32_t now){
  using namespace PocketPartners;
  if(partnersChoosing){
   if(buttons[B].pressed){closePartners();return;}
   if(buttons[UP].pressed)partnersSetupRow=(partnersSetupRow+2)%3;
   if(buttons[DOWN].pressed)partnersSetupRow=(partnersSetupRow+1)%3;
   int direction=buttons[RIGHT].pressed?1:buttons[LEFT].pressed?-1:0;
   if(direction){
     if(partnersSetupRow==0)partnersHost=!partnersHost;
     else if(partnersSetupRow==1)partnersLevel=(partnersLevel+partnersUnlocked+1+direction)%(partnersUnlocked+1);
     else partnersPlayerCount=2+(partnersPlayerCount-2+direction+3)%3;
   }
   if(buttons[A].pressed){
     partnersError=!BattleRadio::begin(PACKET_SIZE);
     if(!partnersError){partners.playerCount=partnersPlayerCount;partners.open(partnersHost,esp_random(),esp_random(),now,partnersLevel,consoleName);partnersChoosing=false;partnersSentAt=now-100;}
   }
   return;
  }
  if(partners.link.phase==ConsoleRoom::Lobby||partners.link.phase==ConsoleRoom::Countdown){
   if(buttons[B].pressed){partners.link.leaving=true;if(partners.link.host)partners.link.phase=ConsoleRoom::Closed;partnersClosing=true;partnersClosingAt=now;return;}
   if(buttons[A].pressed)partners.link.action(now);
   return;
  }
  if(partnersClosing)return;
  if(partners.disconnected(now)){if(buttons[B].pressed)closePartners();return;}
  if(!partners.started)return;
  int li=partners.local();
  if(li<0||li>=MAX_PLAYERS)return;
  Input &in=partners.inputs[li];
  in.held=(buttons[LEFT].held?MOVE_LEFT:0)|(buttons[RIGHT].held?MOVE_RIGHT:0)|(buttons[B].held?(PUSH|GRAB):0);
  if(buttons[A].pressed){++in.jump;if(partners.game.stage==PLAY&&!partners.paused())playSound(Sound::Bounce,now);}
  if(buttons[UP].pressed)++in.pause;
  if(buttons[DOWN].pressed&&partners.paused())++in.retry;
  if(buttons[B].pressed&&partners.paused())++in.quit;
}
void servicePartners(uint32_t now){
  if(screen!=PARTNERS_ROOM||partnersChoosing)return;
  auto oldStage=partners.game.stage;bool oldKey=partners.game.key,oldGate=partners.game.gate,oldPause=partners.paused();uint8_t oldLevel=partners.game.level;uint8_t oldPC=partners.game.playerCount;
  BattleRadio::Message message;while(BattleRadio::poll(message))if(!partnersClosing)partners.receive(message.mac,message.data,message.length,now);
  if(!partnersClosing)partners.update(now);
  if(partners.started){
   if(partners.game.stage==PocketPartners::CLEARED||partners.game.stage==PocketPartners::COMPLETE){
    uint8_t unlocked=partners.game.level+1;if(unlocked>=PocketPartners::LEVELS)unlocked=PocketPartners::LEVELS-1;
    if(unlocked>partnersUnlocked){partnersUnlocked=unlocked;if(storageReady)prefs.putUChar("pocketLevel",unlocked);}
   }
   if(oldStage!=partners.game.stage)playSound(partners.game.stage==PocketPartners::FAILED?Sound::Hurt:Sound::Win,now);
   else if(oldLevel!=partners.game.level)playSound(Sound::Start,now);
   else if(oldPC!=partners.game.playerCount)playSound(Sound::Start,now);
   else if(!oldKey&&partners.game.key)playSound(Sound::Pickup,now);
   else if(oldGate!=partners.game.gate)playSound(Sound::Door,now);
   else if(oldPause!=partners.paused())playSound(partners.paused()?Sound::Pause:Sound::Resume,now);
   if(partners.game.stage==PocketPartners::CLOSED&&!partnersClosing){partnersClosing=true;partnersClosingAt=now;}
  }
  if(partners.link.room&&now-partnersSentAt>=partners.link.period()){uint8_t data[PocketPartners::PACKET_SIZE];partners.write(data);if(BattleRadio::sendRaw(partners.link.host?nullptr:partners.link.hostMac,data,sizeof(data)))partnersSentAt=now;}
  if(partnersClosing&&now-partnersClosingAt>600)closePartners();
}
