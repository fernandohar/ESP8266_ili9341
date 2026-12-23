#pragma once
#include "GameScene.h"
#include "GameResult.h"
#include "Input.h"
#include "TouchInput.h"
#include "ml/MLGameHooks.h"
#include "SpriteSheet.h"
#include "sprite_mei.h"
#include "sprite_acorn.h"
#include "sprite_descent_branches.h"
#include "sprite_descent_grove.h"
#include "ForestRun.h"

class Scene_ForestDescent : public GameScene {
 private:
  enum State { Choose, Playing, Retry, Result } state;
  static constexpr int slots = 6;
  static constexpr uint16_t ink = 0x2926, pine = 0x19e7, gold = 0xfed0, cream = 0xffbd;
  ForestRun run;
  Avatar *logs[slots], *nuts[slots], *floorEnd, *mei;
  bool hard, touched;
  unsigned long since, started;

  SpriteSheet meiSheet() {
    return SpriteSheet(sprite_mei, sprite_meiMask, SPRITE_MEI_WIDTH, SPRITE_MEI_HEIGHT);
  }
  Avatar *branch() {
    Avatar *a = SpriteSheet(&sprite_descent_branches).createAvatar(0,320,0,0,128,44);
    appendAvatar(a);
    return a;
  }
  void label(const char *s, int y, int size, uint16_t color, int x = 120) {
    _tft->setTextDatum(MC_DATUM);
    _tft->setTextColor(color);
    _tft->setTextSize(size);
    _tft->drawString(s,x,y,1);
    _tft->setTextSize(1);
    _tft->setTextDatum(TL_DATUM);
  }
  void sign(int y, const char *s, bool active = false) {
    _tft->fillRoundRect(18,y,204,48,6,ink);
    _tft->fillRoundRect(20,y+2,200,43,5,active ? gold : pine);
    label(s,y+24,2,active ? ink : cream);
  }
  void choices() {
    state = Choose;
    since = millis();
    for (int i=0;i<slots;i++) {
      logs[i]->setPos(0,320);
      nuts[i]->setPos(0,320);
    }
    floorEnd->setPos(0,320);
    mei->setPos(0,320);
    renderFullScreen();
    sign(34,"FOREST DESCENT");
    sign(122,"EASY",!hard);
    sign(184,"HARD",hard);
  }
  void hud() {
    _tft->fillRect(0,0,240,30,pine);
    _tft->fillRect(0,28,240,2,ink);
    char text[16];
    snprintf(text,sizeof(text),"LEFT %02d",run.total-run.last);
    label(text,15,2,cream,54);
    snprintf(text,sizeof(text),"NUTS %d",run.nuts);
    label(text,15,1,gold,130);
    const uint8_t heart[] = {0x36,0x7f,0x7f,0x7f,0x3e,0x1c,0x08};
    for(int i=0;i<3;i++)for(int j=0;j<7;j++)for(int k=0;k<7;k++)
      if (heart[j] & (1 << k)) _tft->fillRect(174+i*20+k*2,8+j*2,2,2,i<run.lives ? 0xfacb : ink);
  }
  void syncWorld() {
    // Recycle each slot only after its previous branch is fully off screen.
    int first = run.camera < 0 ? 0 : (run.camera + ForestRun::gap - 20) / ForestRun::gap;
    for (int i=first;i<first+slots;i++) {
      Avatar *a=logs[i%slots], *nut=nuts[i%slots];
      int y=i*ForestRun::gap-run.camera;
      bool floor = i==run.total;
      if (i>run.total || y>343 || run.path[i].broken) {
        a->setPos(0,320);
        nut->setPos(0,320);
        continue;
      }
      const auto &b=run.path[i];
      bool shake = run.standing==i && b.kind==ForestRun::Cracked && run.age>=12;
      int art = shake ? ForestRun::Splitting : b.kind;
      a->setSheetSource(&sprite_descent_branches,0,44*art,128,44);
      a->setFlipX(b.kind==ForestRun::Stump && b.blockRight);
      a->setPos(b.x+(shake ? (run.ticks%2 ? 2 : -2) : 0),y-24);
      nut->setPos(b.x+57,b.acorn ? y-18 : 320);
      if (floor) floorEnd->setPos(112,y-24);
    }
    int f = run.standing<0 ? 2 : run.vx==0 ? 0 : (run.ticks/2)%6;
    meiSheet().applyRegion(mei,SpriteSheet::readRegion(sprite_meiRegions,f));
    if (run.vx) mei->setFlipX(run.vx<0);
    mei->setPos(run.x-12,run.feet-run.camera-34);
    requestRender();
  }
  void beginAttempt() {
    state=Playing;
    floorEnd->setPos(112,320);
    mei->setFlipX(false);
    syncWorld();
    renderFullScreen();
    hud();
  }
  void finish(bool win) {
    state=Result;
    since=millis();
    GameOutcome outcome=win ? GAME_RESULT_WIN : GAME_RESULT_LOSS;
    GameResult::report(outcome,win ? (hard ? 20 : 10)+2*run.nuts : 0);
    mlLogGameEnd(SCENE_FOREST_DESCENT,outcome,run.last,hard,(since-started)/1000);
    SoundPlayer::play(win ? Buzzer::Win : Buzzer::Over);
    GameResult::present(win?"ESCAPED!":"GAME OVER",win?2*run.nuts:0,"%d ACORNS",int(run.nuts));
  }

