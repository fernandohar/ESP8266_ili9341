#pragma once
#include "GameScene.h"
#include "GameResult.h"
#include "Input.h"
#include "TouchInput.h"
#include "ForestRunLevel.h"
#include "image_pet_forest.h"
#include "sprite_forest_path.h"
#include "sprite_mei.h"
#include "sprite_acorn.h"
#include "sprite_catbus_soot.h"
#include "sprite_growth_white.h"

class Scene_ForestRun : public GameScene {
  enum Phase { Ready, Running, Paused, Finished } phase;
  ForestRunLevel level;
  bool touching, repaint;
  int lastSky=-1,lastScore=-1,lastHearts=-1,lastProgress=-1;
  static constexpr uint16_t ink=0x3926,cream=0xffd8;
  uint16_t row[240];
  void label(const char *s,int x,int y,int size=2){
    _tft->setTextDatum(MC_DATUM);
    _tft->setTextSize(size);
    _tft->setTextColor(cream);
    _tft->drawString(s,x,y,1);
    _tft->setTextSize(1);
    _tft->setTextDatum(TL_DATUM);
  }
  // Seven rows per glyph. Leave a full pixel column between letters.
  void menuText(const char *text,int centerY){
    static const char letters[]="PAUSEDRMQIT";
    static const uint8_t rows[][7]={
      {30,17,17,30,16,16,16}, // P
      {14,17,17,31,17,17,17}, // A
      {17,17,17,17,17,17,14}, // U
      {15,16,16,14,1,1,30}, // S
      {31,16,16,30,16,16,31}, // E
      {30,17,17,17,17,17,30}, // D
      {30,17,17,30,20,18,17}, // R
      {65,99,85,73,65,65,65}, // M
      {14,17,17,17,21,18,13}, // Q
      {31,4,4,4,4,4,31}, // I
      {31,4,4,4,4,4,4}, // T
    };
    int width=-1;
    for(const char *p=text;*p;++p) width+=*p=='M'?8:6;
    int x=120-width*3/2;
    for(;*text;++text){
      int w=*text=='M'?7:5;
      const char *glyph=strchr(letters,*text);
      if(glyph) for(int y=0;y<7;y++) for(int i=0;i<w;i++)
        if(rows[glyph-letters][y] & (1<<(w-1-i)))
          _tft->fillRect(x+i*3,centerY-10+y*3,3,3,cream);
      x+=(w+1)*3;
    }
  }
  void button(int y,const char *s,uint16_t color){
    _tft->fillRoundRect(36,y,168,48,5,ink);
    _tft->fillRoundRect(38,y+2,164,42,4,color);
    menuText(s,y+23);
  }
  void panel(){
    _tft->fillRoundRect(26,76,188,166,8,ink);
    _tft->fillRoundRect(29,79,182,160,6,0x8286);
    if(phase==Paused){
      menuText("PAUSED",102);
      button(125,"RESUME",0x1b08);
      button(183,"QUIT",0x9224);
    }else{
      label(phase==Ready?"FOREST RUN":level.hearts?"HOME SAFE!":"TRY AGAIN",120,105);
      char count[24];
      snprintf(count,sizeof count,"%d / 30 ACORNS",level.nuts);
      label(phase==Ready?"Hold Home to jump higher":count,120,139,1);
      label(phase==Ready?"HOME TO START":"TAP TO REPLAY",120,180);
      label(phase==Ready?"Tap screen to pause":"Home to leave",120,213,1);
    }
  }
  // Composite only visible sprite pixels into a single RGB565 scanline.
  void stamp(const SpriteAsset &a,int x,int sy,int sx=0,int w=0,int h=0,int scale=1){
    if(!w) w=a.sheetWidth;
    if(!h) h=a.sheetHeight;
    if(sy<0 || sy>=h || x>=240 || x+w<=0) return;
    for(int i=x<0?-x:0;i<w && x+i<240;++i){
      int u=sx+i*scale;
      if(spriteAssetMaskBit(&a,u,sy*scale))
        row[x+i]=spriteAssetPixelRgb565(&a,u,sy*scale);
    }
  }
  void actors(int y,int d){
    for(auto &g:level.gates){
      int x=52+g.x-d;
      if(x< -30 || x>305) continue;
      for(int j=0;j<3;j++) if(!(g.collected&(1<<j)))
        stamp(sprite_acorn,45+g.nutX(j)-d,y-231+g.nutHeight(j));
      if(g.hit) continue;
      if(g.bike) stamp(sprite_forest_path,x-20,y-210,128,40,30);
      else stamp(sprite_catbus_soot,x-11,y-218+(level.ticks/3%3));
    }
    int f=level.ticks/2;
    int py=y-212+level.trail[level.ticks%5];
    stamp(sprite_growth_white,11,py,40+40*(f%2),20,27,2);
    if(py==11 || py==12) row[18]=row[24]=ink;
    int sy=y-205+int(level.height);
    if(sy<0 || sy>=34 || (level.immune && f%2)) return;
    int base=sy*144+24*(level.height?2:f%6);
    for(int i=0;i<24;i++){
      int k=base+i;
      if(sprite_meiMask[k/8]&(128>>(k%8))) row[40+i]=sprite_mei[k];
    }
  }
  void hud(int d){
    int progress=d*104/ForestRunLevel::finish;
    if(repaint || lastHearts!=level.hearts || lastScore!=level.nuts){
      _tft->fillRect(0,0,240,28,0x1a29);
      const int shape[]={54,127,127,62,28,8};
      for(int i=0;i<3;i++) for(int j=0;j<6;j++) for(int k=0;k<7;k++)
        if(shape[j]&(1<<k)) _tft->fillRect(9+17*i+k*2,8+2*j,2,2,i<level.hearts?0xfaa9:0x7390);
      for(int j=0;j<16;j++){
        for(int k=0;k<14;k++) row[k]=0x1a29;
        stamp(sprite_acorn,0,j);
        _tft->pushImage(185,6+j,14,1,row);
      }
      char count[5];
      snprintf(count,sizeof count,"%02d",level.nuts);
      label(count,218,14);
      lastScore=level.nuts;
      lastHearts=level.hearts;
      lastProgress=-1;
    }
    if(lastProgress!=progress){
      _tft->fillRect(69,10,108,8,cream);
      _tft->fillRect(71,12,104,4,0x4208);
      if(progress) _tft->fillRect(71,12,progress,4,0x9ee9);
      lastProgress=progress;
    }
  }
  // Compose the sign before pushing each row, so no background-only
  // frame is visible between clearing the road and drawing HOME.
  void finishRow(int y,int goal){
    if(y<169 || y>=239 || goal-23>=240) return;
    if(y>=190){
      for(int x=goal;x<goal+5 && x<240;++x) row[x]=ink;
      return;
    }
    static const uint8_t home[4][7]={
      {17,17,17,31,17,17,17}, // H
      {14,17,17,17,17,17,14}, // O
      {17,27,21,21,17,17,17}, // M
      {31,16,16,30,16,16,31}  // E
    };
    // The run stops with the post at x=52. Only the right edge clips.
    for(int x=goal-23;x<goal+29 && x<240;++x){
      int u=x-(goal-20);
      bool letter=y>=172 && y<186 && u>=0 && u<46 && u%12<10 &&
                  (home[u/12][(y-172)/2] & (16>>((u%12)/2)));
      row[x]=letter?cream:ink;
    }
  }
  void world(){
    int d=int(level.distance),sky=(d/16*2)%480;
    hud(d);
    // Repaint the distant canopy only when its parallax offset changes.
    for(int y=repaint || sky!=lastSky?28:140;y<320;y++){
      if(y<239){
        spriteAssetRow(&pet_forest,0,y,240,row);
        if(sky>=240) for(int i=0;i<120;i++){
          uint16_t tmp=row[i];row[i]=row[239-i];row[239-i]=tmp;
        }
        int n=sky%240;
        // Mirror the next copy at the right edge.
        uint16_t tail[240];
        for(int i=0;i<n;i++) tail[i]=row[239-i];
        memmove(row,row+n,(240-n)*sizeof(uint16_t));
        memcpy(row+240-n,tail,n*sizeof(uint16_t));
      }
      if(y>=202){
        for(int x=0;x<240;){
          int pos=(x+d)%640;
          int len=32-pos%32;
          if(x+len>240) len=240-x;
          int u=(pos<352?0:64)+pos%64;
          if(y<239 && pos>=352) { x+=len; continue; }
          if(y<204) stamp(sprite_forest_path,x,y-202,u,len,2);
          else spriteAssetRow(&sprite_forest_path,u,y-202,len,row+x);
          x+=len;
        }
      }
      finishRow(y,52+ForestRunLevel::finish-d);
      if(y>=140 && y<240) actors(y,d);
      _tft->pushImage(0,y,240,1,row);
    }
    lastSky=sky;
    repaint=false;
  }
 public:
  explicit Scene_ForestRun(TFT_eSPI *screen){_tft=screen;}
  void initScene() override {
    level=ForestRunLevel();
    phase=Ready;
    touching=repaint=true;
    world();
    panel();
  }
  void render() override {
    if(phase==Running) world();
  }
  void update(boolean down,boolean *change,int *next) override {
    const auto &keys=Input::current();
    bool tap=down && !touching;
    touching=down;
    if(phase==Ready){
      if(keys.homePressed){phase=Running;repaint=true;}
      return;
    }
    if(phase==Finished){
      if(keys.homePressed){*change=true;*next=gameExitSceneIndex();}
      else if(tap){level=ForestRunLevel();phase=Running;repaint=true;}
      return;
    }
    if(phase==Paused){
      uint16_t x,y;
      if(!tap || !getTouchPoint(_tft,&x,&y) || x<36 || x>=204) return;
      if(y>=125 && y<173){phase=Running;repaint=true;}
      else if(y>=183 && y<231){*change=true;*next=gameExitSceneIndex();}
      return;
    }
    if(tap){phase=Paused;panel();return;}
    int hearts=level.hearts,nuts=level.nuts;
    level.advance(keys.homePressed,keys.home);
    if(level.done()){
      phase=Finished;
      bool win=level.hearts>0;
      GameResult::report(win?GAME_RESULT_WIN:GAME_RESULT_LOSS,win?5+level.nuts:0);
      addSound(win?NOTE_G5:NOTE_E3,180);
      world();
      GameResult::present(win?"HOME SAFE!":"GAME OVER",win?level.nuts:0,"%d / 30 ACORNS",int(level.nuts));
    }else if(hearts!=level.hearts) addSound(NOTE_E3,120);
    else if(nuts!=level.nuts) addSound(NOTE_G5,55);
    else if(keys.homePressed) addSound(NOTE_C5,45);
  }
};
