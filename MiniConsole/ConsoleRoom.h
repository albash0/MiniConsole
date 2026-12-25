#pragma once
#include <stdint.h>
#include <string.h>
#include "BlockBattle.h"
#include "ConsoleIdentity.h"
#include "MultiplayerTiming.h"

// Shared adaptation of Pocket Crown's Session and Caboose Clash's hardened
// room protocol: host snapshots, MAC-bound seats, sequence checks, ready/start,
// staggered guest heartbeats, CRC, stale freeze and reconnect grace period.
namespace ConsoleRoom {
using ConsoleIdentity::NAME_SIZE;
constexpr uint8_t PLAYERS=5, NONE=PLAYERS, PACKET_SIZE=240;
constexpr uint8_t ROSTER=20, SLOT_SIZE=17, PAYLOAD=ROSTER+PLAYERS*SLOT_SIZE;
constexpr uint8_t DATA_SIZE=PACKET_SIZE-PAYLOAD-4;
enum Phase:uint8_t { Lobby, Countdown, Playing, Finished, Closed };
enum Frame:uint8_t { HostState=1, GuestInput };
struct Seat {
  uint32_t token=0, sequence=0, heard=0;
  uint8_t mac[6]{};
  char name[NAME_SIZE]{};
  uint16_t ack=0;
};
struct Room {
  Seat seats[PLAYERS];
  uint8_t snapshot[DATA_SIZE]{}, inputs[PLAYERS][DATA_SIZE]{};
  uint32_t room=0,token=0,sequence=0,hostSequence=0,heard=0,selectedAt=0,deadline=0;
  uint8_t hostMac[6]{},ready=0,local=NONE,countdown=0,epoch=0,capacity=PLAYERS,minimum=2;
  char name[NAME_SIZE]{}, magic[4]{};
  Phase phase=Lobby;
  bool host=false,frozen=false,localReady=false,leaving=false,startEvent=false;

