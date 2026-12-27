#pragma once
#include <stdint.h>

namespace FuseYard {
constexpr int Width=15, Height=9, Tiles=Width*Height, Seats=5, ChargeLimit=10;
constexpr int FireBytes=(Tiles+7)/8, TileBytes=(3*Tiles+7)/8, SnapshotBytes=5+TileBytes+FireBytes+2*ChargeLimit+5*Seats;
constexpr uint8_t None=255, RoundCount=5;
constexpr uint16_t LastTick=635;
enum Tile:uint8_t { Floor, Wall, Crate, Reach, Pocket, Rail };
enum Direction:uint8_t { Stop, North, East, South, West };
constexpr uint8_t Start[Seats]={16,28,106,118,67};

struct Controls { uint8_t direction=Stop; bool drop=false, roll=false; };
struct Runner {
  uint8_t tile=None, reach=2, capacity=1, rails=0, score=0, delay=0;
};
struct Charge { uint8_t tile=None, fuse=0, owner=0, reach=0, direction=Stop; };
struct Yard {
  uint8_t tiles[Tiles]{}, fire[Tiles]{};
  Runner people[Seats];
  Charge charges[ChargeLimit];
  uint32_t random=1;
  uint16_t tick=0;
  uint8_t active=0, round=0, intermission=0;
  bool finished=false;

