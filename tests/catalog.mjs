import assert from 'node:assert/strict';
import {readFileSync as read} from 'node:fs';
import {pathToFileURL} from 'node:url';
import {resolve} from 'node:path';
const sdk=resolve(process.env.OPEN_FIELD||'vendor/open-field');
const C=await import(pathToFileURL(resolve(sdk,'builder/catalog.mjs')));
const base=JSON.parse(read(resolve(sdk,'catalog/packs/base.json')));
const entry=JSON.parse(read('docs/dice.json'));
// The installer can accept longer lines than the catalog review permits.
for(const {items} of JSON.parse(read('changes.json')).changes){
  assert(items.length>=1 && items.length<=8);
  for(const item of items) assert(item.trim() && [...item].length<=160,item);
}
const data=read('dice.pack');
const facts=C.checkFollowed(entry,data,base.offers_level);
assert.equal(facts.version,21);
assert.equal(facts.level,10);
const picked=await C.checkPickedFile(data,entry.firmware,base.offers_level);
const get=async url=>{
  const path=decodeURI(new URL(url).pathname.split('/main/').pop());
  assert.match(path,/^(?:pictures\/[\w-]+\.png|manual\.md|changes\.json|dice\.pack)$/);
  const file=read(path);
  if(process.argv.includes('--live')) {
    const resp=await fetch(url);
    assert.equal(resp.status,200);
    assert(file.equals(Buffer.from(await resp.arrayBuffer())),path);
  }
  return new Response(file);
};
const manual=await C.downloadManual(entry,get);
// Keep the display preference out of the playing instructions.
const viewNote = card => JSON.stringify(card).includes("Classic view");
assert(viewNote(manual.cards.at(-1)));
assert(!manual.cards.slice(0,-1).some(viewNote));

assert.equal(manual.pictures.length,8);
for(const pic of manual.pictures)await C.downloadManualPicture(entry,pic,get);
assert.equal(manual.cards.length,10);
assert.equal(manual.cards.at(-1).title,'Where to find each page');
assert(JSON.stringify(manual).includes('Shared Steps'));
assert(manual.cards.some(card=>card.title==='Watch the three parts'));
await C.downloadPicture(entry,get);
const resolved=await C.resolveFollowed({packs:[base,entry]},entry.firmware,get);
assert.deepEqual(resolved.problems,[]);
const pack=resolved.data.packs.find(p=>p.id===entry.id);
assert.equal(pack.stage,'beta');
assert.equal(pack.version,21);
assert.equal(pack.sha256,picked.sha256);
assert.equal(pack.notes[0].version,21);
console.log('Dice',pack.version,pack.sha256,manual.cards.length,'cards',manual.pictures.length,'screens. Beta, icon, notes and manual passed.');
