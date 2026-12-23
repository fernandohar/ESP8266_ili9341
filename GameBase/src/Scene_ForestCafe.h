#pragma once
#include "GameScene.h"
#include "GameResult.h"
#include "Input.h"
#include "TouchInput.h"
#include "CafeArt.h"
#include "SoundPlayer.h"

// Static storage: the audio task reads these sequences asynchronously.
namespace CafeSounds {
  static constexpr Buzzer::Step pop[]={{392,12},{523,30}};
  static constexpr Buzzer::Step snap[]={{494,12},{659,30}};
  static constexpr Buzzer::Step click[]={{587,12},{784,30}};
  static constexpr Buzzer::Step bell[]={{1047,38},{0,9},{1568,65}};
  static constexpr Buzzer::Step error[]={{440,35},{370,35},{294,50},{0,25},{220,90}};
  static constexpr Buzzer::Cue layers[]={{pop,2,1},{snap,2,1},{click,2,1}};
  static constexpr Buzzer::Cue served={bell,3,2}, wrong={error,5,3};
}

class Scene_ForestCafe : public GameScene {
  static constexpr uint16_t ink=0x3904,cream=0xffb8,green=0x22c8;
  enum Food : uint8_t { Base, Patty, Tomato, Lettuce, Top };
  static constexpr int limit=15000, goal=5, freezeMs=500;
  Food order[6],plate[6];
  int count,layers,burgers,remaining,miss,bounce;
  uint32_t last;
  bool paused,touching,finished;
  uint16_t row[240];

