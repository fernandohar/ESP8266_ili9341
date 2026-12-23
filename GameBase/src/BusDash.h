#pragma once
#include <stdint.h>

struct BusDash {
  enum State { Ready, Running, Paused, Won, Lost };
  enum Kind : uint8_t { Car, Rock, Weaver, Charger, Coin, Boost, Ammo };
  struct Item { uint16_t at; uint8_t lane; Kind kind; };
  enum Difficulty : uint8_t { Easy, Normal, Hard };
  Difficulty difficulty=Easy;
  static constexpr int maxWaves=16, coinCount=20, powerCount=8;
  // At most two hazards per wave. One extra slot terminates the list.
  static constexpr int capacity=2*maxWaves+coinCount+powerCount;
  static_assert(capacity<=64, "Course must fit the pickup and hit mask");
  Item items[capacity+1]={};
  int scale(int value) const { return value*(5+int(difficulty))/5; }
  int cityStart() const { return scale(1900); }
  int finish() const { return scale(4050); }
  const Item *course() const { return items; }
  template<class Pick> void generate(Pick pick) {
    int count=0;
    auto add=[&](int at,int lane,Kind kind) {
      items[count++]={uint16_t(at),uint8_t(lane),kind};
    };
    add(28+pick(16),1,Ammo);
    // Shuffle the rewards, keeping the same number available in every race.
    const int waves=10+3*int(difficulty);
    Kind rewards[maxWaves]={Boost,Ammo,Boost,Coin,Ammo,Boost,Coin,Ammo,Boost,Coin};
    for(int i=10;i<waves;i++) rewards[i]=Coin;
    for(int i=waves-1;i>0;--i) {
      int j=pick(i+1);
      Kind tmp=rewards[i]; rewards[i]=rewards[j]; rewards[j]=tmp;
    }
    int safe=1;
    for(int i=0;i<waves;i++) {
      // Widen the gaps as the bus accelerates to preserve steering time.
      // Spread the extra waves over the same portion of each course.
      int pos=i*900/(waves-1);
      int at=scale(270+pos*310/100+pos*pos/1000)+pick(25)-12;
      // The coin trail moves at most one lane between waves. The first
      // obstacles are stationary. The marked lane always stays clear.
      int previous=safe;
      if(i==0 || difficulty==Hard || pick(4)!=0) safe=previous==1?2*pick(2):1;
      int blocked=safe==previous?(safe+1+pick(2))%3:previous;
      Kind hazard=pick(2)?Rock:Car;
      if(i>=2 && pick(2)) hazard=pick(2)?Weaver:Charger;
      if(rewards[i]!=Coin) add(at-56,safe,rewards[i]);
      add(at,blocked,hazard);
      bool pair=difficulty==Easy ? (i>=3 && hazard<=Rock && pick(2))
                 : difficulty==Normal ? (i>=2 && i%2==0) : i>=1;
      if(pair)
        add(at,3-safe-blocked,hazard==Car?Rock:Car);
      add(at,safe,Coin);
      // Distribute the remaining coins evenly without increasing payouts.
      int extras=coinCount-waves;
      if((i+1)*extras/waves!=i*extras/waves) add(at+44+pick(13),safe,Coin);
    }
    items[count]={};
  }
  static constexpr int limit=30000;
  // Scale the route and speed together to preserve the 30-second challenge.
  int baseSpeed() const {
    int city=cityStart(), start=scale(90), top=scale(216);
    if(distance<city) return start+start*distance/city;
    return 2*start+(top-2*start)*(distance-city)/(finish()-city);
  }
  int speed() const { return baseSpeed()+(boost>0?60:0); }
  State state=Ready;
  int elapsed=0, distance=0, lane=1, y=206, coins=0, boost=0, stun=0;
  struct Shot { int x=-1, y=0; }; // x in thousandths of a pixel
  Shot shots[4];
  int ammo=0, burst=0, burstX=0, burstY=0;
  bool fire() {
    if(state!=Running || !ammo || stun>0) return false;
    for(auto &shot:shots) if(shot.x<0) {
      shot.x=161000; shot.y=y; --ammo;
      return true;
    }
    return false;
  }
  // Use the same path for drawing, bullets and contact with the bus.
  int itemX(const Item &it) const {
    int dx=distance-it.at;
    return 174+(it.kind==Charger?dx*6/5:dx);
  }
  int itemY(const Item &it) const {
    int center=154+52*it.lane;
    if(it.kind!=Weaver) return center;
    int phase=(elapsed+it.at*7)%2800;
    // Stay clear of the adjacent lane even at maximum swing.
    int swing=(phase<1400?phase:2800-phase)*36/1400;
    return center+(it.lane==0?swing/2:it.lane==2?-swing/2:swing-18);
  }
  uint64_t taken=0;
  bool used(int i) const { return taken & (uint64_t(1)<<i); }
  int seconds() const { return (limit-elapsed+999)/1000; }
  template<class Pick> void start(Pick pick,Difficulty level=Easy) {
    *this=BusDash();
    difficulty=level;
    generate(pick);
    state=Running;
  }
  void steer(int dir) {
    if(state==Running && lane+dir>=0 && lane+dir<=2) lane+=dir;
  }
  void pause() {
    if(state==Running) state=Paused;
    else if(state==Paused) state=Running;
  }
  // Small steps keep collision checks reliable after a slow display refresh.
  void tick(int ms) {
    while(ms>0 && state==Running) {
      int dt=ms>10?10:ms;
      ms-=dt;
      elapsed+=dt;
      if(burst>0) burst-=dt;
      for(auto &shot:shots) if(shot.x>=0) shot.x-=dt*370;
      int target=154+52*lane;
      motion+=dt*3; int step=motion/10; motion%=10;
      if(y<target) y=target-y<step?target:y+step;
      if(y>target) y=y-target<step?target:y-step;
      if(stun>0) stun-=dt;
      else {
        travel+=dt*speed();
        distance=travel/1000;
        if(boost>0) boost-=dt;
        for(int i=0;course()[i].at;i++) {
          const Item &it=course()[i];
          if(it.at>distance+200) break;
          if(used(i)) continue;
          int x=itemX(it), cy=itemY(it);
          int dx=x-174, dy=y-cy;
          bool hazard=it.kind<=Charger;
          if(hazard) {
            for(auto &shot:shots) {
              if(shot.x<0 || shot.y<cy-14 || shot.y>cy+14) continue;
              int gap=shot.x/1000-x;
              if(gap<-18 || gap>21) continue;
              shot.x=-1;
              taken|=uint64_t(1)<<i;
              burst=220; burstX=x; burstY=cy;
              break;
            }
          }
          if(dx < -25) continue;
          if(dx>61 || dy<-23 || dy>23 || used(i)) continue;

          if(!hazard && (dx<-8 || dx>47)) continue;
          taken|=uint64_t(1)<<i;
          if(it.kind==Coin) ++coins;
          else if(it.kind==Ammo) ammo=ammo>6?9:ammo+3;
          else if(it.kind==Boost) boost=1800;
          else { stun=1450; boost=0; break; }
        }
      }
      if(distance>=finish()) state=Won;
      else if(elapsed>=limit) state=Lost;
    }
  }
 private:
  int travel=0, motion=0;
};
