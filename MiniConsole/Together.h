#pragma once
#include "ConsoleRoom.h"

// A long-lived room runs alongside the selected game. Selection, availability,
// votes and standings are repeated snapshots, never one-shot start commands.
namespace Together {
enum Title : uint8_t { Race, Cards, Partners, Battle, Count };
constexpr uint8_t Limit[] = {5,5,4,2};
constexpr char Magic[] = "MCG1";
constexpr int Records=5;
static_assert(22+4*Records*5<=ConsoleRoom::DATA_SIZE,"Party records must fit one snapshot");
struct Session {
  uint32_t personal[Records]{},scores[5][Records]{};
  ConsoleRoom::Room room;
  uint32_t seed=0, owner[5]{};
  uint8_t choice=0, option=0, vote=0, installed=0, common=0, wins[5]{}, votes[5]{};
  int8_t signal[5]{};
  bool returning=false;
  void open(bool host,uint32_t id,const char *name,uint8_t available,uint32_t now) {
    *this=Session{};
    room.open(host,id,name,now,Magic);
    common=installed=available;
    while(choice+1<Count && !(installed&(1<<choice)))++choice;
    vote=choice;
  }
  bool allowed() const {
    return choice<Count && (common&(1<<choice)) && room.players()<=Limit[choice];
  }
  bool start(uint32_t key,uint32_t now) {
    if(!room.host || room.phase!=ConsoleRoom::Lobby || !room.canStart() || !allowed())return false;
    for(int i=1;i<5;++i)if(room.seats[i].token && now-room.seats[i].heard>=MultiplayerTiming::STALE_MS)return false;
    seed=key?key:1;
    room.phase=ConsoleRoom::Playing;
    return true;
  }
  void back() {
    if(!room.host){returning=true;return;}
    room.phase=ConsoleRoom::Finished;
    room.action(0); // bump epoch, clear stale ready flags and guest requests
    seed=0;
    returning=false;
  }
  void update(uint32_t now) {
    room.update(now);
    if(!room.host)return;
    common=installed;
    memcpy(scores[0],personal,sizeof(personal));
    votes[0]=choice;
    for(int i=1;i<5;i++) {
      if(owner[i]!=room.seats[i].token){
        owner[i]=room.seats[i].token;
        wins[i]=0;
      }
      if(!owner[i])continue;
      const auto *in=room.inputs[i];
      common &= in[0];
      votes[i]=in[1];
      for(int k=0;k<Records;++k)scores[i][k]=BlockBattle::get32(in+3+k*4);
      if(room.phase==ConsoleRoom::Playing && in[2]){back();break;}
    }
    // If a game loses a console entirely, retain the remaining party.
    if(room.phase==ConsoleRoom::Closed)back();
  }
  bool receive(const uint8_t *mac,const uint8_t *p,uint8_t n,int8_t rssi,uint32_t now) {
    if(n!=ConsoleRoom::PACKET_SIZE || memcmp(p,Magic,4))return false;
    const auto *b=p+ConsoleRoom::PAYLOAD;
    if(room.host) {
      // Initial registration carries no payload until the guest has a seat.
      if(b[0]>15||b[1]>=Count||b[2]>1)return false;
    }else {
      if(b[0]>=Count||b[2]>15||p[13]==ConsoleRoom::Countdown||p[13]==ConsoleRoom::Finished)return false;
      if(p[13]==ConsoleRoom::Playing && (!(installed&(1<<b[0])) || !BlockBattle::get32(b+3)))return false;
      for(int i=0;i<5;++i)if(b[12+i]>=Count)return false;
    }
    if(!room.receive(mac,p,n,now))return false;
    if(room.host){
      for(int i=1;i<5;i++)if(room.seats[i].token&&!memcmp(room.seats[i].mac,mac,6))signal[i]=rssi;
    }else{
      for(int i=0;i<5;i++)for(int k=0;k<Records;k++)
        scores[i][k]=BlockBattle::get32(b+22+4*(Records*i+k));
      choice=b[0];option=b[1];common=b[2];seed=BlockBattle::get32(b+3);
      memcpy(wins,b+7,5);memcpy(votes,b+12,5);memcpy(signal,b+17,5);signal[0]=rssi;
      if(room.phase==ConsoleRoom::Lobby)returning=false;
    }
    return true;
  }
  void write(uint8_t *p) {
    if(room.host){
      auto *b=room.snapshot;
      for(int i=0;i<5;i++)for(int k=0;k<Records;k++)
        BlockBattle::put32(b+22+4*(Records*i+k),scores[i][k]);
      b[0]=choice;b[1]=option;b[2]=common;
      BlockBattle::put32(b+3,seed);
      memcpy(b+7,wins,5);memcpy(b+12,votes,5);memcpy(b+17,signal,5);
    } else if(room.local<5) {
      auto *b=room.inputs[room.local];
      for(int k=0;k<Records;k++)BlockBattle::put32(b+3+k*4,personal[k]);
      b[0]=installed;b[1]=vote;b[2]=returning;
    }
    room.write(p);
  }
  // Reuse MAC bindings, compact any holes left by departed guests, and give
  // every round its own ID so delayed packets cannot affect another game.
  void bind(ConsoleRoom::Room &game,uint32_t now) const {
    game.room=seed;
    game.capacity=game.minimum=room.players();
    game.ready=(1u<<game.capacity)-1;
    game.localReady=true;
    game.phase=ConsoleRoom::Countdown;
    game.deadline=now+3000;
    game.countdown=30;
    memcpy(game.hostMac,room.hostMac,6);
    uint8_t dest=0;
    for(uint8_t i=0;i<5;i++)if(room.seats[i].token) {
      auto &s=game.seats[dest];
      s=room.seats[i];s.heard=now;s.sequence=0;s.ack=0;
      if(!dest)s.token=seed;
      if(i==room.local){game.local=dest;game.token=s.token;}
      ++dest;
    }
  }
  void score(uint8_t winnerMask) {
    if(!room.host)return;
    int j=0;
    for(int i=0;i<5;i++)if(room.seats[i].token){
      if((winnerMask&(1<<j)) && wins[i]<255)++wins[i];
      ++j;
    }
  }
};
}
