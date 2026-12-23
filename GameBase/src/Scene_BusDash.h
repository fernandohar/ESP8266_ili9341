#pragma once
#include <stdlib.h>
#include "GameScene.h"
#include "GameResult.h"
#include "Input.h"
#include "TouchInput.h"
#include "BusDash.h"
#include "DashArt.h"

class Scene_BusDash : public GameScene {
  using Race=BusDash;
  Race race;
  static int pick(int count) { return random(count); }
  Race::State beforeMenu=Race::Ready;
  uint32_t last=0;
  bool touching=true, dirty=true;
  int shownAmmo=-1, shownTime=-1, shownCoins=-1, shownEffect=-1;
  static constexpr uint16_t ink=0x30e5, cream=0xff98, gold=0xfde9;

  void label(const char *text,int x,int y,int size=2,uint16_t color=cream) {
    _tft->setTextDatum(MC_DATUM);
    _tft->setTextSize(size);
    _tft->setTextColor(color);
    _tft->drawString(text,x,y,1);
    _tft->setTextSize(1);
    _tft->setTextDatum(TL_DATUM);
  }
  void hud() {
    int effect=race.stun>0?2:race.boost>0?1:0;
    if(shownAmmo==race.ammo && shownTime==race.seconds() && shownCoins==race.coins && shownEffect==effect) return;
    shownAmmo=race.ammo; shownTime=race.seconds(); shownCoins=race.coins; shownEffect=effect;
    _tft->fillRect(0,0,240,30,ink);
    char buf[16];
    snprintf(buf,sizeof buf,"0:%02d",shownTime);
    label(buf,35,15);
    snprintf(buf,sizeof buf,"SHOT x%d",shownAmmo);
    label(buf,116,effect?8:15,1,shownAmmo?0x57ff:cream);
    if(effect) label(effect==1?"BOOST!":"OUCH!",116,21,1,gold);
    _tft->fillCircle(184,15,10,0xc343);
    _tft->fillCircle(184,15,8,gold);
    _tft->fillRect(182,12,5,6,ink);
    snprintf(buf,sizeof buf,"%02d",shownCoins);
    label(buf,215,15,2,gold);
  }
  static void paint(uint16_t *row,const uint8_t *src,int x,int w) {
    for(int i=x<0?-x:0;i<w && x+i<240;i++)
      if(src[i]) row[x+i]=DashArt::palette[src[i]];
  }
  // Two-pixel tiles. Cyan ammunition, purple weaving enemies and red chargers.
  static void icon(uint16_t *row,int cx,int j,Race::Kind kind,int frame) {
    static const char *const ammo[]={
      "    #######    ","  ##ccccccc##  "," #ccwwwwwwwcc# ",
      " #c#########c# ","#c#######w##cc#","#c##wwwww#w##c#",
      "#c#wwwwww#w##c#","#c#yyyyyy#y##c#","#c##yyyyy#y##c#",
      "#cc######y##cc#"," #c#########c# "," #ccyyyyyyycc# ",
      "  ##ccccccc##  ","    #######    "};
    static const char *const enemy[]={
      "   ##     ##   ","   #y#   #y#   ","  ##r#####r##  ",
      " ##rrrrrrrrr## "," #rryyyyyrrrr# ","##rrr##########",
      "#rrr##ww###ww##","#rrr##www#www##","##rrr##########",
      " #rrr##wwwww## "," ##rrr#######  ","  ###rrrrr##   ",
      "   #########   ","   ##     ##   "};
    int line=(j-22)/2;
    if(j<22 || line>=14) return;
    bool pickup=kind==Race::Ammo;
    auto pat=pickup?ammo[line]:enemy[line];
    for(int k=0;k<30;k++) {
      int x=cx-15+k;
      if(x<0 || x>=240) continue;
      char c=pat[k/2];
      if(c==' ') continue;
      row[x]=c=='#'?ink:c=='w'?0xffff:c=='c'?0x27df:c=='y'?gold:
        kind==Race::Weaver?0xa2df:0xf986;
    }
    if(!pickup && (line==7 || line==8)) {
      int start=cx-16-frame%3;
      for(int x=start-6;x<start;x++) if(x>=0 && x<240) row[x]=gold;
    }
  }
  // At 8-bit fade precision, packed red can spill into the blue bits.
  static uint16_t blendSky(uint16_t a,uint16_t b,int fade) {
    const int inv=256-fade;
    const int r=((a>>11)*inv+(b>>11)*fade)>>8;
    const int g=(((a>>5)&63)*inv+((b>>5)&63)*fade)>>8;
    const int blue=((a&31)*inv+(b&31)*fade)>>8;
    return (r<<11)|(g<<5)|blue;
  }
  void course() {
    using namespace DashArt;
    const int s=race.distance, cut=s-race.cityStart(), frame=race.elapsed/110;
    const uint8_t *cars[]={wreck0,wreck1,wreck2,wreck3};
    const uint8_t *coins[]={money0,money1,money2,money3,money2,money1};
    uint16_t sky[sizeof day/sizeof day[0]];
    const int dusk=race.cityStart()/2, night=race.finish()-500;
    int fade=s<dusk?0:s>night?256:(s-dusk)*256/(night-dusk);
    for(unsigned i=0;i<sizeof sky/sizeof sky[0];i++) {
      sky[i]=blendSky(day[i],evening[i],fade);
    }
    _tft->startWrite();
    _tft->setAddrWindow(0,30,240,290);
    for(int y=30;y<320;y++) {
      auto row=renderbuf[0];
      int farX=310-s/8%310, nearX=162-s/2%162, roadX=120-s%120;
      int townX=204-s%204;
      for(int x=0;x<240;x++) {
        bool urban=x<cut;
        if(y<(urban?124:126)) {
          uint8_t p=urban?town[(y-24)*204+(townX+x)%204]:
                    y<38?0:farm[(y-38)*162+(nearX+x)%162];
          row[x]=p?palette[p]:sky[horizon[y*310+(farX+x)%310]];
        } else {
          int col=(roadX+x)%120;
          row[x]=palette[urban?street[(y-124)*120+col]:dirt[(y-126)*120+col]];
        }
      }
      if(y>=131 && y<283) {
        int line=162+s-race.finish();
        for(int x=line<0?0:line;x<line+16 && x<240;x++)
          row[x]=(((x-line)/8+(y-131)/8)&1)?ink:cream;
      }
      for(int i=0;race.course()[i].at;i++) {
        auto &it=race.course()[i];
        int x=race.itemX(it), j=y-race.itemY(it)+36;
        if(x<-36) continue;
        if(x>271 || j<0 || j>=56 || race.used(i)) continue;
        if(it.kind==Race::Weaver || it.kind==Race::Charger || it.kind==Race::Ammo) {
          icon(row,x,j,it.kind,frame);
          continue;
        }
        const uint8_t *img=it.kind==Race::Car?cars[frame%4]:it.kind==Race::Rock?
            stone0:it.kind==Race::Coin?coins[frame%6]:power0;
        paint(row,img+j*68,x-32,68);
      }
      for(const auto &shot:race.shots) {
        if(shot.x<0 || abs(y-shot.y)>2) continue;
        int left=shot.x/1000;
        for(int x=left;x<left+12;x++) row[x]=abs(y-shot.y)==2?0x27df:0xffff;
      }
      if(race.burst>0) {
        int r=3+(220-race.burst)/12, dy=abs(y-race.burstY);
        if(dy<=r) for(int x=race.burstX-r;x<=race.burstX+r;x++)
          if(x>=0 && x<240 && abs(abs(x-race.burstX)+dy-r)<3) row[x]=gold;
      }
      int j=y-race.y+15-(frame%2);
      if(j>=0 && j<30) {
        if(race.boost>0 && j%3==0)
          for(int x=204+(j+frame)%13;x<240;x++) row[x]=j%2?cream:gold;
        paint(row,bus+j*56,162+(race.stun>0?frame%2*6:0),56);
      }
      if(race.state==Race::Paused)
        for(int x=0;x<240;x++) row[x]=(row[x]>>1)&0x7bef;
      _tft->pushPixels(row,240);
    }
    _tft->endWrite();
  }
  static constexpr int winBonus=10;

