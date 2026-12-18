const assert = require('node:assert/strict');
const {level,specs,startAt,open,cast,trace,route}=require('./game.js');
const m=level();
assert.equal(m.length,26);
assert(open(m,startAt.x,startAt.y));
assert(!open(m,.5,.5));
for (const [k,x,y] of specs) {
  assert(open(m,x,y,.12), k+' on a wall');
  assert(route(m,startAt.x,startAt.y,x,y), k+' unreachable');
}
assert.equal(specs.filter(s=>s[0]==='fuse').length,3);
assert.equal(specs.filter(s=>s[0]==='monster').length,6);
assert(trace(m,2.5,11.5,9.5,11.5));
assert(!trace(m,2.5,11.5,19.5,5.5));
for(let a=0;a<Math.PI*2;a+=.025){const h=cast(m,startAt.x,startAt.y,Math.cos(a),Math.sin(a));assert(Number.isFinite(h.d)&&h.d>0&&h.d<=35);}
console.log('PASS: walls, 252 ray intersections, line of sight, all objective and pickup routes');
