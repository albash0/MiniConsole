#pragma once
namespace QuickPanel {
bool visible=false;
uint8_t item=0;
bool available(){
  if(battleMode||BattleRadio::running)return false;
  if(screen==NEW_PAUSED && menuItem==MOTORWAYS && (motorPauseItem==1||motorPauseItem==2))return false;
#ifdef MINICONSOLE_GAME_BOY
  if(screen==GB_PAUSE)return true;
#endif
#ifdef MINICONSOLE_SNES
  if(screen==SNES_PAUSE && SnesMenu::pauseChoice!=3)return true;
#endif
  return screen==PAUSED || screen==NEW_PAUSED || screen==BLOCKS_PAUSED ||
    (PlayStats::soloRace() && SwitchbackApp::paused);
}
void open(){visible=true;item=0;}
bool handle(uint32_t now){
  if(!visible){
    if(available()&&buttons[RIGHT].pressed){open();return true;}
    return false;
  }
  if(buttons[B].pressed){visible=false;return true;}
  const int v=int(buttons[DOWN].pressed)-int(buttons[UP].pressed);
  if(v)item=(item+5+v)%5;
  const bool a=buttons[A].pressed;
  int d=int(buttons[RIGHT].pressed||buttons[RIGHT].repeated)-int(buttons[LEFT].pressed||buttons[LEFT].repeated);
  if(!d&&!a)return true;
  switch(item){
    case 0:TFTDisplayOptions::adjust(a?1:d,a,now);break;
    case 1:saveSoundMuted(a?!soundMuted:d<0,now);break;
    case 2:saveMusicEnabled(a?!musicEnabled:d>0,now);break;
    case 3:AutoSleepApp::adjust(a?1:d,a,now);break;
    case 4:if(a)AutoSleepApp::requestSleep();break;
  }
  return true;
}
}
namespace SaveBrowser {
uint8_t ids[GAME_COUNT]{},count=0,selected=0;
bool failed=false;
void open(){
  count=selected=0;failed=false;
  for(uint8_t id=0;id<GAME_COUNT;++id){
    if(gameVisible(id)&&canResumeFrom(id==SNAKE?PLAYING:id==BLOCKS?BLOCKS_PLAYING:NEW_PLAYING,id)&&
       loadGameSave(checkpointId(id)))ids[count++]=id;
  }
  loadCheckpoint();
  changeScreen(SAVE_BROWSER);
}
void handle(uint32_t now){
  if(buttons[B].pressed){changeScreen(SYSTEM_MENU);return;}
  if(!count)return;
  int v=int(buttons[DOWN].pressed)-int(buttons[UP].pressed);
  if(v)selected=(selected+count+v)%count;
  if(buttons[A].pressed){
    if(!loadGameSave(checkpointId(ids[selected]))){failed=true;return;}
    menuItem=ids[selected];TFTLibrary::shelf=TFTLibrary::All;
    TFTLibrary::record(menuItem);battleMode=false;
    resumeCheckpoint(now);
  }
}
}
