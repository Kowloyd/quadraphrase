#include "../Source/Freeze/OfflineRenderer.h"
#include <cstdio>
using namespace qp;
int main(){ auto p=std::make_unique<Project>(); for(auto&q:p->seq){q.params[P::Enabled]=1;q.params[P::HVel]=.35f;q.params[P::HTime]=.12f;}
 const int ch[4][5]={{53,57,60,64,67},{57,60,64,67,71},{50,53,57,60,64},{58,62,65,69,72}}; const int bass[4]={41,45,38,46};
 auto note=[&](int s,int pt,int st,int v,int key,float dur,int vel){auto&x=p->seq[s].patterns[pt].steps[st];x.active=1;x.v[v].on=1;x.v[v].pitch=key;x.v[v].dur=dur;x.v[v].gate=.98f;x.v[v].vel=vel;};
 for(int s=0;s<4;++s){auto&q=p->seq[s];q.params[P::Div]=3;q.params[P::Chain]=6;q.chainLen=4;for(int k=0;k<4;++k){q.chain[k]={uint8_t(k),1,50,{}};q.patterns[k].length=8;}}
 for(int k=0;k<4;++k){ // 1/8 steps, one bar per pattern
  for(int i=0;i<5;++i)note(0,k,0,i,ch[k][i],8,52); note(1,k,0,0,bass[k],8,58); note(1,k,4,0,bass[k]+12,4,40);
  const int mel[4][8]={{72,0,69,0,0,67,69,0},{76,0,0,74,72,0,0,0},{69,0,72,0,77,0,76,0},{74,0,0,72,0,69,0,0}};
  for(int i=0;i<8;++i)if(mel[k][i])note(2,k,i,0,mel[k][i],2,70); note(3,k,3,0,81+(k%2?3:0),3,38);note(3,k,6,0,84,3,34);
  for(int i:{3,6})p->seq[3].patterns[k].steps[i].prob=.6f; }
 auto&a=p->seq[0].params;a[P::ArpMode]=2;a[P::ArpType]=2;a[P::ArpRate]=3;a[P::ArpRange]=1;a[P::ArpGate]=1.5f;a[P::ArpHuman]=.3f;
 auto&m=p->seq[2].params;m[P::GenOn]=1;m[P::Scale]=10;m[P::Root]=5;m[P::MuOn]=1;m[P::MuAmt]=.3f;m[P::MuRate]=4;m[P::NoteLo]=64;m[P::NoteHi]=84;m[P::Seed]=11;
 offline::Request r;r.project=p.get();r.bpm=66;r.beats=96;
 for(auto&e:offline::render(r))if((e.b0&0xF0)==0x90||(e.b0&0xF0)==0x80)printf("%f %d %d %d %d\n",e.beat,(e.b0&0xF0)==0x90,e.b0&15,e.b1,e.b2);}
