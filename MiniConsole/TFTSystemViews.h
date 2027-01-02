#pragma once
// Included inside TFTUI, shared palette and 240 x 135 canvas.
int scrollStart(int at,int count,int rows=5){
  int first=at-rows/2;
  if(first+rows>count)first=count-rows;
  return first<0?0:first;
}
void listPosition(int index,int count){
  char label[14];snprintf(label,sizeof(label),"%d / %d",index+1,count);
  small(230-6*strlen(label),10,label);
}
void systemMenu(){
  heading(AutoSleepApp::manualFailed?"SLEEP FAILED":"SYSTEM");
  const char *items[SYSTEM_ITEM_COUNT]={"Settings","Play Together","Saved games","Statistics","All games",
    "How to play","Button test","Sleep now","Tetris","Tools"};
  listPosition(systemItem,SYSTEM_ITEM_COUNT);
  const int start=scrollStart(systemItem,SYSTEM_ITEM_COUNT);
  for(int i=start;i<start+5;++i) {
    const char *hint = i == SYSTEM_TETRIS && !gameVisible(BLOCKS) ? "Hidden" : systemItem == i ? ">" : nullptr;
    compactRow(43+(i-start)*18,items[i],hint,systemItem==i);
  }
  footer(AutoSleepApp::manualPending?"RELEASE A TO SLEEP":"A: OPEN        B: LIBRARY");
}
bool quick(){
  if(!QuickPanel::visible)return false;
  usePalette(menuTheme);c().setRotation(flipped?2:0);c().fillScreen(BG);
  heading(AutoSleepApp::manualFailed?"SLEEP FAILED":soundSaveFailed||musicSaveFailed||
    TFTDisplayOptions::saveFailed||AutoSleepApp::saveFailed?"SAVE FAILED":"QUICK SETTINGS");
  char percent[9],minutes[8];
  snprintf(percent,sizeof(percent),"%u%%",TFTDisplayOptions::brightness);
  const char *labels[]={"Brightness","Sound","Music","Auto sleep","Sleep now"};
  const char *values[]={percent,soundMuted?"Off":"On",musicEnabled?"On":"Off",AutoSleepApp::value(minutes),">"};
  for(int i=0;i<5;++i)compactRow(43+18*i,labels[i],values[i],QuickPanel::item==i);
  footer(AutoSleepApp::manualPending?"RELEASE A TO SLEEP":QuickPanel::item==4?
    (PlayStats::soloRace()?"A: SLEEP ENDS RACE   B: BACK":"A: SLEEP   B: BACK"):"L/R: CHANGE   B: BACK");
  return true;
}
void saveBrowser(){
  using namespace SaveBrowser;
  heading("SAVED GAMES");
  if(!count){center(65,"No saves yet");center(88,"Pause a game to save",MUTED);}
  else{
    listPosition(selected,count);
    const int start=scrollStart(selected,count);
    for(int i=start;i<start+5&&i<count;++i)
      compactRow(43+(i-start)*18,GAME_NAMES[ids[i]],selected==i?">":nullptr,selected==i);
  }
  footer(failed?"SAVE UNAVAILABLE":count?"A: RESUME    B: BACK":"B: BACK");
}
void duration(char *out,uint32_t seconds){
  if(seconds>=3600)snprintf(out,20,"%luh %02lum",(unsigned long)(seconds/3600),(unsigned long)(seconds/60%60));
  else snprintf(out,20,"%lum %02lus",(unsigned long)(seconds/60),(unsigned long)(seconds%60));
}
void stats(){
  namespace P=PlayStats;
  const char *titles[]={"STATISTICS","PLAYTIME","WIRELESS","MILESTONES","PLAYED WITH","HIGH SCORES"};
  char value[36];
  heading(titles[P::page]);listPosition(P::page,6);
  auto &d=P::data;
  if(P::page==0){
    duration(value,P::total());
    center(59,value,ACCENT,&FreeSansBold18pt7b);
    center(76,"TOTAL PLAYTIME",MUTED,nullptr);
    int most=-1;
    for(int i=0;i<GAME_COUNT;++i)if(gameVisible(i)&&P::playtime(TFTLibrary::slot(i)) &&
       (most<0||P::playtime(TFTLibrary::slot(i))>P::playtime(TFTLibrary::slot(most))))most=i;
    center(93,"MOST PLAYED",MUTED,nullptr);
    center(113,most<0?"No sessions yet":GAME_NAMES[most],TEXT,&FreeSansBold9pt7b);
  }else if(P::page==1){
    uint8_t games[GAME_COUNT];
    int count=TFTLibrary::list(TFTLibrary::All,games);
    for(int i=1;i<count;i++){
      int j=i;while(j && P::playtime(TFTLibrary::slot(games[j]))>P::playtime(TFTLibrary::slot(games[j-1]))){
        uint8_t tmp=games[j];games[j]=games[j-1];games[j-1]=tmp;--j;
      }
    }
    const int start=scrollStart(P::focus,count);
    for(int i=start;i<count&&i<start+5;i++){
      int id=games[i];duration(value,P::playtime(TFTLibrary::slot(id)));
      const char *name=id==SWITCHBACK?"Switchback":id==MOTORWAYS?"Motorways":id==PARTNERS?"Partners":id==PINE_DIVIDE?"Trail":GAME_NAMES[id];
      compactRow(43+(i-start)*18,name,value,i==P::focus);
    }
  }else if(P::page==2){
    const char *labels[]={"Wins","Losses","Draws","Co-op clears"};
    uint32_t vals[]={d.wins,d.losses,d.draws,d.clears};
    for(int i=0;i<4;++i){snprintf(value,sizeof(value),"%lu",(unsigned long)vals[i]);row(44+i*22,labels[i],value,false);}
  }else if(P::page==3){
    int start=scrollStart(P::focus,P::GoalCount);
    for(int i=start;i<start+5;i++){
      int y=43+(i-start)*18;
      compactRow(y,P::Goals[i],nullptr,i==P::focus);
      c().fillCircle(216,y-6,4,(d.badges&(1<<i))?GREEN:BORDER);
    }
  }else if(P::page==4){
    if(!d.peers[0][0])center(74,"No players yet");
    for(int i=0;i<P::FriendCount;++i)if(d.peers[i][0])compactRow(43+i*18,d.peers[i],nullptr,false);
  }else{
    const char *games[]={"SNAKE","TETRIS","BREAKOUT","INVADERS","MOTORWAYS"};
    const uint32_t mine[]={best,blocksBest,breakoutBest,invadersBest,motorBest};
    for(int i=0;i<Together::Records;++i){
      int y=36+i*17;
      bool ahead=d.rivals[i]>mine[i];
      small(9,y,games[i],TEXT);
      small(87,y,ahead?d.leaders[i]:mine[i]?"YOU":"-",ahead?MUTED:ACCENT);
      snprintf(value,sizeof(value),"%lu",(unsigned long)(ahead?d.rivals[i]:mine[i]));
      small(230-6*strlen(value),y,value,TEXT);
    }
  }
  footer(P::failed?"SAVE FAILED":P::page==1||P::page==3?"L/R: PAGE   U/D: SCROLL   B: BACK":"L/R: PAGE    B: BACK");
}
void together(){
  namespace T=TogetherApp;
  auto &g=T::group;auto &r=g.room;char label[40];
  if(T::page==T::Choose){
    heading("PLAY TOGETHER");
    row(51,"Host","Start a group",T::hosting);
    row(76,"Join","Find a group",!T::hosting);
    snprintf(label,sizeof(label),"CH %u   %s   2-5 PLAYERS",BattleRadio::gameProfile.channel,
      BattleRadio::gameProfile.longRange?"LR":"STANDARD");
    center(102,T::error?"Check games and radio":label,T::error?AMBER:MUTED,nullptr);
    footer("A: SELECT     B: LIBRARY");return;
  }
  if(!r.room||r.phase==ConsoleRoom::Closed||r.local>=5||g.returning||T::page==T::Closing){
    heading("PLAY TOGETHER");
    center(73,T::page==T::Closing?"Leaving...":r.phase==ConsoleRoom::Closed?"Group closed":
      g.returning?"Returning...":r.room?"Joining...":"Finding a host...");
    footer("B: LEAVE");return;
  }
  text(8,19,T::Titles[g.choice],ACCENT,&FreeSansBold9pt7b);
  if(g.choice==Together::Race)snprintf(label,sizeof(label),"%s",Switchback::terrainName(Switchback::Terrain(g.option%3)));
  else if(g.choice==Together::Partners)snprintf(label,sizeof(label),"ROOM %u",g.option+1);
  else if(g.choice==Together::Battle)snprintf(label,sizeof(label),"SPEED %u",g.option+1);
  else snprintf(label,sizeof(label),"2-5 PLAYERS");
  small(231-6*strlen(label),10,label);
  small(10,26,"PLAYER       VOTE   WINS   LINK  READY");
  int y=41;
  for(int i=0;i<5;++i)if(r.seats[i].token){
    if(i==r.local)c().fillRoundRect(6,y-2,228,13,4,PANEL);
    small(10,y,r.seats[i].name,i==r.local?ACCENT:TEXT);
    small(88,y,T::Short[(i==r.local&&!r.host)?g.vote:g.votes[i]]);
    snprintf(label,sizeof(label),"%u",g.wins[i]);small(138,y,label,TEXT);
    int bars=g.signal[i];
    if(i==0&&r.host)small(171,y,"HOST",MUTED);
    else if(bars<0 && bars!=-128){for(int k=0;k<4;k++)c().fillRect(174+4*k,y+6-2*k,3,2+2*k,bars>=-92+10*k?GREEN:BORDER);}
    else small(175,y,"--");
    c().fillCircle(218,y+3,3,r.ready&(1<<i)?GREEN:BORDER);
    y+=13;
  }
  const char *info=!(g.common&(1<<g.choice))?"GAME NOT INSTALLED ON ALL CONSOLES":
    !g.allowed()?"TOO MANY PLAYERS FOR THIS GAME":r.host?"L/R: GAME   U/D: OPTIONS":"L/R: VOTE   A: TOGGLE READY";
  center(111,info,g.allowed()?MUTED:AMBER,nullptr);
  footer(r.host?(r.canStart()&&g.allowed()?"A: START      B: CLOSE GROUP":"WAITING FOR PLAYERS    B: CLOSE"):"B: LEAVE GROUP");
}