  void newOrder(){
    static const Food recipes[][4]={
      {Tomato,Patty,Lettuce,Base},{Patty,Lettuce,Tomato,Base},
      {Tomato,Patty,Lettuce,Patty},{Lettuce,Tomato,Patty,Tomato},
      {Patty,Tomato,Tomato,Lettuce},{Lettuce,Patty,Lettuce,Tomato},
      {Tomato,Lettuce,Patty,Base},{Patty,Patty,Tomato,Lettuce}
    };
    const Food *recipe=recipes[burgers % (sizeof recipes/sizeof recipes[0])];
    count=recipe[3]==Base?5:6;
    order[0]=plate[0]=Base;
    memcpy(order+1,recipe,count-2);
    order[count-1]=Top;
    layers=1;
    bounce=miss=0;
  }
  void label(const char *s,int x,int y,int size=2,uint16_t color=cream){
    _tft->setTextDatum(MC_DATUM);
    _tft->setTextSize(size);
    _tft->setTextColor(color);
    _tft->drawString(s,x,y,1);
    _tft->setTextSize(1);
    _tft->setTextDatum(TL_DATUM);
  }
  void button(int x,int y,int w,int h,const char *s,uint16_t color,int size=2){
    _tft->fillRoundRect(x,y,w,h,6,ink);
    _tft->fillRoundRect(x+2,y+2,w-4,h-5,4,color);
    label(s,x+w/2,y+h/2,size);
  }
  void tile(int id,int cx,int bottom,int y,int width=64,int height=32){
    int j=y-bottom+height;
    if(j<0 || j>=height)return;
    const auto *line=CafeArt::tiles+2048*id+64*(j*32/height);
    for(int i=0;i<width;i++){
      uint16_t c=line[i*64/width];
      if(c)row[cx-width/2+i]=c;
    }
  }
  void stack(const Food *food,int n,int cx,int bottom,int y,bool small){
    for(int i=0;i<n;i++){
      int lift=!small && i==n-1?bounce:0;
      tile(food[i],cx,bottom-lift,y,small?54:64,small?25:30);
      bottom-=(small?8:9)-(food[i]==Base?3:0);
    }
  }
  void paint(int start=0,int end=209){
    for(int y=start;y<end;y++){
      memcpy(row,CafeArt::background+240*y,sizeof row);
      if(y>=36 && y<105)stack(order,count,164,103,y,true);
      if(y>=120 && y<199)stack(plate,layers,120,197,y,false);
      _tft->pushImage(0,y,240,1,row);
    }
    if(start==0){
      char total[24];
      snprintf(total,sizeof total,"%d / %d",burgers,goal);
      button(5,4,110,25,total,burgers>=goal?green:0x82e5);
      button(166,4,69,25,"II PAUSE",green,1);
    }
  }
  void controls(){
    static const Food ids[]={Tomato,Lettuce,Patty};
    static const uint16_t colors[]={0xc905,0x2409,0x2298};
    static const char *keys[]={"LEFT","HOME","RIGHT"};
    static const char *names[]={"TOMATO","LETTUCE","PATTY"};
    _tft->fillRect(0,209,240,111,ink);
    for(int i=0;i<3;i++){
      int cx=40+i*80;
      _tft->fillRoundRect(cx-38,239,76,79,6,colors[i]);
      label(keys[i],cx,252);
      for(int y=262;y<295;y++){
        for(int x=cx-32;x<cx+32;x++)row[x]=colors[i];
        tile(ids[i],cx,291,y);
        _tft->pushImage(cx-32,y,64,1,row+cx-32);
      }
      label(names[i],cx,305,1);
    }
  }
  void timer(){
    char t[12];
    int tenths=(remaining+99)/100;
    snprintf(t,sizeof t,"%d.%ds",tenths/10,tenths%10);
    button(117,4,47,25,t,remaining<=2000?0xc905:green,1);
    int width=232*remaining/limit;
    if(width)_tft->fillRect(4,211,width,5,remaining<=2000?0xf942:0xff27);
    if(width<232)_tft->fillRect(4+width,211,232-width,5,0x7285);
  }
  void statusLine(){
    _tft->fillRect(0,217,240,21,ink);
    char msg[32];
    if(miss){
      _tft->fillRect(0,217,240,21,0xc905);
      snprintf(msg,sizeof msg,"FROZEN 0.%ds",(miss+99)/100);
      label(msg,120,227,2);
      return;
    }
    snprintf(msg,sizeof msg,"%d BURGERS  %d COINS",burgers,baseCoins()+bonus());
    label(burgers?msg:"5 BURGERS IN 15s",120,227,2);
  }
  int baseCoins() const {return burgers>=goal?10:GAME_LOSS_CONSOLATION_COINS;}
  int bonus() const {return burgers>goal?(burgers-goal)*5:0;}
  void redraw(){
    paint();controls();timer();statusLine();
    last=millis();
  }
  void finish(){
    finished=true;
    bool won=burgers>=goal;
    int total=baseCoins()+bonus();
    GameResult::report(won?GAME_RESULT_WIN:GAME_RESULT_LOSS,total);
    SoundPlayer::play(won?Buzzer::Win:Buzzer::Over);
    timer();
    _tft->fillRect(0,209,240,111,ink);
    label("HOME OR TAP OK",120,292,2);
    _tft->fillRoundRect(10,46,220,224,12,ink);
    _tft->fillRoundRect(14,50,212,216,9,cream);
    label(won?"YOU WIN!":"TIME UP!",120,76,2,won?green:ink);
    char line[32];
    snprintf(line,sizeof line,"%d / %d BURGERS",burgers,goal);
    label(line,120,103,2,ink);
    snprintf(line,sizeof line,"Coins earned %3d",baseCoins());
    label(line,120,134,2,ink);
    snprintf(line,sizeof line,"Bonus       +%3d",bonus());
    label(line,120,156,2,ink);
    _tft->fillRect(28,172,184,2,ink);
    snprintf(line,sizeof line,"Total        %3d",total);
    label(line,120,190,2,green);
    button(48,210,144,46,"OK",green);
  }
 public:
  explicit Scene_ForestCafe(TFT_eSPI *screen){_tft=screen;}
  void initScene() override {
    paused=finished=false;
    touching=true;
    burgers=0;
    remaining=limit;
    newOrder();
    redraw();
  }
  void render() override {}
  void update(boolean down,boolean *change,int *next) override {
    uint16_t x,y;
    bool tap=down && !touching && getTouchPoint(_tft,&x,&y);
    touching=down;
    if(finished){
      if(Input::current().homePressed || (tap && x>=48 && x<192 && y>=210 && y<256)){
        *change=true;
        *next=SCENE_PET_TOTORO; // The Play picker belongs to the pet scene.
      }
      return;
    }
    if(paused){
      if(!tap || x<36 || x>=204)return;
      if(y>=125 && y<173){paused=false;redraw();}
      else if(y>=183 && y<231){*change=true;*next=SCENE_PET_TOTORO;}
      return;
    }
    uint32_t now=millis(),dt=now-last;
    last=now;
    int elapsed=dt>limit?limit:int(dt);
    int previous=remaining;
    remaining-=elapsed;
    if(remaining<=0){remaining=0;finish();return;}
    if((previous+99)/100!=(remaining+99)/100)timer();
    // Both clocks advance during a penalty and stop together while paused.
    if(miss){
      int tenths=(miss+99)/100;
      miss=elapsed>=miss?0:miss-elapsed;
      if((miss+99)/100!=tenths)statusLine();
    }
    if(tap && y<160){
      paused=true;
      _tft->fillRoundRect(26,76,188,166,8,ink);
      _tft->fillRoundRect(29,79,182,160,6,0x8286);
      label("PAUSED",120,99);
      label("5 burgers in 15 seconds",120,115,1);
      button(36,125,168,48,"RESUME",green);
      button(36,183,168,48,"QUIT",0xb369);
      return;
    }
    if(miss)return;
    if(bounce){bounce-=2;paint(120,199);}
    const auto &k=Input::current();
    if(!k.leftPressed && !k.homePressed && !k.rightPressed)return;
    Food pressed=k.leftPressed?Tomato:k.homePressed?Lettuce:Patty;
    if(pressed!=order[layers]){
      miss=freezeMs;
      SoundPlayer::play(CafeSounds::wrong);
      statusLine();
      return;
    }
    plate[layers++]=pressed;
    if(layers==count-1){
      ++burgers;
      SoundPlayer::play(burgers==goal?Buzzer::LevelUp:burgers>goal?Buzzer::Bonus:CafeSounds::served);
      newOrder();
      paint(0,199);
      statusLine();
      timer();
      return;
    }
    miss=0;
    bounce=4;
    SoundPlayer::play(CafeSounds::layers[layers-2]);
    paint(120,199);statusLine();
  }
};
