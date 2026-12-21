(()=>{
 const media=matchMedia('(prefers-reduced-motion: reduce)');
 let paused=media.matches, raf, last=0, elapsed=media.matches?4200:0, lastTitle=-100;
 const letters=new Map(),scenes=new Map();
 function title(el){
  const c=document.createElement('canvas'),source=document.createElement('canvas');
  const st=getComputedStyle(el),fontSize=parseFloat(st.fontSize);
  const w=c.width=source.width=Math.ceil(el.offsetWidth*2.2);
  const h=c.height=source.height=Math.ceil(el.offsetHeight*2.4);
  const g=source.getContext('2d'),d=c.getContext('2d');
  g.font=(2*fontSize)+'px Ox';g.letterSpacing=parseFloat(st.letterSpacing||0)*2+'px';
  const text=el.textContent, m=g.measureText(text);
  g.fillStyle=st.color;g.textAlign='center';
  g.fillText(text,w/2,(h+m.actualBoundingBoxAscent-m.actualBoundingBoxDescent)/2);
  el.append(c);el.classList.add('ready');
  return time=>{
   d.clearRect(0,0,w,h);
   const rip=paused?0:Math.pow(Math.max(0,Math.sin(time*.00126)),70);
   for(let y=0;y<h;y+=2){
    d.globalAlpha=(y%16===0?.73:1)*(Math.random()<.033?.28:1);
    const x=(Math.random()-.5)*(3+12*rip)+(y%38===0?5:0);
    d.drawImage(source,0,y,w,2,x,y,w,2);
   }
   d.globalAlpha=1;
   for(let i=0;i<w*h/165;i++)d.clearRect(Math.random()*w,Math.random()*h,Math.random()*6,1+Math.random()*2);
  };
 }
 // Match the intro's 960 x 540 plate coordinates and CSS product accents.
 function scene(el){
  const c=el.querySelector('canvas'),g=c.getContext('2d');
  const ratio=Math.min(2,window.devicePixelRatio||1.5,3200/el.clientWidth);
  const w=c.width=Math.round(el.clientWidth*ratio),h=c.height=Math.round(el.clientHeight*ratio);
  const scale=Math.max(w/960,h/540);
  const css=getComputedStyle(el);
  const colors=['audio','video','link'].map(id=>css.getPropertyValue('--sc-'+id).trim());
  const dust=Array.from({length:80},()=>[Math.random()*960,Math.random()*540,Math.random()*6.28]);
  const ease=x=>(x=Math.max(0,Math.min(1,x)),x*x*(3-2*x));
  function line(x,y,u,v,color,width,opacity){
   g.globalAlpha=opacity;g.strokeStyle=color;g.lineWidth=width;
   g.beginPath();g.moveTo(x,y);g.lineTo(u,v);g.stroke();
  }
  function bloom(x,y,r,color,a){
   const grad=g.createRadialGradient(x,y,0,x,y,r);
   grad.addColorStop(0,color);grad.addColorStop(.24,color+'62');grad.addColorStop(1,color+'00');
   g.globalAlpha=a;g.fillStyle=grad;g.fillRect(x-r,y-r,2*r,2*r);
  }
  function incoming(i,t){
   const color=colors[i],slope=(i-1)*1.565;
   const reach=ease((t-.16*i)/1.44),dy=214.7*(1-reach);
   const power=ease((t-.16*i)/.34)*(1-ease((t-10.95)/1.05));
   const phase=((t+2.7*i)%3.45)/3.45;
   const pulse=.79+.21*Math.sin(t*2.35+i);
   const ray=(width,a)=>line(214.7*slope,-214.7,dy*slope,-dy,color,width,power*a);
   for(const [width,a] of [[17,.022],[9,.055],[5,.09],[2.8,.22]])ray(width,a*pulse);
   ray(1.34,1);
   const p=Math.max(dy,214.7*(1-phase));
   bloom(slope*p,-p,10,color,power*.78*Math.sin(phase*Math.PI));
   const glass=i===1?138:72;
   bloom(glass*slope,-glass,11,color,power*pulse*.56*ease((glass-dy)/9));
   bloom(dy*slope,-dy,8,color,power*.76*(1-reach));
  }
  function shaft(t){
   const len=158*ease((t-1.8)/.57);
   if(!len)return;
   g.save();
   const a=1-ease((t-10.52)/.67);
   // Clip the light to the curved crown of the foreground figure.
   g.beginPath();g.rect(-55,0,110,len);g.clip();
   g.beginPath();g.rect(-55,0,110,220);g.moveTo(27,180.7);g.arc(0,180.7,27,0,Math.PI*2);g.clip('evenodd');
   g.globalAlpha=a;g.fillStyle='#000';g.beginPath();g.moveTo(0,0);
   g.lineTo(-19,161);g.lineTo(19,161);g.fill();
   for(const side of [-1,1]){
    for(const [width,alpha] of [[16,.055],[8,.11],[3,.22],[.96,.85]])
     line(0,0,side*19,161,'#dedede',width,a*alpha);
   }
   g.restore();
   bloom(0,154,18,'#eeeeee',a*ease((len-147)/10)*(.19+.55*Math.exp(-(((t-2.37)/.28)**2))));
  }
  return time=>{
   const t=(time*.001)%12;
   g.clearRect(0,0,w,h);g.save();
   g.translate(w/2,h/2);g.scale(scale,scale);g.translate(0,-55.3);
   g.fillStyle='#ddd';
   for(const [x,y,a] of dust){
    g.globalAlpha=.16+.13*Math.sin(a+t*2.0944);
    g.fillRect(x-480+4*Math.sin(a+t*Math.PI/6),y-214.7+6*Math.cos(a+t*Math.PI/6),.85,.85);
   }
   shaft(t);
   for(let i=0;i<3;i++)incoming(i,t);
   bloom(0,0,6,'#ffffff',ease((t-1.69)/.12)*(1-ease((t-10.9)/.6))*(.5+.47*Math.exp(-(((t-1.83)/.18)**2))));
   g.restore();
  };
 }
 function draw(time,force=false){
  const updateTitles=time-lastTitle>=75;
  if(updateTitles)lastTitle=time;
  for(const [el,paint] of (updateTitles?[...letters,...scenes]:scenes)){
   const r=el.getBoundingClientRect();if(force||paused||time===0||r.height>0&&r.bottom>=0&&r.top<innerHeight)paint(time);
  }
 }
 function run(time){
  if(paused||document.hidden)return;
  if(time-last>=1000/32){
   if(last)elapsed+=Math.min(100,time-last);
   draw(elapsed);last=time;
  }
  raf=requestAnimationFrame(run);
 }
 function refresh(){
  cancelAnimationFrame(raf);
  for(const [el] of letters){el.classList.remove('ready');el.querySelector('canvas')?.remove()}
  letters.clear();scenes.clear();
  document.querySelectorAll('.erode').forEach(el=>letters.set(el,title(el)));
  document.querySelectorAll('.sc-scene').forEach(el=>scenes.set(el,scene(el)));
  document.querySelectorAll('canvas').forEach(c=>{if(c.paintSignal)scenes.set(c,c.paintSignal)});
  motion();lastTitle=-100;draw(elapsed,true);
 }
 function motion(){
  cancelAnimationFrame(raf);last=0;
  document.querySelectorAll('.sc-motion').forEach(b=>{
   b.classList.toggle('still',paused); b.title=paused?'Play animation':'Pause animation';b.setAttribute('aria-label',b.title);
   b.onclick=()=>{paused=!paused;motion()};
  });
  if(!paused&&(letters.size||scenes.size))raf=requestAnimationFrame(run);
 }
 media.addEventListener('change',()=>{paused=media.matches;if(paused)elapsed=4200;refresh()});
 let id;function sync(){clearTimeout(id);id=setTimeout(refresh,70)}
 addEventListener('resize',sync);addEventListener('load',sync);addEventListener('sc-page',sync);
 document.addEventListener('visibilitychange',sync);
 document.fonts.load('600 64px Ox').then(refresh);
})();
