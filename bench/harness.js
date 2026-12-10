// ---- benchmark harness (runs inside the page's block scope) ----
const BSPEC = JSON.parse(readFile(BENCH_IN));
S.cfg = { sb: 1, bb: 2, stack: 200, bonus: false };
S.stats = { h: 0, v: 0, p: 0 };
S.table = { seats: Array.from({ length: 6 }, () => ({ t: 'normal' })), btn: 0, me: 2 };
const out = [];
async function runPost(q) {
  // seats: BTN 0, SB 1, BB 2; q.me is 0 (BTN) or 2 (BB)
  S.table.me = q.me; const v = 2 - q.me;
  const pre = { rz: [0], vol: [0, 2], live: [0, 2] };
  L = { hole: q.hole, board: q.board.slice(), board2: null, street: q.board.length - 2, hist: [pre], log: [] };
  const ORD = [1, 2, 3, 4, 5, 0];
  for (let s = 1; s < L.street; s++) L.hist[s] = { ...q.lines[s - 1], live: [0, 2], order: ORD };
  const cur = q.lines[L.street - 1];
  L.rs = { ...cur, live: [0, 2], order: ORD };
  const a = await postflop({ opps: 1, pot: q.pot, call: q.call, stack: q.stack });
  return { act: a.act, amt: a.amt, eq: a.eq };
}
function runPre(q) {
  S.table = { seats: Array.from({ length: 6 }, () => ({ t: q.vtype || 'normal' })), btn: 0, me: q.me };
  S.table.seats[q.me].t = 'normal';
  L = { hole: q.hole };
  const a = preflop(q.c);
  return { act: a.act, amt: a.amt };
}
(async () => {
  for (const q of BSPEC) out.push(q.kind === 'pre' ? runPre(q) : await runPost(q));
  writeFile(BENCH_OUT, JSON.stringify(out));
})();
