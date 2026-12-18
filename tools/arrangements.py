"""Rebuild the three 0.0.7 performance patches from Velvet Relay's studio wiring."""
from pathlib import Path
import math, json
root = Path(__file__).resolve().parents[1]
folder = root/'examples'
titles = ['The Architecture of Silence','Saints in Static','Betonherz']
# Relative to C4. The bottom note is kept on channel one, including inversions.
chords = [
 [[-17,-10,-2,4,9],[-14,-7,-3,2,5],[-19,-12,-3,4],[-12,-5,2,7],
  [-17,-10,-2,4,9],[-15,-10,-3,4],[-14,-7,-3,2,5],[-12,-5,2,4,7]],
 [[-15,-8,0,7],[-19,-12,-3,4],[-12,-5,0,4],[-17,-10,-5,2],
  [-15,-8,0,4],[-19,-12,-3,4],[-22,-15,-7,0],[-20,-13,-5,2]],
 [[-18,-11,-6,1],[-18,-11,-2,1],[-18,-11,-6,1],[-17,-10,-5,2],
  [-18,-11,-6,1],[-18,-11,-2,1],[-21,-14,-9,-2],[-20,-13,-8,-1]]]
def params(p):
 return [dict(id=k,value=v) for k,v in sorted(p.items())]
def track(notes, rate=20, gate=60, octave=0, swing=0, seed=82, follow=0, chance=100, spread=5):
 cells=[]
 for j,n in enumerate(notes):
  value=1 if n is None else 0 if n=='x' else 128+n
  cells.append(value if value<2 else value+((93 if j%4==0 else 76 if j%2==0 else 62)<<12))
 return [chance,0,0,gate,0,0,0,0,seed,len(notes),rate,0,octave,follow,0,0,0,10,100,0]+[100]*8+[swing,1,0,0,82,spread,0,0]+cells+[0]*(128-len(notes))
def pulse(hits,n=16,**kw):
 return track(['x' if i in hits else None for i in range(n)],**kw)
