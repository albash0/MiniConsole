#pragma once
#include "ConsoleRoom.h"
#include "FuseYard.h"

namespace FuseYardApp {
static_assert(FuseYard::SnapshotBytes<=ConsoleRoom::DATA_SIZE,"Fuse Yard must fit in one room packet");
enum Page:uint8_t { Menu, Solo, Wireless };
Page page=Menu;
FuseYard::Yard yard;
ConsoleRoom::Room room;
uint8_t choice=0, direction=0, queuedDirection=0, seen[FuseYard::Seats][2]{};
uint32_t tickAt=0, sentAt=0, leavingAt=0, best=0;
bool radioError=false, newRecord=false, repeatMatch=false, queuedDrop=false, queuedRoll=false;

void open(uint32_t now) {
  page=Menu; choice=0; tickAt=now; radioError=false;
  best=storageReady?prefs.getUInt("fuseBest",0):0;
  changeScreen(FUSE_SCREEN);
}

void reset(uint8_t seats,uint32_t now) {
  yard.start(seats,esp_random());
  memset(seen,0,sizeof(seen));
  tickAt=now; queuedDirection=0; newRecord=queuedDrop=queuedRoll=false;
}

uint8_t movement() {
  for(Key key:{UP,RIGHT,DOWN,LEFT}){
    if(buttons[key].held||buttons[key].pressed){
      switch(key){
        case UP:return FuseYard::North;
        case RIGHT:return FuseYard::East;
        case DOWN:return FuseYard::South;
        case LEFT:return FuseYard::West;
        default:break;
      }
    }
  }
  return FuseYard::Stop;
}

void tick(uint32_t now,bool local) {
  if(now-tickAt>150)tickAt=now-150;
  while(now-tickAt>=50&&!yard.finished){
    tickAt+=50;
    FuseYard::Controls commands[FuseYard::Seats]{};
    if(local){
      commands[0]={queuedDirection?queuedDirection:direction,queuedDrop,queuedRoll};
      commands[1]=yard.cpu(1);
      commands[2]=yard.cpu(2);
    }else{
      for(int i=0;i<FuseYard::Seats;++i){
        if(!(yard.active&(1<<i)))continue;
        const auto &in=room.inputs[i];
        commands[i]={uint8_t(in[0]<=FuseYard::West?in[0]:0),in[1]!=seen[i][0],in[2]!=seen[i][1]};
        seen[i][0]=in[1]; seen[i][1]=in[2];
      }
      if(queuedDirection)room.inputs[0][0]=direction;
    }
    const bool oldRound=yard.intermission;
    const uint8_t seat=local?0:room.local;
    const auto player=yard.people[seat];
    yard.step(commands);
    queuedDirection=0; queuedDrop=queuedRoll=false;
    const auto &updated=yard.people[seat];
    if(player.tile<FuseYard::Tiles&&updated.tile==FuseYard::None)playSound(Sound::Hurt,now);
    else if(!oldRound&&yard.intermission)playSound(Sound::Target,now);
    else if(updated.rails>player.rails||updated.reach>player.reach||updated.capacity>player.capacity)playSound(Sound::Pickup,now);
    else if(commands[seat].drop)playSound(Sound::Drop,now);
  }
}

void wireless(uint32_t now) {
  BattleRadio::Message packet;
  while(BattleRadio::poll(packet)){
    if(!room.host&&packet.length==ConsoleRoom::PACKET_SIZE
        &&(packet.data[13]==ConsoleRoom::Playing||packet.data[13]==ConsoleRoom::Finished)){
      FuseYard::Yard view;
      if(room.local>=FuseYard::Seats||!view.decode(packet.data+ConsoleRoom::PAYLOAD))continue;
      const auto before=room.epoch;
      if(room.receive(packet.mac,packet.data,packet.length,now)){
        if(before==room.epoch&&yard.people[room.local].tile<FuseYard::Tiles&&
            view.people[room.local].tile==FuseYard::None)playSound(Sound::Hurt,now);
        if(view.finished&&!yard.finished)playSound(Sound::Win,now);
        yard=view;
      }
    } else {
      const bool readyForRematch=room.phase==ConsoleRoom::Finished;
      if(room.receive(packet.mac,packet.data,packet.length,now)&&
          readyForRematch&&room.phase==ConsoleRoom::Lobby&&room.local<FuseYard::Seats)room.localReady=true;
    }
  }
  room.update(now);
  if((buttons[B].held&&now-buttons[B].heldAt>=650)||
      (buttons[B].pressed&&(room.phase==ConsoleRoom::Lobby||room.phase==ConsoleRoom::Closed))){
    if(!room.leaving){room.leaving=true; leavingAt=now; sentAt=now-room.period();}
  }
  if(room.leaving&&now-leavingAt>=310){BattleRadio::stop(); page=Menu; return;}
  if(buttons[A].pressed&&!room.leaving){
    if(room.host&&room.phase==ConsoleRoom::Finished){room.action(now); repeatMatch=true;}
    else if(room.phase==ConsoleRoom::Lobby)room.action(now);
  }
  if(repeatMatch&&room.phase==ConsoleRoom::Lobby&&room.canStart()){room.action(now);repeatMatch=false;}
  if(room.startEvent){
    room.startEvent=false; reset(room.active(),now);
    for(int i=0;i<FuseYard::Seats;++i){seen[i][0]=room.inputs[i][1];seen[i][1]=room.inputs[i][2];}
    playSound(Sound::Start,now);
  }
  if(room.phase==ConsoleRoom::Playing&&room.local<FuseYard::Seats&&!room.leaving){
    if(room.stalled(now))tickAt=now;
    else {
      auto &local=room.inputs[room.local];
      const bool fresh=!yard.intermission&&(yard.active&(1<<room.local));
      local[0]=fresh?(queuedDirection?queuedDirection:direction):0;
      if(fresh){local[1]+=buttons[A].pressed; local[2]+=buttons[B].pressed;}
      if(room.host)tick(now,false);
    }
  }
  if(room.host&&room.phase==ConsoleRoom::Playing&&yard.finished){
    room.phase=ConsoleRoom::Finished; playSound(Sound::Win,now);
  }
  if(room.host&&(room.phase==ConsoleRoom::Playing||room.phase==ConsoleRoom::Finished))yard.encode(room.snapshot);
  if(now-sentAt>=room.period()&&(room.host||room.room)){
    uint8_t data[ConsoleRoom::PACKET_SIZE];
    room.write(data);
    if(BattleRadio::sendRaw(room.host?nullptr:room.hostMac,data,sizeof(data))){
      sentAt=now;
      if(!room.host)queuedDirection=0;
    }
  }
}

void handle(uint32_t now) {
  if(page==Menu){
    if(buttons[B].pressed){changeScreen(HOME);return;}
    if(buttons[UP].pressed||buttons[DOWN].pressed){
      choice=(choice+(buttons[UP].pressed?2:1))%3; radioError=false; playSound(Sound::Navigate,now);
    }
    if(!buttons[A].pressed)return;
    if(!choice){page=Solo;reset(7,now);playSound(Sound::Start,now);return;}
    if(!BattleRadio::begin(ConsoleRoom::PACKET_SIZE)){radioError=true;playSound(Sound::Error,now);return;}
    page=Wireless; room.open(choice==1,esp_random(),consoleName,now,"FY01");
    sentAt=now-200; repeatMatch=false; queuedDirection=0; yard={}; return;
  }
  direction=movement();
  if(direction)queuedDirection=direction;
  if(page==Wireless){wireless(now);return;}
  if(buttons[B].held&&now-buttons[B].heldAt>=650){page=Menu;return;}
  if(yard.finished){
    if(buttons[A].pressed){reset(7,now);playSound(Sound::Start,now);}
    else if(buttons[B].pressed)page=Menu;
    return;
  }
  queuedDrop|=buttons[A].pressed; queuedRoll|=buttons[B].pressed;
  tick(now,true);
  if(yard.finished){
    const auto score=yard.people[0].score;
    if(score>best){
      best=score;
      newRecord=!storageReady||prefs.putUInt("fuseBest",score)==sizeof(uint32_t);
    }
    playSound(Sound::Win,now);
  }
}
}
