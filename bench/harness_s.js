// ---- scenario tests for round 1 (runs inside the page's block scope) ----
// BENCH_MODE: 'search' finds hands that meet each scenario's condition, 'run' records the advice for fixed hands
const SEED = a => () => { a |= 0; a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
const seed = n => { Math.random = SEED(n); };
const C = s => RK.indexOf(s[0]) * 4 + 'shdc'.indexOf(s[1]);
const cards = s => s.split(' ').map(C);
const nameOf = cb => cb.map(c => RK[rankOf(c)] + 'shdc'[suitOf(c)]).join('');
S.cfg = { sb: 1, bb: 2, stack: 200, bonus: false }; S.stats = { h: 0, v: 0, p: 0 };
function table(types, me) { S.table = { seats: types.map(t => typeof t === 'string' ? { t } : t), btn: 0, me }; }
// play a round: answers are given in the order the round asks for them
// an answer {a, sh} carries the all-in toggle
function round(st, answers) { for (const a of answers) typeof a === 'object' ? rsApply(st, rsNext(st), a.a, a.sh) : rsApply(st, rsNext(st), a); return st; }
// a hand: preflop answers, then each street's board cards and answers; the last street stops when it is your turn
function hand(hole, pre, streets) {
  const st0 = round(preRound(200), pre), hist = [st0];
  let prev = st0, bd = [];
  streets.forEach(([cs, ans]) => { bd = bd.concat(cards(cs)); const st = round(postRound(prev), ans); hist.push(st); prev = st; });
  L = { hole, board: bd, board2: null, street: streets.length, hist: hist.slice(0, -1), log: [], rs: prev };
  return prev;
}
const ctxOf = st => ({ opps: st.live.length - 1, pot: potOf(st), call: Math.min(st.max - myIn(st), st.cap - myIn(st)), stack: st.cap - myIn(st) });
async function advise1(n) { seed(n); const a = await postflop(ctxOf(L.rs)); return { act: a.act, amt: a.amt, eq: +a.eq.toFixed(1), need: a.need == null ? null : +a.need.toFixed(1), why: a.why }; }
async function helper(n, mode = 'bluff') { seed(n); await bluffHelp(mode); const a = L.log.at(-1); return { act: a.act, amt: a.amt, why: a.why, extra: a.extra }; }
// scenario setups; hole cards are filled in later
const SC = {
  // river heads-up: BTN opens, you call in the big blind, flop check-bet-call, turn checks through, river check and BTN bets 2/3 pot
  river_call: (t, hole) => { table(['normal', 'normal', 'normal', 'normal', 'normal', 'normal'].map((x, i) => i === 0 ? t : x), 2); return hand(hole, ['f', 'f', 'f', 5, 'f', 5], [['Ks 7h 2d', [0, 4, 4]], ['4c', [0, 0]], ['9s', [0, 38 / 3]]]); },
  // river heads-up: you open on the button, the big blind calls your flop and turn bets, then checks the river
  river_bluff_call: (t, hole) => { table(['normal', 'normal', t, 'normal', 'normal', 'normal'], 0); return hand(hole, ['f', 'f', 'f', 5, 'f', 5], [['Ks 7h 2d', [0, 4, 4]], ['4c', [0, 38 / 3, 38 / 3]], ['9s', [0]]]); },
  // the same with the big blind checking every street
  river_bluff_passive: (t, hole) => { table(['normal', 'normal', t, 'normal', 'normal', 'normal'], 0); return hand(hole, ['f', 'f', 'f', 5, 'f', 5], [['Ks 7h 2d', [0, 0]], ['4c', [0, 0]], ['9s', [0]]]); },
  // three-way flop: LJ opens, you call in the HJ, CO calls; LJ bets 2/3 pot and the CO has not acted yet
  flop3_mid: (t, hole) => { table(['normal', 'normal', 'normal', t, 'normal', 'normal'], 4); return hand(hole, [5, 5, 5, 'f', 'f', 'f'], [['Ks 7h 2d', [12]]]); },
  // three-way flop: LJ opens, HJ calls, you call in the CO; LJ bets 2/3 pot and HJ calls
  flop3_last: (t, hole) => { table(['normal', 'normal', 'normal', t, 'normal', 'normal'], 5); return hand(hole, [5, 5, 5, 'f', 'f', 'f'], [['Ks 7h 2d', [12, 12]]]); },
  // three-way river checked to you: flop and turn checked through
  river3: (t, hole) => { table(['normal', 'normal', 'normal', 'normal', 'normal', 'normal'], 5); return hand(hole, [5, 5, 5, 'f', 'f', 'f'], [['Ks 7h 2d', [0, 0, 0]], ['4c', [0, 0, 0]], ['9s', [0, 0]]]); },
  // spots for the bluff helper: button, checked to on the flop, turn and river
  help_flop: (t, hole) => { table(['normal', 'normal', 'normal', 'normal', 'normal', 'normal'], 0); return hand(hole, ['f', 'f', 'f', 5, 'f', 5], [['Qs 8h 3d', [0]]]); },
  help_turn: (t, hole) => { table(['normal', 'normal', 'fun', 'normal', 'normal', 'normal'], 0); return hand(hole, ['f', 'f', 'f', 5, 'f', 5], [['Qs 8h 3d', [0, 4, 4]], ['Jh', [0]]]); },
  help_river: (t, hole) => { table(['normal', 'normal', 'tight', 'normal', 'normal', 'normal'], 0); return hand(hole, ['f', 'f', 'f', 5, 'f', 5], [['Qs 8h 3d', [0, 0]], ['Jh', [0, 0]], ['2c', [0]]]); }
};
const out = {};
async function searchAll() {
  const res = {};
  // S1-S3: E below the price for tight and station, and rk at least the tight defence share
  {
    const types = ['tight', 'station', 'normal'], rows = [];
    SC.river_call('normal', [0, 1]);
    const cand = rangeFor(T().me).list, kx = { tight: .55, station: .7, normal: .8 };
    for (const h of cand) {
      const r = { hand: nameOf(h) };
      for (const t of types) {
        const st = SC.river_call(t, h), c = ctxOf(st), opps = st.live.filter(i => i !== T().me), mdf = (c.pot - c.call) / c.pot;
        seed(7); r[t] = { E: await equityX(h, [L.board], opps.map(i => rangeFor(i).list), 6000), need: c.call / (c.pot + c.call) * 100, defend: 1 - mdf * kx[t] };
        r.rk = rankIn(rangeFor(T().me).list, h, [L.board]);
      }
      if (r.rk >= r.tight.defend && r.tight.E < r.tight.need - 3 && r.station.E < r.station.need - 3) rows.push(r);
    }
    res.S1 = rows.slice(0, 8);
  }
  // S4/S5: rk at most .12 in your own range
  for (const [k, f, t] of [['S4', 'river_bluff_call', 'station'], ['S5', 'river_bluff_passive', 'tight']]) {
    SC[f](t, [0, 1]);
    const cand = rangeFor(T().me).list, rows = [];
    for (const h of cand) { SC[f](t, h); const rk = rankIn(rangeFor(T().me).list, h, [L.board]); if (rk <= .12) rows.push({ hand: nameOf(h), rk }); }
    res[k] = rows.slice(0, 8);
  }
  // S7: the old rule would call by minimum defence: E * real below the price, rk at least the defence share
  {
    SC.flop3_last('normal', [0, 1]);
    const cand = rangeFor(T().me).list, rows = [];
    for (const h of cand) {
      const st = SC.flop3_last('normal', h), c = ctxOf(st), opps = st.live.filter(i => i !== T().me);
      seed(7); const E = await equityX(h, [L.board], opps.map(i => rangeFor(i).list), 6000);
      const rk = rankIn(rangeFor(T().me).list, h, [L.board]), air = strength(h, L.board) < S20, real = air ? .7 : .95, need = c.call / (c.pot + c.call) * 100, defend = 1 - (c.pot - c.call) / c.pot * .8;
      if (E * real < need - 3 && rk >= defend && E < 60) rows.push({ hand: nameOf(h), E, rk, need, defend });
    }
    res.S7 = rows.slice(0, 8);
  }
  // S8: E against both ranges in [40, 56], against one player's strongest 60% below 55
  {
    SC.river3('normal', [0, 1]);
    const cand = rangeFor(T().me).list, rows = [];
    for (const h of cand) {
      const st = SC.river3('normal', h), opps = st.live.filter(i => i !== T().me), R = opps.map(i => rangeFor(i).list);
      seed(7); const E = await equityX(h, [L.board], R, 6000);
      if (E < 42 || E > 54) continue;
      const Ec = []; for (const l of R) { seed(7); Ec.push(await equityX(h, [L.board], [narrow(l, [L.board], .6, 0)], 6000)); }
      const rk = rankIn(rangeFor(T().me).list, h, [L.board]);
      if (Math.min(...Ec) < 52 && rk > .15) rows.push({ hand: nameOf(h), E, Ec, rk });
    }
    res.S8 = rows.slice(0, 8);
  }
  return res;
}
async function runAll(P) {
  const r = {}, H = s => cards(s.replace(/(..)(..)/, '$1 $2'));
  for (const t of ['tight', 'station', 'normal']) { SC.river_call(t, H(P.S1)); r['S1-3 ' + t] = await advise1(11); }
  SC.river_bluff_call('station', H(P.S4)); r.S4 = await advise1(12); SC.river_bluff_call('station', H(P.S4)); r['S4 helper'] = await helper(13);
  SC.river_bluff_passive('tight', H(P.S5)); r.S5 = await advise1(14); SC.river_bluff_passive('tight', H(P.S5)); r['S5 helper'] = await helper(15);
  SC.flop3_mid('normal', H(P.S6)); r.S6 = await advise1(16);
  SC.flop3_last('normal', H(P.S7)); r.S7 = await advise1(17);
  SC.river3('normal', H(P.S8)); r.S8 = await advise1(18);
  // S9-S11: profiles from the entering record
  table(['normal', 'normal', 'normal', { t: 'unk', h: 15, v: 6, p: 1 }, { t: 'unk', h: 15, v: 8, p: 1 }, { t: 'unk', h: 30, v: 15, p: 0 }], 0);
  r.S9 = seatType(3); r.S10 = seatType(4); r.S11 = startPct(5, 'call');
  // 5.3: the bluff helper's whole table on flop, turn and river
  SC.help_flop(0, H(P.F)); r['H flop'] = await helper(21);
  SC.help_turn(0, H(P.T)); r['H turn'] = await helper(22);
  SC.help_river(0, H(P.R)); r['H river'] = await helper(23);
  return r;
}
(async () => {
  const res = BENCH_MODE === 'search' ? await searchAll() : await runAll(JSON.parse(readFile(BENCH_IN)));
  writeFile(BENCH_OUT, JSON.stringify(res, null, 1));
})();