  void open(bool hosting,uint32_t id,const char *label,uint32_t now,const char *signature,uint8_t size=PLAYERS) {
    *this=Room{}; host=hosting;token=id?id:1;heard=now;capacity=size;
    memcpy(magic,signature,4);strncpy(name,label,NAME_SIZE-1);
    if(host){room=token;local=0;seats[0].token=token;memcpy(seats[0].name,name,NAME_SIZE);ready=1;}
  }
  uint8_t active()const {uint8_t mask=0;for(int i=0;i<capacity;++i)if(seats[i].token)mask|=1<<i;return mask;}
  uint8_t players()const {uint8_t n=0;for(int i=0;i<capacity;++i)n+=seats[i].token!=0;return n;}
  bool canStart()const{return players()>=minimum&&ready==active();}
  void action(uint32_t now) {
    if(host&&phase==Finished){phase=Lobby;ready=1;++epoch;frozen=false;memset(snapshot,0,sizeof(snapshot));memset(inputs,0,sizeof(inputs));for(auto &s:seats)s.ack=0;}
    else if(host&&phase==Lobby&&canStart()){phase=Countdown;countdown=30;deadline=now+3000;}
    else if(!host&&phase==Lobby&&local<capacity)localReady=!localReady;
  }
  void remove(uint8_t slot){seats[slot]=Seat{};memset(inputs[slot],0,DATA_SIZE);ready&=~(1<<slot);if(phase==Countdown){phase=Lobby;countdown=0;}}
  uint32_t period()const{return leaving?65:host?(phase==Playing?80:130):79+token%23;}
  void write(uint8_t *data) {
    memset(data,0,PACKET_SIZE);memcpy(data,magic,4);
    BlockBattle::put32(data+4,room);BlockBattle::put32(data+8,++sequence);
    data[12]=host?HostState:GuestInput;data[16]=epoch;
    if(!host){
      data[13]=(localReady?1:0)|(leaving?2:0);BlockBattle::put32(data+20,token);memcpy(data+24,name,NAME_SIZE);
      if(local<capacity)memcpy(data+PAYLOAD,inputs[local],DATA_SIZE);
    }else{
      data[13]=phase;data[14]=ready;data[15]=frozen;data[17]=countdown;
      for(int i=0;i<capacity;++i){uint8_t *s=data+ROSTER+i*SLOT_SIZE;BlockBattle::put32(s,seats[i].token);memcpy(s+4,seats[i].name,NAME_SIZE);s[15]=seats[i].ack;s[16]=seats[i].ack>>8;}
      memcpy(data+PAYLOAD,snapshot,DATA_SIZE);
    }
    BlockBattle::put32(data+PACKET_SIZE-4,BlockBattle::crc(data,PACKET_SIZE-4));
  }
  bool guestPacket(const uint8_t *mac,const uint8_t *data,uint32_t seq,uint32_t now){
    uint32_t guest=BlockBattle::get32(data+20);
    if(!guest||guest==token||data[13]>3||phase==Closed)return false;
    uint8_t slot=1;
    for(;slot<capacity;++slot){if(seats[slot].token&&!memcmp(seats[slot].mac,mac,6))break;if(seats[slot].token==guest)return false;}
    if(slot==capacity){
      if(phase!=Lobby||data[16]!=epoch||(data[13]&2)||!ConsoleIdentity::validName(reinterpret_cast<const char*>(data+24)))return false;
      for(slot=1;slot<capacity&&seats[slot].token;++slot){} if(slot==capacity)return false;
      Seat &s=seats[slot];s.token=guest;memcpy(s.mac,mac,6);memcpy(s.name,data+24,NAME_SIZE);s.sequence=seq-1;
    }
    Seat &s=seats[slot];if(s.token!=guest||int32_t(seq-s.sequence)<=0)return false;
    s.sequence=seq;s.heard=now;
    if(data[13]&2){if(phase==Playing||phase==Finished)phase=Closed;else remove(slot);return true;}
    if(data[16]!=epoch)return true;
    if(phase==Lobby||phase==Countdown){uint8_t bit=1<<slot;ready=(ready&~bit)|((data[13]&1)?bit:0);}
    memcpy(inputs[slot],data+PAYLOAD,DATA_SIZE);return true;
  }
  bool hostPacket(const uint8_t *mac,const uint8_t *data,uint32_t id,uint32_t seq,uint32_t now){
    uint8_t next=data[13],slot=NONE,populated=0,count=0;
    if(next>Closed||data[15]>1||data[17]>30)return false;
    if(room){if(id!=room||memcmp(hostMac,mac,6)||int32_t(seq-hostSequence)<=0||phase==Closed)return false;}
    else if(next!=Lobby)return false;
    for(int i=0;i<PLAYERS;++i){
      const uint8_t *s=data+ROSTER+i*SLOT_SIZE;uint32_t member=BlockBattle::get32(s);
      if(member){
        if(i>=capacity||!ConsoleIdentity::validName(reinterpret_cast<const char*>(s+4)))return false;
        for(int j=0;j<i;++j)if(BlockBattle::get32(data+ROSTER+j*SLOT_SIZE)==member)return false;
        populated|=1<<i;++count;
      }
      if(member==token){if(!i||slot!=NONE)return false;slot=i;}
    }
    if(BlockBattle::get32(data+ROSTER)!=id||(data[14]&~populated)||((next==Countdown||next==Playing||next==Finished)&&count<2))return false;
    if(!room){if(count==capacity)return false;room=id;selectedAt=now;memcpy(hostMac,mac,6);}
    if(slot==NONE&&local==NONE&&next!=Lobby)return false;
    if(epoch!=data[16]||slot==NONE){localReady=false;memset(inputs,0,sizeof(inputs));}
    phase=slot==NONE&&local!=NONE&&next!=Lobby?Closed:Phase(next);local=slot;epoch=data[16];hostSequence=seq;heard=now;
    ready=data[14];frozen=data[15];countdown=data[17];
    for(int i=0;i<PLAYERS;++i){const uint8_t *s=data+ROSTER+i*SLOT_SIZE;seats[i].token=BlockBattle::get32(s);memcpy(seats[i].name,s+4,NAME_SIZE);seats[i].ack=uint16_t(s[15])|uint16_t(s[16])<<8;}
    memcpy(snapshot,data+PAYLOAD,DATA_SIZE);return true;
  }
  bool receive(const uint8_t *mac,const uint8_t *data,uint8_t length,uint32_t now){
    if(length!=PACKET_SIZE||memcmp(data,magic,4)||BlockBattle::get32(data+PACKET_SIZE-4)!=BlockBattle::crc(data,PACKET_SIZE-4))return false;
    uint32_t id=BlockBattle::get32(data+4),seq=BlockBattle::get32(data+8);if(!id)return false;
    if(host)return id==room&&data[12]==GuestInput&&guestPacket(mac,data,seq,now);
    return data[12]==HostState&&hostPacket(mac,data,id,seq,now);
  }
  bool stalled(uint32_t now)const{
    if(phase!=Playing)return false;
    if(frozen||(!host&&now-heard>=MultiplayerTiming::STALE_MS))return true;
    if(host)for(uint8_t i=1;i<capacity;++i)if(seats[i].token&&now-seats[i].heard>=MultiplayerTiming::STALE_MS)return true;
    return false;
  }
  void update(uint32_t now){
    using namespace MultiplayerTiming;
    if(!host){
      if(!room)return;
      if(phase==Lobby&&(now-heard>=LOBBY_MS||(local==NONE&&now-selectedAt>=LOBBY_MS))){
        char label[NAME_SIZE],signature[4];memcpy(label,name,NAME_SIZE);memcpy(signature,magic,4);open(false,token,label,now,signature,capacity);
      }else if((phase==Playing||phase==Countdown)&&now-heard>=RECONNECT_MS)phase=Closed;
      return;
    }
    if(phase==Lobby||phase==Countdown){
      for(uint8_t i=1;i<capacity;++i)if(seats[i].token&&now-seats[i].heard>=LOBBY_MS)remove(i);
      if(phase!=Countdown)return;
      if(!canStart()){phase=Lobby;countdown=0;return;}
      if(int32_t(now-deadline)<0){countdown=(deadline-now+99)/100;return;}
      phase=Playing;countdown=0;startEvent=true;
    }
    if(phase!=Playing)return;
    frozen=false;
    for(uint8_t i=1;i<capacity;++i)if(seats[i].token){uint32_t age=now-seats[i].heard;if(age>=RECONNECT_MS){phase=Closed;return;}if(age>=STALE_MS)frozen=true;}
  }
};
}
