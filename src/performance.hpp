#pragma once
// Keep the complete 0.0.1 parameter block intact. New controls are append-only.
enum Extra {Swing,Repeats,Pulses,Rotation,Velocity,Spread,Morph,Protect,ExtraCount};
constexpr int GlobalSwing=Base+8*trackParamCount, Mask=GlobalSwing+1, Quant=Mask+1, More=Quant+1;
constexpr int extra(int t,int c){return More+t*ExtraCount+c;}
constexpr Spec extraSpec[]={
 {"Swing %",-45,45,0},{"Ratchets",1,8,1},{"Euclid hits",0,64,0},{"Euclid shift",-63,63,0},
 {"Velocity %",1,100,80},{"Velocity spread %",0,100,20},{"A/B morph %",0,100,0},{"Track lock",0,1,0}
};
enum {RootIn=13,WeightIn,OctaveIn,HumanizeIn,ChordIn,InputCount};
constexpr int VelOut=33;
constexpr int customMode=13;
constexpr int Page=extra(8,0);
// FORM is patch-wide. Its controls follow the original parameter block.
enum FormParam {FormOn=Page+1,FormLoop,SceneAt,BarsAt=SceneAt+8,ChordAt=BarsAt+8,
 RoleAt=ChordAt+8,ReplyAt=RoleAt+8,PhraseAt=ReplyAt+8,paramCount=PhraseAt+8};
inline constexpr const char* roles[]={"Free","Triad","Root","Third","Fifth"};
inline constexpr const char* externalRoles[]={"Free","Nearest","Bass","Voice 2","Voice 3"};

// Preserve the played inversion, including doubled voices. No heap work in process().
struct InputChord {
 int note[16]{},count=0;
 void read(const engine::Input& port){
  count=0;
  for(int i=0;i<port.channels&&i<16;i++){
   float volts=port.voltages[i];
   if(!std::isfinite(volts))continue;
   int n=int(std::round(std::clamp(volts,-10.f,10.f)*12));
   int j=count++;
   while(j&&note[j-1]>n){note[j]=note[j-1];--j;}
   note[j]=n;
  }
 }
 int voice(int pitch,int role,int octave) const {
  if(!count||!role)return pitch;
  if(role>=2)return std::clamp(note[(role-2)%count]+12*octave,-120,120);
  int best=pitch,distance=100;
  for(int i=0;i<count;i++){
   int delta=wrap(note[i]-pitch+6,12)-6;
   if(pitch+delta>120)delta-=12;
   if(pitch+delta< -120)delta+=12;
   if(std::abs(delta)<distance){distance=std::abs(delta);best=pitch+delta;}
  }
  return best;
 }
};
inline constexpr const char* replies[]={"Off","Echo","Rise","Fall","Mirror","Reverse"};
inline constexpr int phraseSteps[]={2,4,8,16};
constexpr int perTrack=trackParamCount+ExtraCount+128;
constexpr int sceneSize=8*perTrack+10;
constexpr int currentGlobals[]={Bpm,Root,Scale,Weight,Solo,GlobalSwing,Mask,Target,Poly,Bipolar};

// One atomic word per grid cell. Byte 0 is 0 for generated, 1 for a rest,
// or a pitch relative to the root, biased by 128. Other fields are optional.
struct Cell {
 int pitch=0,repeats=0,velocity=0;
 int pack() const {return pitch|(repeats<<8)|(velocity<<12);}
 static Cell unpack(int word){
  return {word&255,std::min(8,(word>>8)&15),std::min(100,(word>>12)&127)};
 }
};
struct PatternData {
 std::atomic<int> cell[64]{},b[64]{},history[8]{};
 int knownSeed=-1;
 PatternData(){clear();}
 void clear(){
  for(auto& x:cell)x=0;
  for(auto& x:b)x=0;
  for(auto& x:history)x=-1;
  knownSeed=-1;
 }
 void remember(int seed){
  if(knownSeed==seed)return;
  if(knownSeed>=0){
   for(int i=7;i>0;i--)history[i]=history[i-1].load();
   history[0]=knownSeed;
  }
  knownSeed=seed;
 }
};
struct SceneSlot {
 std::atomic<bool> valid{false};
 std::atomic<int> data[sceneSize]{};
};
struct ScaleMap {
 int custom[13]{1,0};
 int mode=0,root=0,weight=0;
 const int* notes() const {return mode==customMode?custom:scales[mode];}
 void set(int mask){
  custom[0]=0;
  for(int i=0;i<12;i++)if(mask&(1<<i))custom[++custom[0]]=i;
  if(!custom[0]){custom[0]=1;custom[1]=0;}
 }
 int snap(int note) const {
  auto s=notes();int best=100;
  for(int i=1;i<=s[0];i++){
   int diff=wrap(s[i]-note+6,12)-6;
   if(std::abs(diff)<std::abs(best))best=diff;
  }
  return std::clamp(note+best+root,-120,120);
 }
};
enum Operation {CopyTrack=1,PasteTrack,CaptureB,RecallSeed,SaveScene,ClearEdits,ClearB};
struct Sound {
 Line::Event event;
 int repeats,velocity;
};


// Scale degree arithmetic works on the current scale, including sparse custom masks.
inline int shiftDegree(const int* notes,int root,int pitch,int offset){
 int count=notes[0],pc=wrap(pitch-root,12),i=0;
 while(i<count-1&&notes[i+1]!=pc)++i;
 int next=wrap(i+offset,count);
 return std::clamp(pitch-pc+notes[1+next]+12*((i+offset-next)/count),-120,120);
}
inline int voiceChord(const int* notes,int root,int pitch,int degree,int role){
 int best=pitch,distance=100;
 for(int k=0;k<3;k++){
  if(role!=1&&role!=2+k)continue;
  int pc=wrap(root+notes[1+wrap(degree+2*k,notes[0])],12);
  int delta=wrap(pc-pitch+6,12)-6;
  if(pitch+delta>120)delta-=12;
  if(pitch+delta< -120)delta+=12;
  if(std::abs(delta)<distance){distance=std::abs(delta);best=pitch+delta;}
 }
 return best;
}
