'use strict';
const byId=id=>document.getElementById(id);
const scope=byId('scope'),ctx=scope.getContext('2d');
const [tool,source,loose,empty,icon]=document.querySelectorAll('#scan .media img');
const [loop,finish,pickup]=[...document.querySelectorAll('audio')].map(a=>a.cloneNode());
const layer=document.createElement('canvas'),fx=layer.getContext('2d');
layer.width=1280; layer.height=720;
let progress=0,held=false,known=false,taken=false,large=false,flash=0,last=0,identified=0;
function play(a){a.currentTime=0;a.play().catch(()=>{});}
function stop(){held=false;loop.pause();}
function pulse(){flash=.24;identified=0;}
function switchView(big){
 stop();large=big;progress=0;flash=0;
 if(known&&!(large&&taken))pulse();
 byId('large').setAttribute('aria-pressed',big);
 byId('small').setAttribute('aria-pressed',!big);
 byId('known').disabled=!known||(large&&taken);
 byId('take').disabled=taken;
}
function begin(){
 if(held||known||(large&&taken))return;
 held=true;play(loop);
}
scope.onpointerdown=e=>{if(e.button===0){scope.setPointerCapture(e.pointerId);begin();}};
scope.onpointerup=scope.onpointercancel=scope.onlostpointercapture=stop;
scope.onkeydown=e=>{if(e.code==='Space'){e.preventDefault();if(!e.repeat)begin();}};
scope.onkeyup=scope.onblur=window.onblur=stop;
byId('small').onclick=()=>switchView(false);
byId('large').onclick=()=>switchView(true);
byId('reset').onclick=()=>{known=taken=false;switchView(false);};
byId('known').onclick=pulse;
byId('take').onclick=()=>{taken=true;switchView(true);play(pickup);};
switchView(false);
function advance(dt){
 identified=Math.max(0,identified-dt);
 flash=Math.max(0,flash-dt);
 if(!known){
  progress=Math.max(0,Math.min(1,progress+dt*(held?(large?.25:.5):-1.15)));
  if(progress===1){known=true;stop();flash=.48;identified=2;progress=0;play(finish);byId('known').disabled=false;}
 }
}
function textLine(message,x,y,size,color='#d5fcff'){
 ctx.font='bold '+size+'px Arial, sans-serif';ctx.textAlign='center';ctx.fillStyle=color;ctx.fillText(message,x,y);
}
function front(big,p){
 const scale=(big?464:396)/840,top=(big?360:322)-350*scale;
 return top+scale*(big?214+325*p:123+451*p);
}
const masks=new Map();
function beam(rock,bounds,y){
 if(!masks.has(rock)){
  fx.clearRect(0,0,1280,720);fx.drawImage(rock,...bounds);
  masks.set(rock,fx.getImageData(400,0,480,720).data);
 }
 const mask=masks.get(rock),edge=Math.floor(y);
 // Integrate opacity along the contact row. Widen the sampling kernel
 // toward the handle so split contacts merge gradually in the water.
 const sum=new Float32Array(481);
 for(let x=0;x<480;x++)sum[x+1]=sum[x]+mask[4*(edge*480+x)+3]/255;
 for(let j=edge+1;j<568;j++){
  const t=(j-edge)/(568-edge),r=2+Math.round(65*Math.sqrt(t));
  const left=400+740*t,width=480*(1-t);
  const g=ctx.createLinearGradient(left,0,left+width,0);
  for(let k=0;k<=480;k+=6){
   const cover=(sum[Math.min(480,k+r)]-sum[Math.max(0,k-r)])/(2*r);
   const feather=Math.sin(Math.PI*k/480)**1.3;
   g.addColorStop(k/480,'rgba(90,246,255,'+cover*feather*(.38+.56*t)+')');
  }
  ctx.fillStyle=g;ctx.fillRect(left,j,width,1);
 }
}
function draw(t){
 const depleted=large&&taken,rock=large?(taken?empty:source):loose;
 const bg=ctx.createRadialGradient(630,335,10,630,335,710);
 bg.addColorStop(0,'#26505a');bg.addColorStop(1,'#020d16');
 ctx.fillStyle=bg;ctx.fillRect(0,0,1280,720);
 ctx.fillStyle='#ccffff48';
 for(let i=0;i<160;i++)ctx.fillRect((i*183.9+t*.004)%1280,(i*i*83.3)%720,1+i%2,1+i%2);
 const y=front(large,progress);
 const w=large?464:396,h=w*rock.naturalHeight/rock.naturalWidth;
 const bounds=[640-w/2,(large?360:322)-h/2,w,h];
 ctx.drawImage(rock,...bounds);
 if(held)beam(rock,bounds,y);
 if(progress>0||flash){
  fx.clearRect(0,0,1280,720);
  fx.drawImage(rock,...bounds);
  fx.globalCompositeOperation='source-in';
  fx.fillStyle=flash?'rgba(90,244,255,'+flash*1.85+')':'#60f4ff46';
  fx.fillRect(0,0,1280,flash?720:y);
  fx.globalCompositeOperation='source-atop';
  fx.fillStyle='#94ffff91';
  for(let i=0;i<720;i+=6)fx.fillRect(0,i,1280,1);
  fx.globalCompositeOperation='source-over';
  if(held){
   const glow=fx.createLinearGradient(0,y-11,0,y+11);
   for(const [p,c] of [[0,'#60f4ff00'],[.4,'#60f4ff99'],[.5,'#efffff'],[.6,'#60f4ff99'],[1,'#60f4ff00']])glow.addColorStop(p,c);
   fx.fillStyle=glow;fx.fillRect(410,y-11,460,22);
   fx.globalCompositeOperation='destination-in';fx.drawImage(rock,...bounds);
   fx.globalCompositeOperation='source-over';
  }
  ctx.save();ctx.globalCompositeOperation='lighter';ctx.drawImage(layer,0,0);ctx.restore();
 }
 ctx.drawImage(tool,836,405,620,349);
 ctx.strokeStyle='#dfffff';ctx.lineWidth=2;ctx.beginPath();ctx.arc(640,360,7,0,Math.PI*2);ctx.stroke();
 ctx.fillStyle='#041317e8';ctx.fillRect(465,512,350,90);
 const status=depleted?'DEPLETED':known?(identified?'SCAN COMPLETE':'ALREADY DISCOVERED'):held?'SCANNING':'HOLD LMB TO SCAN';
 textLine(status,640,543,21,'#60f4ff');
 if(known&&!depleted){
  ctx.drawImage(icon,516,550,42,42);textLine('COPPER ORE',662,582,28);
 }else if(!depleted){
  ctx.fillStyle='#35555e';ctx.fillRect(498,568,284,6);ctx.fillStyle='#60f4ff';ctx.fillRect(498,568,284*progress,6);
 }else textLine('SAMPLE RECOVERED',640,578,20);
 textLine(large?'ICE SEAM':taken?'IN PACK':'LOOSE SAMPLE',153,58,19);
 ctx.drawImage(byId('scanFooter'),0,640,1280,80);
}
function frame(t){advance(Math.min(.08,(t-last)*.001));last=t;draw(t);requestAnimationFrame(frame);}
Promise.all([tool,source,loose,empty,icon,byId('scanFooter')].map(img=>img.decode())).then(()=>requestAnimationFrame(frame));