  uint32_t next() {
    random^=random<<13;
    random^=random>>17;
    random^=random<<5;
    return random;
  }
  static uint8_t neighbor(uint8_t tile,uint8_t direction) {
    if(tile>=Tiles)return None;
    switch(direction){
      case North:return tile>=Width?tile-Width:None;
      case East:return tile%Width<Width-1?tile+1:None;
      case South:return tile<Tiles-Width?tile+Width:None;
      case West:return tile%Width?tile-1:None;
      default:return None;
    }
  }
  static int distance(uint8_t a,uint8_t b) {
    int x=a%Width-b%Width,y=a/Width-b/Width;
    return (x<0?-x:x)+(y<0?-y:y);
  }
  bool track(uint8_t tile)const {return tile<Tiles && tile/Width==4;}
  bool warning()const {return tick>=76 && (tick-76)%104<14;}
  int wagon()const {
    if(tick<90)return -20;
    uint8_t step=(tick-90)%104;
    if(step>=19)return -20;
    return (tick-90)/104%2?Width-step:step-2;
  }
  bool onTrain(uint8_t tile)const {
    return track(tile)&& int(tile%Width)>=wagon()-1 && int(tile%Width)<=wagon();
  }
  int ring()const {return tick<480?0:1+(tick-480)/40;}
  bool closed(uint8_t tile)const {
    if(tile>=Tiles)return true;
    const uint8_t x=tile%Width,y=tile/Width;
    return x<ring()||y<ring()||x>=Width-ring()||y>=Height-ring();
  }
  bool clear(uint8_t tile)const {return tile<Tiles && tiles[tile]!=Wall && tiles[tile]!=Crate && !closed(tile);}
  int chargeAt(uint8_t tile)const {
    if(tile<Tiles)for(int i=0;i<ChargeLimit;++i)if(charges[i].tile==tile)return i;
    return -1;
  }
  bool canMove(uint8_t tile)const {return clear(tile)&&chargeAt(tile)<0&&!onTrain(tile);}
  void start(uint8_t mask,uint32_t seed) {
    *this=Yard{};
    active=mask&31;
    random=seed?seed:1;
    build();
  }
  void build() {
    ++round; tick=0; intermission=0;
    for(int i=0;i<Tiles;++i){
      bool safe=false;
      for(auto start:Start)safe|=distance(i,start)<=1;
      uint8_t x=i%Width,y=i/Width;
      if(safe||track(i))tiles[i]=Floor;
      else if((x%2==0&&y%2==0)||(y==0&&x%3==0)||(y==Height-1&&x%3==2))tiles[i]=Wall;
      else tiles[i]=next()%100<48?Crate:Floor;
      fire[i]=0;
    }
    for(int seat=0;seat<Seats;++seat){
      uint8_t points=people[seat].score;
      people[seat]=Runner{};
      people[seat].score=points;
      if(active&(1<<seat))people[seat].tile=Start[seat];
    }
    for(auto &charge:charges)charge=Charge{};
  }
  bool place(int seat,uint8_t direction=Stop) {
    Runner &runner=people[seat];
    uint8_t tile=runner.tile;
    if(!clear(tile)||chargeAt(tile)>=0)return false;
    uint8_t owned=0;
    for(const auto &charge:charges)owned+=charge.tile<Tiles&&charge.owner==seat;
    if(owned>=runner.capacity)return false;
    if(direction!=Stop&&(!track(tile)||!runner.rails||direction>West||direction%2))return false;
    for(auto &charge:charges)if(charge.tile==None){
      charge={tile,32,uint8_t(seat),runner.reach,direction};
      if(direction) --runner.rails;
      return true;
    }
    return false;
  }
  void ignite(uint8_t tile) {
    if(tiles[tile]==Crate){
      const uint8_t roll=next()%10;
      tiles[tile]=roll<2?Reach:roll<4?Pocket:roll<6?Rail:Floor;
    }
    fire[tile]=5;
    const int chained=chargeAt(tile);
    if(chained>=0)charges[chained].fuse=0;
  }
  void explode(Charge charge) {
    ignite(charge.tile);
    for(uint8_t dir=North;dir<=West;++dir){
      uint8_t tile=charge.tile;
      for(int range=0;range<charge.reach;++range){
        tile=neighbor(tile,dir);
        if(tile==None||tiles[tile]==Wall||closed(tile))break;
        const bool crate=tiles[tile]==Crate;
        ignite(tile);
        if(crate)break;
      }
    }
  }
  void step(const Controls (&input)[Seats]) {
    if(finished||!active)return;
    if(intermission){
      if(--intermission==0){
        if(round==RoundCount)finished=true;
        else build();
      }
      return;
    }
    ++tick;
    for(auto &heat:fire)if(heat)--heat;
    for(auto &charge:charges)if(charge.tile<Tiles){
      if(charge.direction && tick%2==0){
        uint8_t target=neighbor(charge.tile,charge.direction);
        if(canMove(target))charge.tile=target;
        else charge.direction=Stop;
      }
      if(charge.fuse)--charge.fuse;
      if(fire[charge.tile]||closed(charge.tile)||onTrain(charge.tile))charge.fuse=0;
    }
    // Earlier slots in the array can be lit by later slots.
    bool triggered;
    do {
      triggered=false;
      for(auto &charge:charges)if(charge.tile<Tiles&&!charge.fuse){
        const Charge live=charge;
        charge=Charge{};
        explode(live);
        triggered=true;
      }
    }while(triggered);
    uint8_t living=0,last=None;
    for(int seat=0;seat<Seats;++seat){
      Runner &runner=people[seat];
      if(runner.tile>=Tiles)continue;
      if(fire[runner.tile]||closed(runner.tile)||onTrain(runner.tile)){runner.tile=None;continue;}
      const auto &command=input[seat];
      if(command.roll)place(seat,command.direction==West?West:East);
      if(command.drop)place(seat);
      if(runner.delay)--runner.delay;
      if(!runner.delay&&command.direction){
        const uint8_t target=neighbor(runner.tile,command.direction);
        if(canMove(target)&&!fire[target]){
          runner.tile=target; runner.delay=2;
          switch(tiles[target]){
            case Reach: if(runner.reach<5)++runner.reach;break;
            case Pocket: if(runner.capacity<2)++runner.capacity;break;
            case Rail: if(runner.rails<3)++runner.rails;break;
            default:break;
          }
          tiles[target]=Floor;
        }
      }
      ++living; last=seat;
    }
    if(living<=1||tick>=LastTick){
      if(living==1)++people[last].score;
      intermission=25;
    }
  }
  void markBlast(uint8_t (&danger)[Tiles],uint8_t root,int reach,uint8_t fuse)const {
    if(root>=Tiles)return;
    if(fuse<danger[root])danger[root]=fuse;
    for(uint8_t direction=North;direction<=West;++direction){
      uint8_t tile=root;
      for(int i=0;i<reach;++i){
        tile=neighbor(tile,direction);
        if(tile==None||tiles[tile]==Wall||closed(tile))break;
        if(fuse<danger[tile])danger[tile]=fuse;
        if(tiles[tile]==Crate)break;
      }
    }
  }
  Controls cpu(int seat) {
    const Runner &runner=people[seat];
    if(runner.tile>=Tiles||intermission)return {};
    uint8_t danger[Tiles], visits[Tiles]{}, directions[Tiles], todo[Tiles], depths[Tiles];
    for(int i=0;i<Tiles;++i)danger[i]=(fire[i]||onTrain(i)||closed(i))?0:255;
    // Repeat to propagate a shorter fuse through linked charges.
    for(int pass=0;pass<ChargeLimit;++pass){
      bool needsPass=false;
      for(const auto &charge:charges)if(charge.tile<Tiles){
        uint8_t fuse=charge.fuse<danger[charge.tile]?charge.fuse:danger[charge.tile];
        needsPass|=fuse<charge.fuse;
        markBlast(danger,charge.tile,charge.reach,fuse);
      }
      if(!needsPass)break;
    }
    int read=0,end=1,best=-200;
    uint8_t start=runner.tile,direction=Stop;
    todo[0]=start; visits[start]=1; directions[start]=Stop; depths[start]=0;
    bool escape=false;
    while(read<end){
      uint8_t tile=todo[read++],depth=depths[tile];
      escape|=depth<=6&&tile%Width!=start%Width&&tile/Width!=start/Width;
      int rating=0;
      for(uint8_t dir=North;dir<=West;++dir){
        uint8_t nextTile=neighbor(tile,dir);
        if(nextTile==None)continue;
        if(tiles[nextTile]==Crate)rating+=3;
        if(depth>=8||visits[nextTile]||!canMove(nextTile)||danger[nextTile]<=2+depth*2)continue;
        visits[nextTile]=1; todo[end++]=nextTile;
        depths[nextTile]=depth+1; directions[nextTile]=depth?directions[tile]:dir;
      }
      if(tiles[tile]>=Reach)rating+=12;
      int targetDistance=20;
      for(int i=0;i<Seats;++i)if(i!=seat&&people[i].tile<Tiles){
        const int gap=distance(tile,people[i].tile);
        if(gap<targetDistance)targetDistance=gap;
      }
      rating-=targetDistance+depth;
      if(danger[tile]<18)rating-=25;
      if(track(tile)&&warning())rating-=12;
      if(ring())rating-=distance(tile,67)*2;
      rating+=next()%3;
      if(rating>best){best=rating;direction=directions[tile];}
    }
    bool target=false;
    for(uint8_t dir=North;dir<=West;++dir){
      uint8_t tile=start;
      for(int d=0;d<runner.reach;++d){
        tile=neighbor(tile,dir);
        if(tile==None||tiles[tile]==Wall)break;
        if(tiles[tile]==Crate){target=true;break;}
        for(int i=0;i<Seats;++i)target|=people[i].tile==tile;
      }
    }
    return {direction, escape&&target&&danger[start]>29&&next()%6==0, false};
  }
  uint8_t winners()const {
    uint8_t result=0,high=0;
    for(int i=0;i<Seats;++i)if(active&(1<<i)){
      if(people[i].score>high){high=people[i].score;result=0;}
      if(people[i].score==high)result|=1<<i;
    }
    return result;
  }
  void encode(uint8_t *out)const {
    out[0]=uint8_t(tick); out[1]=tick>>8; out[2]=round; out[3]=active;
    out[4]=finished?128:intermission;
    uint8_t *map=out+5,*flames=map+TileBytes,*objects=flames+FireBytes;
    for(int i=0;i<TileBytes+FireBytes;++i)map[i]=0;
    for(int i=0;i<Tiles;++i){
      const int bit=i*3, offset=bit%8;
      map[bit/8]|=tiles[i]<<offset;
      if(offset>5)map[bit/8+1]|=tiles[i]>>(8-offset);
      if(fire[i])flames[i/8]|=1u<<(i%8);
    }
    for(const auto &charge:charges){*objects++=charge.tile;*objects++=charge.fuse;}
    for(const auto &runner:people){
      *objects++=runner.tile; *objects++=runner.reach; *objects++=runner.capacity;
      *objects++=runner.rails; *objects++=runner.score;
    }
  }
  bool decode(const uint8_t *in) {
    const uint16_t timer=uint16_t(in[0])|(uint16_t(in[1])<<8);
    if(timer>LastTick||in[2]<1||in[2]>RoundCount||!in[3]||in[3]>31||
        (in[4]>25&&(in[4]!=128||in[2]!=RoundCount)))return false;
    Yard view;
    view.tick=timer; view.round=in[2]; view.active=in[3]; view.finished=in[4]==128;
    view.intermission=view.finished?0:in[4];
    const uint8_t *map=in+5,*flames=map+TileBytes,*objects=flames+FireBytes;
    for(int i=0;i<Tiles;++i){
      const int bit=i*3, offset=bit%8;
      unsigned value=map[bit/8]>>offset;
      if(offset>5)value|=map[bit/8+1]<<(8-offset);
      value&=7;
      if(value>Rail)return false;
      view.tiles[i]=value;
      view.fire[i]=(flames[i/8]>>(i%8))&1;
    }
    for(auto &charge:view.charges){
      charge.tile=*objects++; charge.fuse=*objects++;
      if((charge.tile>=Tiles&&charge.tile!=None)||charge.fuse>32)return false;
    }
    for(int i=0;i<Seats;++i){
      Runner &runner=view.people[i];
      runner.tile=*objects++;runner.reach=*objects++;runner.capacity=*objects++;
      runner.rails=*objects++;runner.score=*objects++;
      if((runner.tile!=None&&(runner.tile>=Tiles||!(view.active&(1<<i))))||
          runner.reach<2||runner.reach>5||runner.capacity<1||runner.capacity>2||
          runner.rails>3||runner.score>view.round)return false;
    }
    *this=view;
    return true;
  }
};
}
