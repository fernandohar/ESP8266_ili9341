#pragma once
#include "GameScene.h"
#include "GameResult.h"
#include "Input.h"
#include "TouchInput.h"
#include "TrafficRace.h"
#include "SpriteSheet.h"
#include "image_pet_forest.h"
#include "sprite_growth_blue.h"
#include "sprite_growth_grey.h"
#include "sprite_growth_white.h"

// SoundPlayer queues pointers, so cues and notes must outlive the scene.
namespace RaceSounds {
using namespace Buzzer;
static constexpr Step goNotes[]={{660,48},{880,48},{1320,105}};
static constexpr Step slowNotes[]={{988,62},{0,48},{988,62}};
static constexpr Step stopNotes[]={{494,60},{330,110}};
static constexpr Step leftNotes[]={{392,18},{262,18}};
static constexpr Step rightNotes[]={{466,18},{311,18}};
static constexpr Cue go={goNotes,3,2}, slow={slowNotes,3,2}, stop={stopNotes,2,2};
static constexpr Cue leftTap={leftNotes,2,1}, rightTap={rightNotes,2,1};
}

class Scene_TrafficRace : public GameScene {
  using Race = TrafficRace;
  Race race;
  bool touching = true;
  static constexpr uint16_t ink=0x21e6, sand=0xf612, cream=0xffdc;

  void label(const char *s,int x,int y,int size=2,uint16_t color=cream) {
    _tft->setTextDatum(MC_DATUM);
    _tft->setTextSize(size);
    _tft->setTextColor(color);
    _tft->drawString(s,x,y,1);
    _tft->setTextSize(1);
    _tft->setTextDatum(TL_DATUM);
  }

  void panel(int x,int y,int w,int h,uint16_t c) {
    _tft->fillRoundRect(x,y,w,h,9,0x3924);
    _tft->fillRoundRect(x+2,y+2,w-4,h-5,7,0xb368);
    _tft->fillRoundRect(x+4,y+4,w-8,h-10,5,c);
  }
  void signal() {
    char score[8];
    panel(3,4,59,42,ink);
    label("ROUND",32,16,1);
    snprintf(score,sizeof(score),"%d/3",race.roundNumber);
    label(score,32,31,2,0xff23);
    panel(178,4,59,42,ink);
    label("WINS",207,16,1);
    snprintf(score,sizeof(score),"%d",race.wins);
    label(score,207,31,2,0xff23);
    panel(65,4,110,42,ink);
    const uint16_t colors[]={0xfa28,0xff00,0x57ec};
    for(int i=0;i<3;i++) {
      int x=90+30*i;
      bool on=race.phase==Race::Ready || int(race.phase)==3-i;
      _tft->fillCircle(x,24,13,0x1083);
      _tft->fillCircle(x,24,11,on?colors[i]:0x42a9);
      if(on) _tft->fillCircle(x-4,20,3,cream);
    }
    panel(70,46,100,30,0x51e5);
    const char *words[]={"READY","RUN!","CAUTION","STOP","FINISH"};
    label(words[race.phase],120,60);
  }
  void lane(int i,int from,int to) {
    uint16_t row[240];
    int top=80+64*i;
    for(int j=0;j<64;j++){
      int y=top+j;
      spriteAssetRow(&pet_forest,0,242+j%54,240,row);
      for(int x=from;x<to;x++){
        int edge=(x/8*17+i*7)%5;
        if(j>=12+edge && j<59-edge){
          int k=((x/3*139+j*73+i*37) ^ (j*x/4))%257;
          row[x]=j<15+edge?0xd50c:j>=56-edge?0xf6f3:k<6?0xe58e:k<12?0xff36:0xf650;
          if(x>=208 && x<220) row[x]=((x/6+j/6)&1)?cream:ink;
          if(x==40 || x==41) row[x]=cream;
        }
        if(j>=3 && j<=9 && (x+19*i)%51<7){
          int a=(x+19*i)%51-3,b=j-6;
          if(a*a+b*b<=10) row[x]=(a*a+b*b<=2)?0xfd23:cream;
        }
      }
      _tft->pushImage(from,y,to-from,1,row+from);
    }
  }

  void runner(int i) {
    int x=36+3*race.steps[i],floor=136+64*i;
    int l=x<40?0:x-40,r=x+32;
    lane(i,l,r);
    _tft->fillRoundRect(x-21,floor-4,42,6,3,0xc4aa);
    bool moving=race.canRun() && race.steps[i] && !race.out[i];
    int pose=moving?race.steps[i]%2:3;
    struct Model {
      const SpriteAsset *art;
      const SpriteBitmapRegion *parts;
      const uint8_t *eyes,*dx,*dy;
      int height;
    };
#define RACER(name,h) {&name,name##Bitmaps,name##EyeBase,name##EyeOffsetX,name##EyeOffsetY,h}
    const Model racers[]={RACER(sprite_growth_blue,48),RACER(sprite_growth_grey,56),RACER(sprite_growth_white,40)};
#undef RACER
    auto m=racers[i];
    auto body=m.parts[pose],face=m.parts[m.eyes[pose]+(race.out[i]?1:0)];
    int w=body.width*m.height/body.height;
    for(int v=0;v<m.height;v++){
      int sy=(2*v+1)*body.height/(2*m.height);
      uint16_t line[64];
      int start=-1;
      for(int u=0;u<=w;u++){
        int sx=(2*u+1)*body.width/(2*w);
        if(moving) sx=body.width-1-sx;
        int a=sx-m.dx[pose],b=sy-m.dy[pose];
        bool eye=a>=0 && b>=0 && a<face.width && b<face.height && spriteAssetMaskBit(m.art,face.x+a,face.y+b);
        if(u<w && (eye || spriteAssetMaskBit(m.art,body.x+sx,body.y+sy))){
          if(start<0) start=u;
          line[u]=eye?spriteAssetPixelRgb565(m.art,face.x+a,face.y+b):spriteAssetPixelRgb565(m.art,body.x+sx,body.y+sy);
        } else if(start>=0){
          _tft->pushImage(x-w/2+start,floor-m.height+v,u-start,1,line+start);
          start=-1;
        }
      }
    }
    if(moving){
      _tft->fillCircle(x-w/2-4,floor-5,3,cream);
      _tft->fillCircle(x-w/2-7,floor-10,1,cream);
    }
    if(race.out[i]){
      _tft->fillRoundRect(x-17,floor-11,34,13,4,0xa904);
      label("OUT",x,floor-4,1);
    }
  }

