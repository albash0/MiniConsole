#include "../ConsoleRoom.h"
#include "../PartnersLink.h"
#include <cassert>
#include <cstdio>
using ConsoleRoom::Room;
constexpr uint8_t hm[]={2,1,2,3,4,5},gm[]={2,1,2,3,4,6};
int main(){
 Room h,j;h.open(true,99,"One",0,"TEST",2);j.open(false,88,"Two",0,"TEST",2);uint8_t data[ConsoleRoom::PACKET_SIZE];
 auto send=[&](Room &a,Room &b,const uint8_t *mac,uint32_t t){a.write(data);return b.receive(mac,data,sizeof(data),t);};
 assert(send(h,j,hm,1));assert(send(j,h,gm,2));assert(send(h,j,hm,3));
 assert(h.players()==2);j.action(4);assert(send(j,h,gm,5));h.action(6);assert(h.phase==ConsoleRoom::Countdown);
 // Leaving during countdown cancels launch; the remaining seat is not readied.
 j.leaving=true;assert(send(j,h,gm,7));assert(h.phase==ConsoleRoom::Lobby&&h.players()==1);
 Room late;late.open(false,77,"New",8,"TEST",2);assert(send(h,late,hm,9));assert(send(late,h,gm,10));assert(send(h,late,hm,11));assert(!h.canStart());late.action(12);assert(send(late,h,gm,13));h.action(14);assert(h.phase==ConsoleRoom::Countdown);
 assert(send(late,h,gm,3015));h.update(3015);assert(h.phase==ConsoleRoom::Playing);assert(send(h,late,hm,3016));
 h.update(4200);assert(h.stalled(4200));assert(send(late,h,gm,4250));h.update(4250);assert(!h.stalled(4250));
 // Reordered and duplicated packets are rejected, including across sequence wrap.
 h.sequence=0xfffffffeu;late.hostSequence=0xfffffffdu;assert(send(h,late,hm,4300));assert(send(h,late,hm,4301));assert(send(h,late,hm,4302));assert(!late.receive(hm,data,sizeof(data),4303));
 h.update(20000);assert(h.phase==ConsoleRoom::Closed);late.update(20000);assert(late.phase==ConsoleRoom::Closed);
 // Pocket Partners shares the exact room engine and retains jump event counters
 // through irregular delivery, retransmission and reconnects.
 PocketPartners::Session host,guest;host.open(true,11,12,0,0,"Host");guest.open(false,22,23,0,0,"Partner");uint32_t now=0;
 auto step=[&](bool missing=false){now+=40;host.write(data);if(!missing)guest.receive(hm,data,sizeof(data),now);guest.update(now);guest.write(data);if(!missing){bool ok=host.receive(gm,data,sizeof(data),now);if(ok)assert(!host.receive(gm,data,sizeof(data),now));}host.update(now);};
 for(int i=0;i<5;++i)step();guest.link.action(now);for(int i=0;i<5;++i)step();host.link.action(now);for(int i=0;i<80;++i)step();assert(host.started&&guest.started);
 guest.inputs[1].jump=1;guest.inputs[1].held=PocketPartners::MOVE_RIGHT;for(int i=0;i<5;++i)step();assert(host.consumed[1].jump==1);
 for(int i=0;i<35;++i)step(true);assert(host.stalled(now));auto frozen=host.game.ticks;for(int i=0;i<20;++i)step(true);assert(host.game.ticks==frozen);
 for(int i=0;i<5;++i)step();assert(!host.stalled(now)&&host.game.ticks>frozen&&host.consumed[1].jump==1);
 guest.inputs[1].pause=1;for(int i=0;i<4;++i)step();assert(host.paused()&&guest.paused());
 auto stopped=host.game.ticks;for(int i=0;i<12;++i)step(i%3==0);assert(host.paused()&&host.game.ticks==stopped);
 guest.inputs[1].jump=2;for(int i=0;i<5;++i)step();assert(!host.paused()&&!guest.paused());
 puts("Shared Crown/Caboose rooms: countdown cancellation, replacement seats, wrap/replay rejection, timeout, and Partners input/pause/recovery passed.");
}
