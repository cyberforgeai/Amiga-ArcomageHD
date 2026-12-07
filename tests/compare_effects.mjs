import fs from 'node:fs';
import vm from 'node:vm';
let src=fs.readFileSync('upstream/src/data/cards.ts','utf8').replace(/^import .*$/gm,'').replace('const cards: DataCardsType','const cards').replace('export default cards','globalThis.cards = cards');
const fields=['tower','wall','bricks','gems','recruits','brickProd','gemProd','recruitProd'];
const ctx={set:(p,k,n)=>{p[k]=Math.max(k.endsWith('Prod')?1:0,n)},change:(p,k,n)=>ctx.set(p,k,p[k]+n),damage:(p,n)=>{let d=p.wall-n;ctx.change(p,'wall',-n);if(d<0)ctx.change(p,'tower',d)}};
vm.createContext(ctx);vm.runInContext(src,ctx);
let expected=[];let values=[0,1,2,5,10,20,49,99];
for(let id=0;id<102;id++)for(let s=0;s<64;s++) {
 let p={},o={};fields.forEach((f,j)=>{p[f]=values[(s+j)%8];o[f]=values[(Math.floor(s/8)+j*3)%8]});
 ctx.cards[id].effect(p,o);expected.push([...fields.map(f=>p[f]),...fields.map(f=>o[f])].join(' '));
}
const actualPath=process.argv[2]||'build/effects.txt';
let actual=fs.readFileSync(actualPath,'utf8').trim().split(/\r?\n/);
if(expected.length!==actual.length)throw Error('Incorrect vector count');
expected.forEach((x,i)=>{if(x!==actual[i].trim())throw Error(`Card ${Math.floor(i/64)}, case ${i%64}: ${x} != ${actual[i]}`)});
console.log(`PASS: ${expected.length} effect vectors match all 102 original TypeScript cards`);