 public:
  Scene_ForestDescent(TFT_eSPI *tft) { _tft=tft; }
  void initScene() {
    setBackgroundTileAsset(&sprite_descent_grove);
    for (auto &a:logs) a=branch();
    floorEnd=branch();
    floorEnd->setSheetSource(&sprite_descent_branches,0,44*ForestRun::Floor,128,44);
    for (auto &a:nuts) {
      a=SpriteSheet(&sprite_acorn).createAvatar(0,320,0,0,14,16);
      appendAvatar(a);
    }
    mei=meiSheet().createAvatar(0,320,SpriteSheet::readRegion(sprite_meiRegions,0));
    appendAvatar(mei);
    hard=touched=false;
    choices();
  }
  void render() {
    if(state==Playing) { renderScene(); hud(); }
  }
  void update(boolean down,boolean *change,int *next) {
    const auto &in=Input::current();
    unsigned long now=millis();
    bool tap=down && !touched;
    touched=down;
    if(state==Choose) {
      if(now-since<300) return;
      if(in.leftPressed || in.rightPressed) {
        hard=!hard;
        sign(122,"EASY",!hard);
        sign(184,"HARD",hard);
      }
      uint16_t x,y;
      if(!in.homePressed) {
        if(!tap || !getTouchPoint(_tft,&x,&y) || x<18 || x>=222) return;
        if(y>=122 && y<170) hard=false;
        else if(y>=184 && y<232) hard=true;
        else return;
      }
      run.start(hard,now);
      started=now;
      beginAttempt();
      return;
    }
    if(in.homePressed) { *change=true; *next=gameExitSceneIndex(); return; }
    if(state==Result) {
      if(tap && now-since>500) choices();
      return;
    }
    if(state==Retry) {
      if(now-since>800) { run.respawn(); beginAttempt(); }
      return;
    }
    int dir=in.left ? -1 : in.right ? 1 : 0;
    uint16_t x,y;
    if(!dir && down && now-started>350 && getTouchPoint(_tft,&x,&y)) dir=x<120 ? -1 : 1;
    auto event=run.step(dir);
    if(event==ForestRun::Missed) {
      hud();
      if(!run.lives) { finish(false); return; }
      state=Retry;
      since=now;
      sign(132,"TRY AGAIN");
      SoundPlayer::play(Buzzer::LifeLost);
      return;
    }
    syncWorld();
    if(event==ForestRun::Escaped) { render(); finish(true); }
    if(event==ForestRun::PickedUp) SoundPlayer::play(Buzzer::Bonus);
    if(event==ForestRun::Snapped) SoundPlayer::play(Buzzer::Crash);
  }
};
