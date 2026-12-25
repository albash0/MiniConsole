#pragma once
namespace PartnersUI {
#ifdef MINICONSOLE_TFT114
using TFTUI::c;using TFTUI::small;using TFTUI::center;using namespace PocketPartners;
constexpr uint16_t CORAL=0xFAAC,CYAN=0x4E7F,GOLD=0xFE48;
constexpr uint16_t PLAYER_COLORS[4]={CORAL,CYAN,GOLD,0xA714};

void overlay(const char *title,const char *line,const char *bottom){
  c().fillRoundRect(15,35,210,69,8,TFTUI::BG);c().drawRoundRect(15,35,210,69,8,TFTUI::ACCENT);
  center(56,title,TFTUI::ACCENT,&FreeSansBold12pt7b);center(77,line,TFTUI::TEXT,nullptr);center(93,bottom,TFTUI::MUTED,nullptr);
}

inline void text(int x,int y,const char *s,uint16_t color=TFTUI::TEXT);
void person(int x,int y,int id,bool you,uint32_t t,bool moving,bool grabbed=false);

// ---------- Lobby ----------
void lobby(uint32_t now){
  TFTUI::heading("POCKET PARTNERS");
  if(partnersChoosing){
   char level[30],players[4];snprintf(level,sizeof(level),"%u / %u",partnersLevel+1,LEVELS);snprintf(players,sizeof(players),"%u",partnersPlayerCount);
   TFTUI::row(44,"Role",partnersHost?"Host":"Join",partnersSetupRow==0);
   TFTUI::row(73,"Room",level,partnersSetupRow==1);
   TFTUI::row(102,"Players",partnersHost?players:"Host sets",partnersSetupRow==2);
   TFTUI::footer(partnersError?"Radio failed. A: retry":"U/D: ROW  L/R: SET  A: OPEN");return;
  }

  // Countdown / ready lobby: show all player seats
  char b[40];if(partners.link.room)snprintf(b,sizeof(b),"ROOM %04u",unsigned(partners.link.room%10000));else snprintf(b,sizeof(b),"Looking for host...");
  small(9,31,b,TFTUI::ACCENT);
  for(int i=0;i<MAX_PLAYERS;++i){const auto &seat=partners.link.seats[i];snprintf(b,sizeof(b),"%c %c %s",i==partners.local()?'>':' ',partners.link.ready&(1<<i)?'+':' ',seat.token?seat.name:"Waiting...");small(14,47+i*16,b,PLAYER_COLORS[i]);}
  if(partners.link.phase==ConsoleRoom::Countdown){snprintf(b,sizeof(b),"Starting in %u",(partners.link.countdown+9)/10);TFTUI::footer(b);}
  else TFTUI::footer(partners.link.host?"A: START WHEN ALL READY  B: BACK":"A: READY  B: BACK");
}

inline void text(int x,int y,const char *s,uint16_t color){c().setFont(nullptr);c().setTextSize(1);c().setTextColor(color);c().setCursor(x,y);c().print(s);}

// ---------- In-game rendering ----------
void person(int x,int y,int id,bool you,uint32_t t,bool moving,bool grabbed){
  uint16_t color=PLAYER_COLORS[id];
  c().fillRoundRect(x,y,6,6,2,color);
  c().fillRect(x+1,y+5,2,2,color);c().fillRect(x+4,y+5,2,2,color);
  c().drawPixel(x+2,y+3,0x0841);c().drawPixel(x+4,y+3,0x0841);
  if(moving)c().drawPixel(x+((t/5)&1?1:4),y+6,TFTUI::BG);
  if(you)c().fillTriangle(x+1,y-4,x+5,y-4,x+3,y-2,color);
  if(grabbed){c().drawRoundRect(x-1,y-1,8,9,2,TFTUI::GREEN);c().drawRoundRect(x-1,y-1,8,9,2,TFTUI::GREEN);}
}

void renderTile(int x,int y,uint8_t t,bool onPlate,uint32_t now){
  int px=x*8,py=30+y*8;  // 8px tiles on TFT, playfield starts at y=30
  if(t==WALL){c().fillRect(px,py,8,8,TFTUI::PANEL);c().drawRect(px,py,8,8,TFTUI::BORDER);}
  else if(t==SPIKE){c().fillTriangle(px,py+7,px+4,py,px+8,py+7,CORAL);c().fillTriangle(px+8,py+7,px+4,py,px,py+7,CORAL);}
  else if(t==KEY&&!partners.game.key){int bob=(now/240)&1;c().drawCircle(px+4,py+4-bob,3,GOLD);}
  else if(t==EXIT){c().fillRoundRect(px+1,py+1,6,6,2,partners.game.key?TFTUI::GREEN:TFTUI::PANEL);c().drawRoundRect(px+1,py+1,6,6,2,partners.game.key?TFTUI::GREEN:TFTUI::BORDER);}
  else if(t==PLATE){c().fillRect(px+2,py+6,4,2,onPlate?TFTUI::GREEN:GOLD);}
  else if(t==GATE){if(partners.game.gate){c().drawPixel(px+2,py,TFTUI::MUTED);c().drawPixel(px+6,py+4,TFTUI::MUTED);}else{for(int i=0;i<8;i+=4)c().fillRect(px+i,py,2,8,GOLD);}}
  else if(t==MOVING){c().fillRect(px,py,8,8,0x31A8);c().drawRect(px,py,8,8,TFTUI::ACCENT);}
  else if(t==FAN){c().fillRect(px+2,py+2,4,4,CYAN);c().drawPixel(px+4,py,TFTUI::MUTED);c().drawPixel(px+4,py+7,TFTUI::MUTED);}
  else if(t==ICE){c().fillRect(px,py,8,8,0xBDF7);c().drawRect(px,py,8,8,0x9515);}
  else if(t==ONE_WAY){c().drawRect(px,py,8,8,0x67E9);c().drawFastHLine(px,py+7,8,0x67E9);}
  else if(t==BREAKABLE){c().fillRect(px,py,8,8,0x31A8);c().drawPixel(px+2,py+2,TFTUI::BORDER);c().drawPixel(px+6,py+6,TFTUI::BORDER);}
  else if(t>=CKEY1&&t<=CKEY4){uint16_t scolor=PLAYER_COLORS[t-CKEY1];bool kcollected=(partners.game.ckeys[t-CKEY1]&1)!=0;if(!kcollected){c().fillRoundRect(px+2,py+2,4,4,1,scolor);}}
  else if(t>=CDOOR1&&t<=CDOOR4){uint16_t dcolor=PLAYER_COLORS[t-CDOOR1];bool dopen=(partners.game.ckeys[t-CDOOR1]&1)!=0;c().drawRoundRect(px+1,py+1,6,6,1,dopen?0:dcolor);}
}

bool render(uint32_t now){
  if(screen!=PARTNERS_ROOM)return false;
  TFTUI::usePalette(matchGameTheme?menuTheme:UITheme::preset(0));c().setRotation((flipped?2:0)&3);c().fillScreen(TFTUI::BG);
  if(partnersChoosing||!partners.started){lobby(now);if(partners.disconnected(now)){overlay("LINK LOST","Move closer and try again","B: library");}return true;}
  const Game &g=partners.game;const Game &prev=partners.previous;char textb[44];
  snprintf(textb,sizeof(textb),"%02u/32  %s",g.level+1,Game::name(g.level));small(5,3,textb,TFTUI::TEXT);
  snprintf(textb,sizeof(textb),"PLAYERS: %u   KEY: %s",g.playerCount,g.key?"YES":"NO");small(5,14,textb,g.key?TFTUI::GREEN:TFTUI::MUTED);
  // World indicator
  snprintf(textb,sizeof(textb),"WORLD %u",g.level/8+1);small(200-int(strlen(textb))*6,3,textb,TFTUI::MUTED);

  // Render tiles
  for(int y=0;y<H;++y)for(int x=0;x<W;++x){uint8_t t=g.tiles[y][x];if(t!=AIR)renderTile(x,y,t,g.pressure(x,y),now);}

  const int interval=partners.link.host?33:80;uint32_t mix=now-partners.interpolationAt;if(mix>uint32_t(interval))mix=interval;
  // Crates
  for(int i=0;i<g.crateCount;++i){int x=(prev.crates[i].x+(g.crates[i].x-prev.crates[i].x)*int(mix)/interval)*2/(3*FP),y=30+(prev.crates[i].y+(g.crates[i].y-prev.crates[i].y)*int(mix)/interval)*2/(3*FP);c().fillRoundRect(x,y,8,8,2,GOLD);c().drawRect(x+1,y+1,6,6,0x9B20);}
  // Players
  for(int i=0;i<g.playerCount;++i){int x=(prev.players[i].x+(g.players[i].x-prev.players[i].x)*int(mix)/interval)*2/(3*FP),y=30+(prev.players[i].y+(g.players[i].y-prev.players[i].y)*int(mix)/interval)*2/(3*FP);bool moving=g.players[i].vx!=0||g.players[i].vy!=0;bool grabbed=g.players[i].grabbedBy>=0;person(x,y,i,i==partners.local(),g.ticks,moving,grabbed);}
  if(partners.disconnected(now)){overlay("LINK LOST","Partner disconnected","B: library");}
  else if(partnersClosing){overlay("SEE YOU!","Returning to library","");}
  else if(partners.stalled(now)){overlay("RECONNECTING","Both games are frozen","Keep consoles nearby");}
  else if(partners.paused()){overlay("PAUSED","A: resume    DOWN: retry","B: leave together");}
  else if(g.stage==FAILED){overlay("TRY TOGETHER","A: restart this room","UP: pause");}
  else if(g.stage==CLEARED||g.stage==COMPLETE){for(int i=0;i<22;++i)c().fillRect((i*37+now/43)%230+5,(i*19+now/23)%100+25,2,3,i&1?CYAN:CORAL);overlay(g.stage==COMPLETE?"GREAT PARTNERS!":"ROOM CLEAR!",g.stage==COMPLETE?"All 32 rooms complete":"You all made it!",g.stage==COMPLETE?"A: play again  UP: pause":"A: next room  UP: pause");}
  else if(g.ticks<100){c().fillRoundRect(10,29,220,14,3,TFTUI::BG);center(32,Game::hint(g.level),TFTUI::MUTED,nullptr);}
  return true;
}

#else
void draw(uint32_t){centerText(8,"POCKET PARTNERS");centerText(30,"Use TFT consoles");centerText(52,"B: BACK");}
#endif
}