def build(song):
 ambient,pop,club=[song==i for i in range(3)]
 bpm,key,bars=[(76,7,6),(112,9,8),(134,6,12)][song]
 data=json.loads((folder/'Drift - Velvet Relay.vcv').read_bytes())
 modules={m['id']:m for m in data['modules']}
 cables=data['cables']
 def adjust(i,p):
  v={x['id']:x['value'] for x in modules[i]['params']}
  v.update(p)
  modules[i]['params']=params(v)
 def cable(src,o,dst,j,color='#f3374b'):
  cables.append(dict(id=1+max(c['id'] for c in cables),outputModuleId=src,outputId=o,inputModuleId=dst,inputId=j,color=color))
 for i,notes in enumerate(chords[song]):
  modules[100+i]['params']=params({0:-1,3:1,368:1,369:4,**{184+n:1 for n in notes}})
 # Replace the bell oscillator and leave room for the wider panel.
 for m in modules.values():
  x,y=m['pos']
  if y==1 and x>49:m['pos'][0]+=10
 modules[30].update(plugin='SurgeXTRack',model='SurgeXTOSCFM2',version='2.2.9.0',params=params({1:[.19,.25,.35][song],2:.015,3:.11,4:.025,12:.12}))
 cable(31,0,30,2,color='#00b56e')
 data['modules'].append(dict(id=126,plugin='PUNOVintage',model='SWIRL',version='2.3.0',pos=[181,2],params=params({0:.57,1:.43,2:[.24,.39,.56][song],3:.44,4:[.12,.29,.45][song]})))
 for c in cables:
  if c['outputModuleId']==20:c.update(outputModuleId=126)
  if c['outputModuleId']==2 and c['inputModuleId']==1 and c['inputId']==15:c['inputId']=16
  if c['outputModuleId']==26:c['outputId']=[0,1,2][song]
  if c['outputModuleId']==22:c['outputId']=[1,2,3][song]
 cable(20,0,126,1)
 if ambient:
  # Drive only the filtered upper octave. The sine sub stays clean.
  for m in modules.values():
   if m['pos'][1]==0 and m['pos'][0]>=114:m['pos'][0]+=10
  data['modules'].append(dict(id=127,plugin='PUNOVintage',model='KELVORDIST',version='2.3.0',pos=[114,0],params=params({0:.18,1:.66})))
  for c in cables:
   if c['outputModuleId']==13 and c['inputModuleId']==65:c.update(inputModuleId=127,inputId=0)
  cable(127,0,65,1)
 for i in (42,43,57,73):
  adjust(i,{0:math.log10(60000/bpm*(.5 if i==43 else .75))/4,1:[.51,.35,.29][song],3:[.46,.32,.28][song]})
 adjust(44,{0:.86,1:[.52,.32,.21][song],5:[.74,.51,.46][song]})
 adjust(28,{0:[.44,.52,.33][song]})
 adjust(32,{0:[.37,.32,.23][song]})
 adjust(24,{0:[.28,.36,.34][song]})
 adjust(25,{0:[.32,.42,.33][song],2:[.21,.35,.51][song],3:[.26,.39,.45][song]})
 adjust(27,{0:[.52,.16,.03][song],1:.53,2:.37,3:[.68,.54,.31][song]})
 adjust(31,{0:.08,1:[.69,.55,.31][song],2:.04,3:[.71,.56,.4][song]})
 adjust(11,{0:[.32,.06,.02][song],1:.47,2:.71 if ambient else .59,3:[.68,.36,.22][song]})
 adjust(12,{0:[.41,.69,.59][song]})
 adjust(65,{0:[.16,.48,.46][song]})
 adjust(13,{0:[.24,.33,.31][song],3:[.18,.29,.31][song]})
 adjust(55,{0:[.4,.78,.85][song],1:[.62,.92,1][song]})
 adjust(75,{0:[.03,.04,.113][song]})
 adjust(50,{0:[.052,.068,.046][song],1:[.54,.56,.67][song]})
 for i in (58,59):adjust(i,{0:[.50,.46,.39][song]})
 for i in (15,19):adjust(i,{0:[.61,.43,.12][song],3:[.77,.62,.49][song]})
 for i in (16,20):adjust(i,{0:[.43,.34,.25][song]})
 for i in (1,2):
  p={0:0,2:0,5:bpm,6:key,7:3,8:0,12:0,13:4 if i==1 else 1,307:5,308:1,309:0,242:1,358:0,359:1,579:1,580:1}
  # Send humanize CV to the short arp steps, never to the bar-long sub.
  if ambient and i==1:p[11]=4
  scenes=[];grooves=[];phrasing=[]
  for s in range(8):
   p.update({310+s:s+1,318+s:4 if club and s==7 else bars,326+s:0,342+s:0,350+s:2,561+s:[1,2,7,3,6,7,8,10][s]})
   peak=s in (3,6)
   rows=[[] for _ in range(12)]
   bass,arp,lead,answer,kick,snare,hat,metal,tom,air,sub,shade=rows
   for j in range(64):
    bar,z=divmod(j,16)
    last=bar==3
    accent=last and peak
    if ambient:
     b=[0] if s in (1,2,3,5,6) else []
     a=[2,7,10,14] if peak else [0,6,11] if s in (2,5) else []
     kd=[0] if peak and bar%2==0 else []
     sd=[];hh=[];mt=[10] if peak and last else []
     tm=[12] if s in (2,3,6) and bar%2 else []
     fx=[4] if last and s in (1,4,5) else []
    elif pop:
     b=([0,3,6,8,10,14] if bar%2==0 else [0,2,7,8,11,13,15]) if s not in (0,4,7) else [0,10] if s==4 else []
     a=([0,2,4,6,8,10,12,14] if peak else [2,6,9,14]) if s not in (4,7) else []
     kd=[0,6,8,11,14] if peak else [0,8,11] if s not in (0,4,7) else []
     sd=[4,12]+([14,15] if accent else []) if kd else []
     hh=list(range(0,16,2))+([7,13] if peak else []) if kd or s==0 else []
     mt=[3,10] if peak else [];tm=[9,14] if last and kd else [];fx=[15] if last and s!=7 else []
    else:
     b=([2,5,6,10,14,15] if peak else [2,6,10,14]) if s not in (0,4) else []
     a=([1,3,4,6,7,9,11,14] if peak else [1,6,11,14]) if s in (2,3,5,6) else []
     kd=[0,4,8,12] if s!=4 and not(s==5 and bar==3) else []
     sd=[4,12] if s in (2,3,6) else [12] if s==5 else []
     hh=[2,6,10,14]+([3,5,9,11,15] if peak else []) if s not in (0,4) else []
     mt=[1,7,10,13] if peak else [3,11] if s in (1,2,5,7) else []
     tm=[3,9,15] if s in (1,2,3,6) else [];fx=[0] if last and s!=7 else []
    for row,hits in zip([bass,arp,kick,snare,hat,metal,tom,air],[b,a,kd,sd,hh,mt,tm,fx]):
     row.append('x' if z in hits else None)
    sub.append('x' if z==0 and s in (2,3,5,6) else None)
    shade.append('x' if z==0 and s not in (0,7) else None)
   if ambient:
    motif={0:7,5:14,8:12,14:10,18:3,24:5,27:7}
    echo={3:19,10:17,15:14,22:12,28:14}
    if peak:motif.update({6:15,11:7,17:12,26:10,30:14})
    if s==4:motif={4:14,11:10,20:7}
    lead=[motif.get(j) if s not in (0,7) else None for j in range(32)]
    answer=['x' if j in echo and s in (1,3,4,6,7) else None for j in range(32)]
   elif pop:
    motif={0:0,3:7,5:10,7:12,10:7,13:5,16:3,19:5,22:7,26:3,29:2,31:0}
    if peak:motif={0:12,3:15,5:12,6:10,9:7,12:10,15:12,18:7,21:5,24:3,27:5,29:3,31:0}
    if s==4:motif={0:7,7:5,14:3,20:0}
    lead=[motif.get(j) if s in (1,2,3,4,6,7) else None for j in range(32)]
    answer=['x' if j in [2,6,11,14,17,20,23,28] and s in (2,3,5,6) else None for j in range(32)]
    for j,n in [(6,-24),(14,-17),(30,-14),(42,-24),(62,-26)]:
     if bass[j] is not None:bass[j]=n
   else:
    lead=[{1:0,4:7,7:3,10:0,13:10}.get(j) if s in (3,4,5,6) else None for j in range(15)]
    answer=['x' if j in [2,5,8,12] and s in (2,3,4,6) else None for j in range(13)]
    if s==5 or peak:
     for j in [15,31,47,63]:snare[j]='x'
   if club and s==0:
    for j in [14,22,30,38,46,54,58,62]:hat[j]='x'
    for j in [27,59]:metal[j]='x'
   if club and s==4:
    for j in [8,30,44,56,60,61,62,63]:tom[j]='x'
   if s==7:
    for row in [bass,kick,snare,hat,metal,tom,lead,answer]:
     if club:
      row[48:]=[None]*max(0,len(row)-48)
     else:row[len(row)//2:]=[None]*(len(row)-len(row)//2)
    if club:kick[48]=0
   pads=[0,4,8,12] if not club else [0,6,10] if s in (2,3,4,5,6) else []
   if s==7:pads=[] if club else [0,4,8]
   # A /4 step lasts a full bar. Link pairs on the sustained sub, then
   # give the next kick a fresh attack. Other songs keep their sixteenths.
   art=[0]*512
   if ambient and i==1:
    low=track(bass[::16],8,91 if peak else 96,-1)
    if bass[0] is not None:
     for step in (0,2):
      art[step]=1<<10
      art[step+1]=6<<11
   else:
    low=track(bass,20,51 if pop else 34,-1,0 if club else 4)
   phrasing.append(art)
   lanes=[low,
    pulse(pads,rate=13,gate=97,octave=1),pulse(pads,rate=13,gate=95,octave=1),
    track(arp,20,37,1,6 if pop else 0,209+s),track(lead,20 if club else 17,82 if not club else 32,0,3,327),
    track(answer,20 if club else 17,52,1,3,73+s,5),track(shade,20,88,0),track([None])] if i==1 else [
    track(kick,20,12),track(snare,20,14),track(hat,20,10,0,6 if pop else 1),track(metal,20,11,0,4),track(tom,20,13),track(air,20,10),track([None]*16,13,12,0,0,89+s),track([0],8,10)]
   scene=sum(lanes,[])+[bpm,key,3,0,0,0,1193,p.get(11,1),0,0]
   assert len(scene)==1322
   scenes.append(scene)
   g=sum(([v]*8 for v in [0,100,100,0,0,0,0,100,0,0,1,0,0,0,0,0,0]),[])
   if i==1:
    g[64:72]=[1,4,4,5,2,3,0,0]
    g[72+3]=([7,7,5,8,10,11,14,0] if ambient else [5,7,8,10,2,7,11,1] if pop else [0,5,12,15,2,14,13,1])[s]
    g[80+3]=2 if peak else 1
    g[88+3]=s%4
    g[96+3]=[68,17,5][song];g[96+5]=[74,16,30][song]
    g[104+5]=[94,42,18][song]
    g[120+5]=[1,3,2,4,5,1,3,4][s] if not club else 1
    g[128+3]=[3,7,1,3,6,5,4,2][s] if not pop else 7
    g[128+5]=[3,4,7][song]
    if club:g[6*8+3]=1;g[7*8+3]=90
   else:
    g[0+1]=3;g[8+1]=40;g[16+1]=24
    g[128+2]=[0,3,1,3,0,5,4,2][s]
    g[128+3]=7
   grooves.append(g)
  for t,lane in enumerate([scenes[0][j*164:(j+1)*164] for j in range(8)]):
   p.update({16+28*t+k:x for k,x in enumerate(lane[:28])})
   p.update({243+8*t+k:x for k,x in enumerate(lane[28:36])})
   if i==1 and t==5:p[360+t]=-5;p[368+t]=22
   p[334+t]=[2,3,4,0,0,0,2,0][t] if i==1 else 0
   for k,base in enumerate([377,385,393,401,409,586,594,602,610,618,626,634,642,650,658,666,674]):p[base+t]=grooves[0][k*8+t]
  modules[i].update(params=params(p),version='2.0.0.7',data=dict(steps=[scenes[0][t*164+36:(t+1)*164]+[-1]*8 for t in range(8)],scenes=scenes,sceneGrooves=grooves))
  if ambient and i==1:
   modules[i]['data']['scenePhrasing']=phrasing
 # Velvet Relay supplies the transport and the shared voice labels.
 labels=modules[620]['data']['labels']
 for l in labels:
  if l['moduleId']==30:l.update(text='FM voice',x=46.8,width=86.4)
 for target,text in [(126,'Swirl')]+([(127,'Drive')] if ambient else []):
  labels.append(dict(labels[0],moduleId=target,text=text,x=23.25,y=1.0,width=58.5,size=15.0,color='#ffae88'))
 out=folder/('Drift - '+titles[song]+'.vcv')
 out.write_text(json.dumps(data,separators=(',',':'))+'\n',encoding='utf8')
 print(out.name,(7*bars+(4 if club else bars))*240/bpm)
if __name__=='__main__':
 for song in range(3):build(song)
