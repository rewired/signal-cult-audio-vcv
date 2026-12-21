(()=>{
 const {sin,cos,PI,exp,abs}=Math;
 function draw(cover,i){
  const c=document.createElement('canvas'),s=3;
  c.width=400*s;c.height=176*s;c.setAttribute('aria-hidden','true');cover.append(c);
  const g=c.getContext('2d'),accent=getComputedStyle(cover).getPropertyValue('--accent').trim(),grey='#ebebeb';
  c.paintSignal=ms=>{
  const t=ms*.001;
  g.resetTransform();g.clearRect(0,0,c.width,c.height);
  let seed=341+i;
  function r(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
  g.scale(s,s);g.translate(286,88);
  function stroke(fn,color=grey,alpha=.5,width=.5){
   g.beginPath();fn();g.strokeStyle=color;g.globalAlpha=alpha;g.lineWidth=width;g.stroke()
  }
  const line=(x,y,u,v,...opts)=>stroke(()=>{g.moveTo(x,y);g.lineTo(u,v)},...opts);
  const ring=(x,y,w,h,...opts)=>stroke(()=>g.ellipse(x,y,w,h,0,0,2*PI),...opts);
  function star(x,y){
   g.shadowBlur=15;g.shadowColor=accent;
   line(x-9,y,x+9,y,accent,1,1);line(x,y-9,x,y+9,accent,1,1);
   g.fillStyle=grey;g.globalAlpha=1;g.fillRect(x-1.6,y-1.6,3.2,3.2);g.shadowBlur=0;
  }
  g.globalCompositeOperation='lighter';
  line(-146,0,112,0,grey,.25);line(0,-85,0,85,grey,.25);
  for(let n=-18;n<19;n++)line(n*6,-1,n*6,n%5?1:3,grey,.48);
  for(let n=0;n<550;n++){g.fillStyle=grey;g.globalAlpha=r()*.4;g.fillRect(r()*210-105,r()*146-73,r(),r())}
  if(i===0){
   ring(0,0,66,66,grey,.47);ring(0,0,50,50,accent,.4);
   for(let j=0;j<23;j++){
    const k=j/22;
    stroke(()=>{for(let x=-145;x<120;x++){
     const y=exp(-((x/59)**2))*((34+18*k+7*sin(t*2+k))*sin(x*.105-k*3.1-t*1.8)+9*sin(x*.21+k*2+t));
     g.lineTo(x,y);
    }},j%6?accent:grey,.48,.65);
   }
   star(0,-66);star(0,66);
  }else if(i===1){
   ring(0,0,71,71,grey,.65);
   for(let j=-24;j<=24;j++){
    const x=52-j*j*.012,y=j*2;
    line(-x,y,x,y,accent,.31+.66*exp(-(((y+46*cos(t*1.76))/6)**2)),1);
    line(-x,y,-x+3+r()*3,y,accent,.85,1.4);line(x,y,x-3-r()*3,y,accent,.85,1.4);
    const d=38*Math.sqrt(1-(j/25)**2);
    line(-d,y,d,y,grey,.6,.75);
   }
   ring(0,0,22,22,accent,.95,1.4);star(0,0);star(0,-71);
  }else{
   for(let side of [-1,1]){
    for(let n=0;n<9;n++)ring(side*(35+n*.7),0,49-n*1.6,49-n*2, n%4?accent:grey,.58,.64);
    star(side*37,0);star(side*35+49*cos(t*1.65),49*sin(t*1.65));
   }
   ring(0,0,69,69,grey,.34);line(-37,0,37,0,accent,.8,1.3);
   star(37*sin(t*1.65),0);
  }
  g.globalCompositeOperation='source-over';g.globalAlpha=1;
  for(let n=0;n<24;n++){
   const y=88+(r()-.5)*95,x=195+r()*65;
   const h=r()*1.8,w=62+r()*105;
   g.drawImage(c,x*s,y*s,w*s,h*s,x-286+(r()-.5)*48,y-88,w,h);
  }
  for(let n=0;n<38;n++){
   const y=(r()-.5)*40,x=-146+r()*187;
   line(x,y,x+r()*115,y,n%5?accent:grey,r()*.9,.2+r()*.65);
  }
  };
  c.paintSignal(4200);
 }
 const products=['audio','video','link'];
 window.drawProductSignal=(target,id)=>{
  const index=products.indexOf(id);
  if(index>=0)draw(target,index);
 };
 for(const id of products){
  const cover=document.querySelector('#plugins .'+id+' .cover');
  if(cover)window.drawProductSignal(cover,id);
 }
})();
(()=>{
 const {sin,cos,PI,exp}=Math;
 window.lightInstrument=(target,id)=>{
  const c=document.createElement('canvas'),g=c.getContext('2d');
  c.width=1152;c.height=768;c.className='instrument';c.setAttribute('aria-hidden','true');
  target.append(c);
  const color=getComputedStyle(target).getPropertyValue('--sc-'+id).trim();
  g.scale(.75,.75);g.translate(768,0);g.globalCompositeOperation='lighter';
  function glow(x,y,w,h,a){
   g.save();g.translate(x,y);g.scale(w,h);
   const light=g.createRadialGradient(0,0,0,0,0,1);
   light.addColorStop(0,color);light.addColorStop(.32,color+'75');light.addColorStop(1,color+'00');
   g.globalAlpha=a;g.fillStyle=light;g.fillRect(-1,-1,2,2);g.restore();
  }
  c.paintSignal=ms=>{
   const t=ms*.001;
   g.clearRect(-768,0,1536,1024);g.strokeStyle=color;
   if(id==='audio'){
    const p=sin(t*1.14);
    glow(270*p,388,220,110,.25);
    for(let n=0;n<9;n++){
     g.beginPath();
     for(let x=-534;x<=534;x+=3){
      const env=exp(-((x/248)**2))*(.62+.25*sin(t*2+n*.18));
      const y=388+env*(215*sin(x*.023-t*1.8+n*.23)+39*sin(x*.044+t));
      g.lineTo(x,y);
     }
     g.globalAlpha=.54;g.lineWidth=1.8;g.stroke();
    }
   }else if(id==='video'){
    const scan=358-187*cos(t*1.76);
    for(let j=-24;j<=24;j++){
     const y=358+j*8,w=206-j*j*.046;
     g.globalAlpha=.87*exp(-(((y-scan)/21)**2));
     g.lineWidth=3;g.beginPath();g.moveTo(-w,y);g.lineTo(w,y);g.stroke();
    }
    glow(0,scan,232,46,.55);glow(0,358,125,125,.22+.2*cos(t*3.52));
   }else{
    for(const side of [-1,1]){
     const a=t*1.65;
     for(let n=0;n<12;n++){
      g.beginPath();g.arc(side*151,374,193,a-n*.055-.06,a-n*.055);
      g.globalAlpha=(12-n)/16;g.lineWidth=4;g.stroke();
     }
     glow(side*151+193*cos(a),374+193*sin(a),53,53,.9);
    }
    glow(151*sin(t*1.65),374,86,16,.95);
   }
  };
  c.paintSignal(4200);
 };
 document.querySelectorAll('[data-instrument]').forEach(el=>window.lightInstrument(el,el.dataset.instrument));
})();