  bool quitSelected=false;
  void openMenu() {
    beforeMenu=race.state;
    quitSelected=false;
    race.state=Race::Paused;
    dirty=true;
  }
  void panel() {
    _tft->fillRoundRect(35,84,170,155,12,cream);
    _tft->fillRoundRect(37,86,166,151,11,ink);
    if(race.state==Race::Paused) {
      label("PAUSED",120,104);
      label("L/R select  HOME confirm",120,122,1);

      for(int i=0;i<2;i++) {
        _tft->fillRoundRect(53,133+i*48,134,38,6,i==int(quitSelected)?gold:cream);
        if(i==int(quitSelected)) label(">",67,152+i*48,2,ink);
        label(i?"QUIT":"RESUME",120,152+i*48,2,ink);
      }
    } else if(race.state==Race::Ready) {
      const char *levels[]={"EASY","NORMAL","HARD"};
      label("CAT BUS DASH",120,104,2,gold);
      label("LEFT / RIGHT TO SELECT",120,125,1);
      _tft->fillRoundRect(46,138,148,31,6,gold);
      label("<",59,154,2,ink);
      label(levels[race.difficulty],120,154,2,ink);
      label(">",181,154,2,ink);
      label("LEFT DOWN   RIGHT UP",120,181,1);
      label("HOME SHOOT   TAP PAUSE",120,196,1,0x57ff);
      label("PRESS HOME TO START",120,218,1,gold);
    }
  }
 public:
  explicit Scene_BusDash(TFT_eSPI *screen) { _tft=screen; }
  void initScene() override {
    race=Race(); race.generate(pick); touching=true; dirty=true; shownTime=-1;
    render();
  }
  void render() override {
    if(!dirty) return;
    dirty=false;
    hud(); course();
    if(race.state!=Race::Running) panel();
  }
  void update(boolean down,boolean *change,int *next) override {
    const auto &keys=Input::current();
    uint16_t x=0,y=0;
    bool tap=down && !touching && getTouchPoint(_tft,&x,&y);
    touching=down;
    uint32_t now=millis();
    if(race.state==Race::Paused) {
      if(!keys.homePressed) {
        if(keys.leftPressed != keys.rightPressed) {
          quitSelected=!quitSelected;
          panel();
          return;
        }
        if(!tap || x<53 || x>=187) return;
        if(y>=133 && y<171) quitSelected=false;
        else if(y>=181 && y<219) quitSelected=true;
        else return;
      }
      if(quitSelected) {
        *change=true; *next=gameExitSceneIndex();
      } else {
        race.state=beforeMenu;
        last=now;
        dirty=true;
      }
      return;
    }
    if(race.state==Race::Ready) {
      if(keys.leftPressed!=keys.rightPressed) {
        int step=keys.rightPressed?1:2;
        race.difficulty=Race::Difficulty((int(race.difficulty)+step)%3);
        panel();
        SoundPlayer::play(Buzzer::Select);
      } else if(keys.homePressed || tap) {
        race.start(pick,race.difficulty);
        last=now;
        dirty=true;
        SoundPlayer::play(Buzzer::Select);
      }
      return;
    }
    int coins=race.coins, boost=race.boost, stun=race.stun;
    uint32_t delta=now-last;
    race.tick(delta>Race::limit?Race::limit:delta);
    last=now; dirty=true;
    if(race.state!=Race::Running) {
      bool won=race.state==Race::Won;
      GameResult::report(won?GAME_RESULT_WIN:GAME_RESULT_LOSS,winBonus+race.coins,won?15:2);
      GameResult::present(won?"YOU WIN!":"TIME UP!",won?winBonus:0,"%d COINS PICKED UP",int(race.coins));
      SoundPlayer::play(won?Buzzer::Win:Buzzer::Over);
    } else if(tap) {
      openMenu();
    }
    else {
      race.steer(int(keys.leftPressed)-int(keys.rightPressed));
      if(keys.homePressed && race.fire()) SoundPlayer::play(Buzzer::Select);
      else if(stun<=0 && race.stun>0) SoundPlayer::play(Buzzer::Error);
      else if(race.coins>coins) SoundPlayer::play(Buzzer::Coin);
      else if(race.boost>boost) SoundPlayer::play(Buzzer::Select);
    }
  }
};
