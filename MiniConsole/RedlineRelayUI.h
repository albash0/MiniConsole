#pragma once

namespace RedlineUI {
using namespace TFTUI;
struct District {
  const char *name;
  uint16_t sky, far, near, rail, trim, window, surge;
};
constexpr District Districts[]={
  {"Market Line",0x20C9,0x31AF,0x414D,0x3A2B,0xFE85,0xCB0A,0xF981},
  {"Storm Port",0x112B,0x226F,0x2269,0x324B,0x4EDF,0x3CDA,0xAC7F},
  {"Cinder Belt",0x2869,0x4A0E,0x494D,0x4A09,0xFD0B,0xE28B,0xFB00}
};

void timeText(char (&out)[12],uint16_t ticks) {
  const unsigned seconds=ticks/60;
  snprintf(out,sizeof(out),"%u.%02u",seconds,(ticks%60)*100/60);
}
void badge(int x,int y,uint8_t rank){
  static constexpr uint16_t metal[]={0x4208,0xC38B,0xC69B,0xFEA7};
  c().fillCircle(x,y,4,metal[rank]);
  if(rank)c().drawPixel(x-1,y-1,0xFFFF);
}
void drawCampaign() {
  using namespace RedlineApp;
  TFTUI::heading("REDLINE RELAY");
  const int district=stage/Redline::DistrictSize, first=district*Redline::DistrictSize;
  text(9,49,Districts[district].name,TEXT);
  for(int i=0;i<Redline::DistrictSize;++i){
    const int x=9+i*38, level=first+i;
    const bool ready=level<progress.unlocked;
    c().fillRoundRect(x,58,34,24,4,level==stage?ACCENT:PANEL);
    char index[4];snprintf(index,sizeof(index),"%u",i+1);
    small(x+13,66,ready?index:"-",level==stage?BG:ready?TEXT:MUTED);
    badge(x+17,90,Redline::Progress::medal(level,progress.best[level]));
  }
  char line[12];
  timeText(line,progress.best[stage]);
  small(9,105,Redline::Stages[stage].name,TEXT);
  if(progress.best[stage])small(223-int(strlen(line))*6,105,line,TEXT);
  footer("L/R: STAGE   U/D: AREA   A: RUN");
}
void landscape(const District &district,int camera,int area,uint32_t now) {
  c().fillScreen(district.sky);
  c().fillCircle(182-camera/33,49,18,district.far);
  for(int i=-1;i<7;++i){
    const int strip=camera/4+i*46;
    const int x=i*46-(camera/4)%46;
    const unsigned seed=(unsigned(strip/46)*65537u)^0x1516;
    const int h=15+seed%37;
    if(area==1){
      c().drawLine(x,85-h,x,114,district.far);
      c().drawLine(x,85-h,x+40,78-h,district.far);
      c().drawFastVLine(x+37,78-h,18,district.far);
      c().fillRect(x+17,94,28,18,district.near);
    }else if(area==2){
      c().fillRect(x+13,94-h,12,h+18,district.far);
      c().fillTriangle(x,94,x+16,80-h/2,x+44,94,district.near);
      c().fillRect(x,94,44,20,district.near);
      c().drawFastHLine(x+18+(now/90+i)%4,91-h,8,district.window);
    }else {
      c().fillRect(x,98-h,28,h+19,district.far);
      c().fillRect(x+16,100-h/2,27,h/2+19,district.near);
      for(int y=101-h;y<92;y+=9){
        c().fillRect(x+6,y,4,3,district.window);
        c().fillRect(x+17,y,3,3,district.window);
      }
    }
  }
  if(area==1)for(int i=0;i<8;++i)c().drawFastHLine((i*49+camera/3)%240,120+i%4*3,17,district.window);
}
void stageArt(const District &d,int camera,uint32_t now) {
  using namespace RedlineApp;
  using namespace Redline;
  auto span=[&](int x,int length,int y){
    if(length<=0)return;
    c().fillRect(x,y,length,7,d.rail);
    c().drawFastHLine(x,y,length,d.trim);
    for(int n=0;n<length;n+=12)c().drawFastVLine(x+n,y+3,6,d.far);
  };
  for(int i=camera/Segment;i<=camera/Segment+2&&i<Sections;++i){
    const auto &spec=feature(stage,i);
    int x=i*Segment-camera;
    if(spec.gapFrom==Missing)span(x,Segment,Ground);
    else{
      span(x,spec.gapFrom,Ground);span(x+spec.gapTo,Segment-spec.gapTo,Ground);
      c().drawFastVLine(x+spec.gapFrom-1,Ground,18,d.rail);
      c().drawFastVLine(x+spec.gapTo,Ground,18,d.rail);
      if(i%2)c().drawLine(x+spec.gapFrom,Ground+16,x+spec.gapTo,Ground+21,d.far);
    }
    if(spec.deckFrom!=Missing)span(x+spec.deckFrom,spec.deckTo-spec.deckFrom,spec.deckY);
    if(spec.archFrom!=Missing){
      c().fillRoundRect(x+spec.archFrom,Ground-32,spec.archTo-spec.archFrom,24,2,d.rail);
      c().drawFastHLine(x+spec.archFrom,Ground-9,spec.archTo-spec.archFrom,d.trim);
      for(int offset=spec.archFrom+3;offset<spec.archTo-4;offset+=8){
        c().drawLine(x+offset,Ground-13,x+offset+4,Ground-20,0xFE87);
      }
    }
    if(spec.anchor!=Missing){
      c().drawFastVLine(x+spec.anchor,spec.anchorY-13,13,d.far);
      c().drawCircle(x+spec.anchor,spec.anchorY,5,d.trim);
      c().fillCircle(x+spec.anchor,spec.anchorY,2,0xFFFF);
      if(run.grip&&int(run.x/Unit)-i*Segment<spec.anchor+38&&int(run.x/Unit)-i*Segment>spec.anchor-100)
        c().drawLine(x+spec.anchor,spec.anchorY,run.x/Unit-camera,run.y/Unit-10,d.trim);
    }
    if(i%6==0&&i>0){
      c().drawFastVLine(x+20,Ground-22,22,0xDFFF);
      c().fillTriangle(x+20,Ground-22,x+33,Ground-18,x+20,Ground-13,i<=run.checkpoint?0x77E7:d.trim);
    }
  }
  const int finish=Finish-camera;
  if(finish<240){
    c().drawFastVLine(finish,50,Ground-50,d.trim);
    for(int i=0;i<9;++i)c().fillRect(finish+2+(i%3)*4,50+(i/3)*4,4,4,i%2?0xFFFF:0x0800);
  }
  const int wave=run.surge/Unit-camera;
  if(wave>-12){
    if(wave>0)c().fillRect(0,15,wave,120,UITheme::blend(d.sky,d.surge,110));
    for(int y=17;y<132;y+=5){
      const int x=wave+(y*13+now/24)%9;
      c().drawFastHLine(x-6,y,9,d.surge);
    }
  }
  const int x=run.x/Unit-camera,y=run.y/Unit,h=run.sliding?6:14;
  if(!run.recovery||now%130<75){
    if(run.vx>172)c().drawFastHLine(x-15,y-4,9,d.trim);
    c().fillRoundRect(x-4,y-h,9,h,2,0xFFFF);
    c().fillRect(x-3,y-h+2,7,3,0xFBA9);
    c().drawPixel(x+2,y-h+2,0x1103);
  }
}
void draw(uint32_t now) {
  using namespace RedlineApp;
  if(page==Campaign){drawCampaign();return;}
  const auto &d=Districts[stage/Redline::DistrictSize];
  landscape(d,camera,stage/Redline::DistrictSize,now);
  stageArt(d,camera,now);
  c().fillRect(0,0,240,15,0x0882);
  char line[12];timeText(line,run.ticks);
  small(5,4,Redline::Stages[stage].name,0xFFFF);
  c().fillRoundRect(102,4,58,7,3,0x424B);
  int lead=(run.x-run.surge)/Redline::Unit;
  if(lead>4)c().fillRoundRect(103,5,(lead>270?270:lead)*55/270+1,5,2,lead<55?d.surge:d.trim);
  small(196,4,line,0xFFFF);
  if(stage==0&&run.x/Redline::Unit<450)small(6,123,"A: JUMP  DOWN: SLIDE  B: GRAPPLE",0xFFFF);
  if(page==Running)return;
  c().fillRoundRect(22,32,196,72,6,0x0882);
  c().drawRoundRect(22,32,196,72,6,d.trim);
  if(page==Paused){
    center(58,"Relay paused",0xFFFF);
    small(38,80,"A: RUN   B: EXIT   L: RETRY",0xFFFF);
  }else {
    center(57,stage+1==Redline::StageCount?"Campaign clear":"Stage clear",0xFFFF);
    badge(65,72,Redline::Progress::medal(stage,run.ticks));
    small(74,69,line,0xFFFF);
    small(132,69,saveFailed?"SAVE FAILED":RedlineApp::best?"NEW BEST":"",d.trim);
    small(38,89,"A: NEXT   B: MAP   L: RETRY",0xFFFF);
  }
}
}
