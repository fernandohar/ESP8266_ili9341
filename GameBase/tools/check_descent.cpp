#include <initializer_list>
#include "../src/ForestRun.h"
#include <cassert>
#include <cstdio>
int steer(const ForestRun &r) {
 if(r.standing<0||r.feet-r.camera>182)return 0;
 return r.path[r.last+1].x>r.path[r.last].x?1:-1;
}
int main(){
 for(int mode:{0,1})for(int seed=0;seed<1000;seed++){
  ForestRun r;r.start(mode,seed);
  for(int i=0;i<2500;i++){
   auto e=r.step(steer(r));
   if(e==ForestRun::Escaped)break;
   if(e==ForestRun::Missed){printf("fail mode %d seed %d row %d %d x%d\n",mode,seed,r.last,r.feet-r.camera,r.x);return 1;}
  }
  assert(r.last==r.total);
 }
 ForestRun r;r.start(true,1);
 r.last=1;r.respawn();r.step(1);int start=r.x;r.step(0);assert(r.x>start);
 r.last=2;r.respawn();
 for(int i=1;i<24;i++){r.step(0);assert(!r.path[2].broken);}
 assert(r.step(0)==ForestRun::Snapped && r.path[2].broken && r.standing==-1);
 r.respawn();assert(!r.path[2].broken && r.standing==2);
 r.last=3;r.respawn();
 for(int i=0;i<20;i++)r.step(r.path[3].blockRight?1:-1);
 assert(r.standing==3);
 r.start(false,0);for(int n=3;n>0;n--){
  r.respawn();while(r.lives==n)r.step(0);
  assert(r.feet-r.camera<64);
 }
 r.start(false,0);r.camera=-318;r.standing=-1;
 r.vy=6;assert(r.step(0)==ForestRun::Missed&&r.lives==2);
 r.start(true,0);r.last=2;r.respawn();
 assert(r.step(0)==ForestRun::PickedUp);r.respawn();r.step(0);assert(r.nuts==1);
 puts("2000 routes, sliding, breaking, stumps, life loss, pickups and retries passed");
}
