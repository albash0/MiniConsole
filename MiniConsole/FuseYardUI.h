#pragma once

namespace FuseYardUI {
using namespace TFTUI;
constexpr uint16_t Colors[]={0xFE26,0x6F7F,0xF32D,0x97E8,0xCD9F};

void draw(uint32_t now) {
  using namespace FuseYardApp;
  if(page==Menu){
    TFTUI::heading("FUSE YARD");
    static constexpr const char *choices[]={"Solo vs CPU","Host a yard","Join a yard"};
    for(int i=0;i<3;++i){
      int y=35+24*i;
      if(i==choice)c().fillRoundRect(8,y,224,22,5,PANEL);
      text(18,y+16,choices[i],i==choice?ACCENT:TEXT);
    }
    small(9,108,radioError?"Wireless unavailable":"A: charge   B: roll on tracks");
    footer("A: SELECT    B: BACK");
    return;
  }
  if(page==Wireless&&(room.phase==ConsoleRoom::Lobby||room.phase==ConsoleRoom::Countdown||room.phase==ConsoleRoom::Closed)){
    TFTUI::heading("FUSE YARD LINK");
    if(room.phase==ConsoleRoom::Closed){center(72,"Connection closed");footer("B: BACK");return;}
    if(!room.room){center(74,"Looking for a host");footer("B: BACK");return;}
    for(int i=0;i<FuseYard::Seats;++i){
      const auto &seat=room.seats[i];
      if(!seat.token)continue;
      c().fillCircle(15,39+15*i,4,Colors[i]);
      small(26,35+15*i,seat.name,TEXT);
      small(183,35+15*i,i==0?"HOST":(room.ready&(1<<i))?"READY":"WAIT",MUTED);
    }
    if(room.phase==ConsoleRoom::Countdown)footer(room.countdown>20?"STARTING IN 3":room.countdown>10?"STARTING IN 2":"STARTING IN 1");
    else footer(room.host?"A: START    B: LEAVE":"A: READY    B: LEAVE");
    return;
  }
  c().fillScreen(0x10C4);
  char line[28];
  snprintf(line,sizeof(line),"FUSE YARD   ROUND %u/%u",yard.round,FuseYard::RoundCount);
  small(5,4,line,0xEF7D);
  for(int tile=0;tile<FuseYard::Tiles;++tile){
    const int x=3+12*(tile%FuseYard::Width), y=14+12*(tile/FuseYard::Width);
    const bool track=yard.track(tile);
    c().fillRect(x,y,12,12,track?(yard.warning()&&now%360<180?0x79C0:0x2945):0x2125);
    if(track){
      c().drawFastVLine(x+4,y+1,10,0x52AA);
      c().drawFastHLine(x,y+3,12,0x8C51);c().drawFastHLine(x,y+8,12,0x8C51);
    }
    if(yard.closed(tile)||yard.tiles[tile]==FuseYard::Wall){
      c().fillRect(x+1,y+1,10,10,0x31A8);
      c().drawFastHLine(x+1,y+1,10,0x6B8D);
    }else if(yard.tiles[tile]==FuseYard::Crate){
      c().fillRect(x+1,y+1,10,10,0xAB08);
      c().drawRect(x+1,y+1,10,10,0xEE10);
      c().drawLine(x+2,y+9,x+9,y+2,0xEE10);
    }else if(yard.tiles[tile]>=FuseYard::Reach){
      const uint16_t color=yard.tiles[tile]==FuseYard::Reach?0xFDE7:yard.tiles[tile]==FuseYard::Pocket?0x6FBE:0x9FEA;
      c().fillRoundRect(x+3,y+3,7,7,2,color);
      c().drawFastHLine(x+4,y+6,5,0x18C3);
      if(yard.tiles[tile]==FuseYard::Pocket)c().drawFastVLine(x+6,y+4,5,0x18C3);
    }
    if(yard.onTrain(tile)){
      c().fillRect(x,y+1,12,10,0x9A05);
      c().drawFastHLine(x,y+2,12,0xFD45);c().drawFastHLine(x,y+9,12,0xFE4B);
    }
    if(yard.fire[tile]){
      c().fillRect(x+1,y+1,10,10,0xFA42);
      c().fillRect(x+3,y+3,6,6,0xFFE9);
    }
  }
  for(const auto &charge:yard.charges)if(charge.tile<FuseYard::Tiles){
    int x=9+12*(charge.tile%FuseYard::Width),y=20+12*(charge.tile/FuseYard::Width);
    c().fillCircle(x,y,4,charge.fuse<9&&now%220<110?0xFA00:0x0801);
    c().drawPixel(x+1,y-2,0xFFE0);
  }
  for(int i=0;i<FuseYard::Seats;++i){
    const auto &runner=yard.people[i];
    if(!(yard.active&(1<<i)))continue;
    const bool alive=runner.tile<FuseYard::Tiles;
    const int row=18+i*15;
    c().fillCircle(192,row+4,3,alive?Colors[i]:0x4208);
    if(alive){
      const int x=9+12*(runner.tile%FuseYard::Width),y=20+12*(runner.tile/FuseYard::Width);
      c().fillRoundRect(x-4,y-5,9,10,2,Colors[i]);
      c().fillRect(x-2,y-2,5,2,0x10C4);
      if(i==(page==Solo?0:room.local))c().drawFastHLine(x-3,y+5,7,0xFFFF);
    }
    snprintf(line,sizeof(line),"P%d  %u",i+1,runner.score);
    small(199,row,line,alive?0xFFF9:0xBDF7);
  }
  const uint8_t me=page==Solo?0:room.local;
  if(me<FuseYard::Seats){
    snprintf(line,sizeof(line),"ROLL %u",yard.people[me].rails);small(190,99,line,0xA71A);
  }
  small(190,111,yard.ring()?"CLOSING":yard.warning()?"FREIGHT":"YARD",0xFD45);
  small(4,125,"A: CHARGE  B: ROLL  HOLD B: LEAVE",0xC618);
  if(yard.finished||yard.intermission||(page==Wireless&&room.stalled(now))){
    c().fillRoundRect(39,39,162,59,6,0x1083);c().drawRoundRect(39,39,162,59,6,0xE74B);
    if(page==Wireless&&room.stalled(now)){center(62,"Reconnecting",0xFFFF);return;}
    if(!yard.finished){center(65,"Round complete",0xFFFF);return;}
    int high=-1,winner=-1;
    bool tied=false;
    for(int i=0;i<FuseYard::Seats;++i)if(yard.active&(1<<i)){
      int score=yard.people[i].score;
      if(score>high){high=score;winner=i;tied=false;}
      else if(score==high)tied=true;
    }
    if(tied)snprintf(line,sizeof(line),"Shared win  %d",high);
    else snprintf(line,sizeof(line),"P%d wins  %d",winner+1,high);
    center(62,line,0xFFFF);
    small(61,81,newRecord?"NEW BEST  A: REMATCH":page==Wireless&&!room.host?"Waiting for host":"A: REMATCH",0xFFE9);
  }
}
}
