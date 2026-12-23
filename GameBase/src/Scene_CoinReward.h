#pragma once
#include <Arduino.h>
#include <string.h>
#include "GameScene.h"
#include "GameSceneIds.h"
#include "GameProgress.h"
#include "GameResult.h"
#include "Input.h"
#include "TouchInput.h"
#include "PetSave.h"

// Keep the last game frame around the panel. The pet scene consumes the
// remaining outcome for care XP after the player acknowledges this screen.
class Scene_CoinReward : public GameScene {
  static constexpr uint16_t ink=0x3904, cream=0xffb8, green=0x22c8;
  bool touching=true;
  uint32_t shown=0;

  void label(const char *text,int y,uint16_t color) {
    _tft->setTextSize(strlen(text)>16?1:2);
    _tft->setTextColor(color);
    _tft->drawString(text,120,y,1);
  }

 public:
  explicit Scene_CoinReward(TFT_eSPI *screen){_tft=screen;}
  void initScene() override {
    const RoundSummary &result=GameResult::summary();
    const int total=GameResult::takeCoins();
    if(total>0){
      GameProgress::addCoins(total);
      PetSave::save();
    }
    const int bonus=result.bonus;
    const char *title=result.title[0]?result.title:"ROUND OVER";
    _tft->setTextDatum(MC_DATUM);
    _tft->fillRect(0,276,240,44,ink);
    label("HOME OR TAP OK",298,cream);
    _tft->fillRoundRect(10,46,220,224,12,ink);
    _tft->fillRoundRect(14,50,212,216,9,cream);
    label(title,76,green);
    label(result.detail[0]?result.detail:"COINS COLLECTED",103,ink);
    char line[32];
    snprintf(line,sizeof line,"Coins earned %3d",total-bonus);
    label(line,134,ink);
    snprintf(line,sizeof line,"Bonus       +%3d",bonus);
    label(line,156,ink);
    _tft->fillRect(28,172,184,2,ink);
    snprintf(line,sizeof line,"Total        %3d",total);
    label(line,190,green);
    _tft->fillRoundRect(48,210,144,46,6,ink);
    _tft->fillRoundRect(50,212,140,41,4,green);
    label("OK",233,cream);
    _tft->setTextSize(1);
    _tft->setTextDatum(TL_DATUM);
    touching=true;
    shown=millis();
  }
  void render() override {}
  void update(boolean down,boolean *change,int *next) override {
    uint16_t x,y;
    bool tap=down && !touching && getTouchPoint(_tft,&x,&y);
    touching=down;
    if(uint32_t(millis()-shown)<300)return;
    if(Input::current().homePressed || (tap && x>=48 && x<192 && y>=210 && y<256)){
      *change=true;
      *next=SCENE_PET_TOTORO;
    }
  }
};
