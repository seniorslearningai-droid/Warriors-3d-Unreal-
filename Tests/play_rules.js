// Plays level one using GoldpeltRules.h itself: the C++ is converted to JavaScript line by line, then a
// scripted player walks the route. This checks the rules and the layout, not that Unreal can build the project.
const fs=require('fs'),path=require('path'),dir=path.join(__dirname,'../Source/GoldpeltUnreal');
let c=fs.readFileSync(path.join(dir,'GoldpeltRules.h'),'utf8').replace(/\/\/.*$/gm,'').replace(/^#.*$/gm,'');
const parts={};for(const m of c.matchAll(/^struct (\w+)\s*\{([\s\S]*?)\};?$/gm))parts[m[1]]=m[2];
const fields=t=>[...t.matchAll(/(?:^|[;{\s])(?:bool|float|int) ([^;()]+);/g)].flatMap(m=>m[1].split(',').map(v=>{const [n,d]=v.split('=');return[n.trim(),(d||'0').trim().replace(/f$/,'')]}));
let r=c.slice(c.indexOf('struct Rules')).replace(/struct Rules\s*\{/,'').replace(/\}\s*;?\s*\}\s*$/,'');
r=r.replace(/template <typename T> int Size[^\n]*/,'function Size(v){return v.length}')
 .replace(/std::vector<\w+> (\w+);/g,'var $1=[];').replace(/std::(\w+)/g,(m,f)=>'Math.'+({fabs:'abs',fmin:'min',fmax:'max'}[f]||f))
 .replace(/(\d)\.?(\d*)f\b/g,(m,a,b)=>b?a+'.'+b:a)
 .replace(/^\t(?:void|bool|float|int) (\w+)\(([^)]*)\)/gm,(m,n,a)=>'function '+n+'('+a.replace(/\b(?:int|float|bool|\w+&) (?=\w)/g,'')+')')
 .replace(/^\t(?:bool|float|int) (?=[A-Z])/gm,'\tvar ').replace(/([;\s(])(?:bool|float|int) (?=[a-z]\w*\s*=)/g,'$1let ').replace(/\b(?:Solid|Foe|Thorn|Checkpoint|RollingLog)& /g,'let ')
 .replace(/([;]) (?:float|int|bool) (?=[A-Z])/g,'$1 var ');
const names=[...new Set([...r.matchAll(/^\tvar ([^;]+(?:;[^\n]*)?)/gm)].flatMap(m=>m[1].split(/[,;]/).map(v=>v.replace(/\bvar\b/,'').split('=')[0].trim()).filter(n=>/^[A-Z]\w*$/.test(n))))];
const fns=[...r.matchAll(/function (\w+)/g)].map(m=>m[1]);
const G=new Function(r+'\nconst o={'+fns.join(',')+'};'+names.map(n=>`Object.defineProperty(o,'${n}',{get:()=>${n},set:v=>{${n}=v}});`).join('')+'return o')();
const make=(k,v)=>Object.assign(Object.fromEntries(fields(parts[k]).map(([n,d])=>[n,d==='true'?true:d==='false'?false:+d])),v);
// Level data
const L=fs.readFileSync(path.join(dir,'GoldpeltLevelOne.h'),'utf8');
const rows=n=>{const m=L.match(new RegExp(n+'Rows\\[\\] = \\{([\\s\\S]*?)\\};'));return[...m[1].matchAll(/\{([^{}]*)\}/g)].map(x=>x[1].split(',').map(v=>v.trim()).map(v=>v==='true'?true:v==='false'?false:parseFloat(v)))};
for(const [Box,X,Z,HX,HZ,R,Top,H,Climb,ClimbMin,ClimbMax,Bounce,Drop,Move,Reach,Speed] of rows('Solid')){
 if(Z===-158.6)G.GateIn=G.Solids.length;if(Z===-183.6&&X===0)G.GateOut=G.Solids.length;
 G.Solids.push(make('Solid',{Box,X,Z,HX,HZ,R,Top,H,Climb,ClimbMin,ClimbMax,Bounce,Drop,Move,Reach,Speed,HomeX:X,HomeTop:Top,On:true}))}
for(const [Spiky,X,Y,Z,Range] of rows('Foe'))G.Foes.push(make('Foe',{Spiky,X,Y,Z,Range,HomeX:X,HomeZ:Z}));
for(const [n,l] of [['Coin',G.Coins],['Fly',G.Flies],['Feather',G.Feathers]])for(const [X,Y,Z] of rows(n))l.push(make('Pickup',{X,Y,Z}));
for(const [X,Y,Z,R] of rows('Thorn'))G.Thorns.push(make('Thorn',{X,Y,Z,R}));for(const [X,Y,Z] of rows('Checkpoint'))G.Checkpoints.push(make('Checkpoint',{X,Y,Z}));for(let i=0;i<10;i++)G.Logs.push(make('RollingLog',{}));
G.Restart();
// The scripted player
const log=[];let bad=0,ticks=0;const god=!process.argv.includes('--fair');const step=()=>{if(god&&!G.Fight)G.Safe=1;G.Tick();ticks++};
const at=()=>[G.X,G.Y,-G.Z].map(v=>v.toFixed(1)).join(' ');
const go=(name,x,d,o={})=>{let j=false,n=0;for(;n<480;n++){const tx=typeof x==='function'?x():x,dx=tx-G.X,dz=-d-G.Z,l=Math.hypot(dx,dz);if(l<(o.r||.6)&&(G.Ground>=0||o.air))break;
 G.InX=l>.2?dx/Math.max(l,1):0;G.InY=l>.2?-dz/Math.max(l,1):0;G.JumpHeld=!!o.j;if(o.j&&!j&&G.Ground>=0){G.PressJump();j=true}step();if(G.Fade>0){for(let i=0;i<70;i++)step();log.push('FELL '+name);bad++;return}}
 if(n>=480)bad++;log.push(name+(n>=480?' STUCK ':' ok ')+at())};
const wait=f=>{G.InX=G.InY=0;for(let n=0;!f()&&n<600;n++)step()},mv=k=>G.Solids.find(s=>s.Move===k);
go('meadow',-3.5,20);go('bank edge',-1,30.2);go('stone 1',-1,34.6,{j:1});go('stone 2',2,39.2,{j:1});go('stone 3',-1.2,43.8,{j:1});go('fern bank',0,49,{j:1});
go('mushroom run',-5.5,62);go('mushroom',-5.5,64.5,{air:1,r:1});for(let i=0;i<6;i++){G.InX=G.InY=0;step()}go('feather stump',-6,70.5);
go('ivy foot',0,73);go('cliff top',0,78);go('lip side',1,86,{r:.4});go('lip',0,94);go('leaf 1',0,98.6,{j:1});wait(()=>Math.abs(mv(1).X)<.6);go('leaf 2',()=>mv(1).X,104.3,{j:1});wait(()=>mv(1).X<0);
go('drop 1',-1,109.8,{j:1});go('drop 2',2.2,114,{j:1});go('trunk',0,118.8,{j:1});go('trunk end',-5,118.8,{r:.4});go('side leaf',-9.3,118.8,{j:1});go('back',-4.6,118.8,{j:1});go('trunk middle',0,118.8);
wait(()=>mv(2).Top<10.2);go('lift',0,124,{j:1});wait(()=>mv(2).Top>10.9);go('log run',0,129.2,{j:1});go('alcove edge',-4.6,141.5,{r:.4});go('alcove',-9.6,142,{j:1});go('back again',-4.3,141.5,{j:1});go('ledge foot',0,151.8);go('ledge',0,156,{j:1});go('arena',0,163);
let n=0,faints=0;G.Safe=0;const hurtBy=new Set();while(!G.Beaten&&n++<5400){if(G.Fade>0){faints++;for(let i=0;i<70;i++)step();go('arena again',0,163);continue}
 const dx=G.BossX-G.X,dz=G.BossZ-G.Z,l=Math.hypot(dx,dz);G.InX=G.InY=0;const h=G.Hearts;
 if(G.BossState===3){const v=Math.hypot(G.BossVX,G.BossVZ),s=dx*-G.BossVZ+dz*G.BossVX>0?-1:1;G.InX=s*-G.BossVZ/v;G.InY=-s*G.BossVX/v}else if(G.BossState===4){G.InX=dx/l;G.InY=-dz/l;if(l<4)G.PressPounce()}
 step();if(G.Hearts<h)hurtBy.add('boss')}
log.push(`boss beaten ${G.Beaten} in ${(n/60).toFixed(0)}s, fainted ${faints}, hearts ${G.Hearts}`);go('exit',0,186);
G.InX=0;G.InY=1;for(let i=0;i<300&&!G.Won;i++)step();
console.log(log.join('\n'));console.log({won:G.Won,feathers:G.FeatherCount(),coins:G.CoinCount,flies:G.FlyCount,seconds:(ticks/60).toFixed(0),problems:bad});
// Damage: standing still must hurt
G.Restart();G.X=0;G.Z=-57;G.Y=1.1;G.Safe=0;G.InX=G.InY=0;let hurt=false;for(let i=0;i<300;i++){G.Tick();if(G.Hearts<3)hurt=true}
G.Restart();G.X=0;G.Z=-170;G.Y=13.1;G.Safe=0;let boss=false;for(let i=0;i<900;i++){G.Tick();if(G.Hearts<3)boss=true}
G.Restart();G.X=20;G.Safe=0;let fell=0;for(let i=0;i<150;i++){G.Tick();fell=Math.min(fell,G.Hearts-3)}
console.log({thornbackHurts:hurt,bossHurts:boss,fallingCostsHeart:fell===-1});process.exit(G&&bad===0&&hurt&&boss&&fell===-1?0:1);
