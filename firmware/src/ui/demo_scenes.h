#pragma once
#include <stdint.h>

// Synthetic presentation-only records. Deliberately no printer IDs, slot
// IDs, spool IDs or dependency on live networking/assignment models.
namespace demo_scenes {
struct Sample {const char *material,*color,*brand;uint32_t rgb;int grams;};
constexpr Sample empty={"","","",0x302015,-1};
constexpr Sample samples[]={
  {"PLA Matte","Latte Brown","Bambu Lab",0xCBB3A1,414},
  {"PETG","Forest Green","SUNLU",0x37734D,613},
  {"PLA Silk","Silk Silver","Snapmaker",0xB2B6BB,415},
  {"PLA Matte","Matte Terracotta","Cookiecad",0xAC634D,169},
  {"PLA Metal","Iron Gray Metallic","Bambu Lab",0x56616D,571},
  {"PLA Silk+","Gold","Amolen",0xECB849,797},
  {"PLA Carbon Fiber","Carbon Black","ELEGOO",0x2B2B2D,571},
  {"PLA+","Violet","eSUN",0x80569A,85},
  {"ASA","Warm White","SUNLU",0xF0E7D6,440},
  {"PETG-CF","Midnight Blue","TINMORRY",0x294671,785},
  {"PLA","Ocean Blue","Inland",0x388CC1,930},
  {"TPU","Coral","Overture",0xE4736B,260},
  {"PLA","Lemon Yellow","Panchroma",0xE8C82E,725},
  {"PCTG","Natural","Generic",0xE4D1A6,695}
};
struct Scene {const char *status;int count,active;int data[9];};
constexpr Scene scenes[]={
  {"DEMO  |  H3C printing 42%",9,2,{-1,1,2,3,-1,5,6,-1,8}},
  {"DEMO  |  Single spool printing 76%",1,1,{11}},
  {"DEMO  |  AMS idle",4,0,{0,-1,10,7}},
  {"DEMO  |  Toolchanger printing 18%",5,4,{12,8,-1,9,13}},
  {"DEMO  |  Dual AMS printing 91%",8,6,{4,1,-1,5,3,6,0,7}}
};
constexpr int sceneCount=sizeof(scenes)/sizeof(scenes[0]);
constexpr uint32_t intervalMs=8000;
inline int slotNumber(const Scene& s,int j){
  constexpr int order9[]={2,4,6,8,1,3,5,7,9};
  return s.count==9?order9[j]:j+1;
}
inline const Sample& sampleFor(const Scene& scene,int slot){
  const int i=scene.data[slot-1];
  return i>=0?samples[i]:empty;
}

// Shuffle without replacement. Avoid two identical consecutive screens
// even when crossing from the end of one shuffle to the next.
struct Cycle {
  uint32_t seed=1,shownAt=0;
  uint8_t order[sceneCount]={};
  int index=-1;
  uint32_t random() {
    seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;
  }
  void shuffle(int previous) {
    for(int i=0;i<sceneCount;++i)order[i]=i;
    for(int i=sceneCount-1;i>0;--i){
      int j=random()%(i+1);uint8_t t=order[i];order[i]=order[j];order[j]=t;
    }
    if(order[0]==previous){
      int j=1+random()%(sceneCount-1);uint8_t t=order[0];order[0]=order[j];order[j]=t;
    }
    index=0;
  }
  void begin(uint32_t entropy,uint32_t now) {
    seed=entropy?entropy:1;shuffle(-1);shownAt=now;
  }
  int current() const {return index>=0?order[index]:-1;}
  void pause(uint32_t now){shownAt=now;}
  bool advance(uint32_t now) {
    if(index<0||uint32_t(now-shownAt)<intervalMs)return false;
    const int prev=current();
    if(++index>=sceneCount)shuffle(prev);
    shownAt=now;
    return true;
  }
};
}
