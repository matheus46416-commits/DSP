import fs from 'node:fs';
import d from './assets/model-data.js';
import skins from './assets/skins-data.js';
import {pose} from './poses.mjs';
const out=process.argv[2];
for(const [skin,images] of Object.entries(skins)){
 const blocks=[], views=[], accessors=[]; let bytes=0;
 function view(buf,target){const i=views.length;views.push({buffer:0,byteOffset:bytes,byteLength:buf.length,...(target?{target}:{})});const pad=Buffer.alloc((4-buf.length%4)%4); blocks.push(buf,pad);bytes+=buf.length+pad.length;return i;}
 function acc(data,array,type,count,min,max,target){const a=new array(data);const idx=accessors.length;accessors.push({bufferView:view(Buffer.from(a.buffer),target),componentType:array===Float32Array?5126:5123,count,type,...(min?{min,max}:{})});return idx;}
 const n=d.position.length/3;
 const pos=acc(d.position,Float32Array,'VEC3',n,[0,1,2].map(i=>Math.min(...d.position.filter((_,j)=>j%3===i))),[0,1,2].map(i=>Math.max(...d.position.filter((_,j)=>j%3===i))),34962);
 const normal=acc(d.normal,Float32Array,'VEC3',n,null,null,34962);
 const uv=acc(d.uv,Float32Array,'VEC2',n,null,null,34962);
 const joint=acc(d.skinIndex,Uint16Array,'VEC4',n,null,null,34962);
 const weights=acc(d.skinWeight,Float32Array,'VEC4',n,null,null,34962);
 const index=[d.index.slice(0,d.bodyCount),d.index.slice(d.bodyCount)].map(a=>acc(a,Uint16Array,'SCALAR',a.length,null,null,34963));
 const inverse=acc(d.bones.flatMap(({pos:[x,y,z]})=>[1,0,0,0,0,1,0,0,0,0,1,0,-x,-y,-z,1]),Float32Array,'MAT4',d.bones.length);
 const ids=Object.fromEntries(d.bones.map(({name},i)=>[name,i+1]));
 const nodes=[{name:'Crash',mesh:0,skin:0},...d.bones.map(b=>{const p=d.bones.find(x=>x.name===b.parent)?.pos??[0,0,0];return {name:b.name,translation:b.pos.map((v,i)=>v-p[i]),children:d.bones.filter(x=>x.parent===b.name).map(x=>ids[x.name])};})];
 for (const node of nodes) if (!node.children?.length) delete node.children;
 const imageData=[images.body,images.fur??images.body];
 const img=imageData.map(url=>({bufferView:view(Buffer.from(url.split(',')[1],'base64')),mimeType:url.slice(5,url.indexOf(';'))}));
 const j={asset:{version:'2.0',generator:'DSP Crash port'},scene:0,scenes:[{nodes:[0,1]}],nodes,skins:[{joints:d.bones.map(x=>ids[x.name]),inverseBindMatrices:inverse,skeleton:1}],meshes:[{primitives:index.map((indices,material)=>({attributes:{POSITION:pos,NORMAL:normal,TEXCOORD_0:uv,JOINTS_0:joint,WEIGHTS_0:weights},indices,material}))}],images:img,textures:img.map((_,source)=>({source})),materials:img.map((_,index)=>({doubleSided:true,pbrMetallicRoughness:{baseColorTexture:{index},metallicFactor:0,roughnessFactor:1}})),accessors,bufferViews:views,buffers:[{byteLength:bytes}]};
 let js=Buffer.from(JSON.stringify(j));js=Buffer.concat([js,Buffer.alloc((4-js.length%4)%4,32)]);
 const head=Buffer.alloc(20);head.write('glTF');head.writeUInt32LE(2,4);head.writeUInt32LE(28+js.length+bytes,8);head.writeUInt32LE(js.length,12);head.write('JSON',16);
 const bin=Buffer.alloc(8);bin.writeUInt32LE(bytes,0);bin.write('BIN\0',4);
 fs.writeFileSync(out+'/models/Crash/'+skin+'.glb',Buffer.concat([head,js,bin,...blocks]));
}
const clips={importedMaterials:true,continuousIdle:true};
const defs={idle:[2,'idle'],walk:[1.6,'gait'],run:[1.6,'gait'],sit:[9,'sit'],sleep:[35,'sleep'],wave:[2.6,'wave'],spin:[2.3,'spin'],attack:[1.2,'spin'],jump:[.95,'jump'],stretch:[1.4,'stretch'],hurt:[.65,'dizzy'],victory:[2.4,'wave'],fall:[1.6,'fall'],held:[1.6,'held'],land:[.55,'land']};
function quat([x,y,z]){const [a,b,c]=[x,y,z].map(t=>Math.cos(t/2)),[u,v,w]=[x,y,z].map(t=>Math.sin(t/2));return [a*b*c-u*v*w,u*b*c+a*v*w,a*v*c-u*b*w,a*b*w+u*v*c];}
for(const [clip,[duration,state]] of Object.entries(defs)){
 const count=Math.round(duration*24);
 const frames=Array.from({length:count+1},(_,i)=>{const t=i*duration/count;
  const key=clip==='spin'&&t>.78?'dizzy':state;
  const o=clip==='run'?{ph:t*2*Math.PI*3/1.6,amp:.85,armAmp:.9,lean:.3,fore:.9}:{ph:t*2*Math.PI*2/1.6,u:t/duration,swing:Math.sin(t*8)*.3,vy:0};
  const p=pose(key,t,o);
  if(key==='spin')p.b.root[1]+=Math.min(1,t/(clip==='attack'?1.2:.78))*Math.PI*6;
  const bones=Object.fromEntries(Object.entries(p.b).map(([k,v])=>[k,{p:[0,k==='root'?p.bob:0,0],q:quat(v),s:[1,1,1]}]));
  return {t,bones};
 });
 clips[clip]={duration,frames};
}
fs.writeFileSync(out+'/animations/crash.json',JSON.stringify(clips));