  void controls() {
    _tft->fillRect(0,272,240,48,0x2aa7);
    if(race.canRun()){
      for(int d : {-1,1}){
        int x=120+58*d;
        panel(x-56,275,112,42,race.lastSide==d?ink:0x3428);
        label(d<0?"< LEFT":"RIGHT >",x,295);
      }
      return;
    }
    panel(3,273,234,47,ink);
    if(race.phase==Race::Ready) {
      label("TRAFFIC RACE",120,289,2,0xff23);
      label("Win 2 of 3  /  Tap to start",120,305,1);
    } else if(race.phase==Race::Done){
      const char *results[]={"","YOU WIN!","CAUGHT!","CPU WINS","TIME UP"};
      if (race.matchOver()) {
        label(race.wins>=2?"MATCH WON!":"MATCH LOST",120,289,2,0xff23);
        char recap[36];
        snprintf(recap,sizeof(recap),"R3: %s",results[race.result]);
        label(recap,120,305,1);
      } else {
        label(results[race.result],120,289,2,0xff23);
        label(race.roundNumber==1?"Tap for round 2 - Fast":"Tap for round 3 - Expert",120,305,1);
      }
    } else label("LET GO!",120,295);
  }

  void course(){
    uint16_t row[240];
    for(int y=0;y<80;y++){
      spriteAssetRow(&pet_forest,0,95+y,240,row);
      _tft->pushImage(0,y,240,1,row);
    }
    signal();
    for(int i=0;i<3;i++){
      lane(i,0,240);
      runner(i);
    }
    if(race.phase==Race::Ready){
      panel(79,158,105,36,ink);
      label("< YOU",131,175,2,0xff23);
      label("CPU 1",121,116,2,ink);
      label("CPU 2",121,244,2,ink);
    }
    controls();
  }
 public:
  explicit Scene_TrafficRace(TFT_eSPI *screen) { _tft=screen; }
  void render() override {}
  void initScene() override {
    touching=true;
    race=Race();
    course();
  }

  void update(boolean down,boolean *change,int *next) override {
    const auto &keys=Input::current();
    if(keys.homePressed) {
      *change=true;
      *next=gameExitSceneIndex();
      return;
    }
    uint16_t x=0,y=0;
    bool tap=down && !touching && getTouchPoint(_tft,&x,&y);
    touching=down;
    uint32_t now=millis();
    if(race.phase==Race::Ready || race.phase==Race::Done) {
      if(race.phase==Race::Done && now-race.changed<650) return;
      if(tap || keys.leftPressed || keys.rightPressed) {
        race.begin(now);
        course();
        // Give the full first green interval after painting the course.
        race.start=race.changed=race.lastStep[0]=race.lastStep[1]=millis();
        SoundPlayer::play(RaceSounds::go);
      }
      return;
    }
    Race before=race;
    race.tick(now,keys.leftPressed || (tap && x<120),
              keys.rightPressed || (tap && x>=120),keys.left || keys.right || down);
    for(int i=0;i<3;i++)
      if(before.phase!=race.phase || before.steps[i]!=race.steps[i] || before.out[i]!=race.out[i]) runner(i);
    if(before.phase!=race.phase) {
      signal();
      if(race.phase==Race::Done) {
        bool won=race.result==Race::Won;
        GameResult::report(won?GAME_RESULT_WIN:GAME_RESULT_LOSS,10,won?15:2);
        bool celebrate=race.matchOver()?race.wins>=2:won;
        if(race.matchOver())
          GameResult::present(celebrate?"MATCH WON!":"MATCH LOST",0,"%d / 3 RACES WON",race.wins);
        SoundPlayer::play(celebrate?Buzzer::Win:Buzzer::Over);
      } else {
        SoundPlayer::play(race.phase==Race::Red ? RaceSounds::stop :
                          race.phase==Race::Yellow ? RaceSounds::slow : RaceSounds::go);
      }
    } else if(before.steps[1]!=race.steps[1]) {
      SoundPlayer::play(race.lastSide<0 ? RaceSounds::leftTap : RaceSounds::rightTap);
    } else if(before.out[0]!=race.out[0] || before.out[2]!=race.out[2]) {
      SoundPlayer::play(Buzzer::Error);
    }
    if(before.phase!=race.phase || before.lastSide!=race.lastSide) controls();
  }
};
