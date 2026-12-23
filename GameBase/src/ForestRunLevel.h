#pragma once
#include <stdint.h>
#include <math.h>

// Six 120 Hz physics steps per GameSceneManager update (20 Hz).
struct ForestRunLevel {
  static constexpr int finish=2050;
  struct Gate {
    int x;
    bool bike;
    bool hit=false;
    int collected=0;
    Gate(int pos,bool bicycle):x(pos),bike(bicycle){}
    int nutX(int j) const { return x+23*(j-1)-(bike?0:30); }
    int nutHeight(int j) const { return j==1?77:60; }
  };
  Gate gates[10]={{145,true},{346,false},{558,true},{762,true},{937,false},
                  {1125,true},{1310,false},{1470,false},{1666,true},{1850,false}};
  float distance=0,height=0,speed=0;
  int hearts=3,nuts=0,immune=0,ticks=0;
  int trail[5]={};
  bool done() const {return hearts==0 || distance>=finish;}
  void advance(bool press,bool held) {
    if(press && height==0) speed=302;
    trail[ticks%5]=int(height*.76f);
    ++ticks;
    for(int i=0;i<6 && !done();++i){
      distance+=104.f/120;
      if(immune) --immune;
      float old=height;
      speed-=(held || speed<0?720.f:1450.f)/120;
      height+=speed/120;
      if(height<=0) height=speed=0;
      for(auto &g:gates){
        float dx=g.x-distance;
        if(fabsf(dx)>70) continue;
        for(int j=0;j<3;++j){
          if(!(g.collected & (1<<j)) && fabsf(g.nutX(j)-distance)<14 &&
             fabsf(g.nutHeight(j)-height-18)<22){
            g.collected|=1<<j;
            ++nuts;
          }
        }
        if(g.hit || fabsf(dx)>(g.bike?21:15)) continue;
        if(!g.bike && speed<0 && old>=19 && height<=21){
          g.hit=true;
          speed=178;
          height=21;
        }else if(!immune && height<(g.bike?27:18)){
          g.hit=true;
          immune=132;
          --hearts;
        }
      }
    }
  }
};
