S.cfg = { sb: 1, bb: 2, stack: 200, bonus: false }; S.stats = { h: 0, v: 0, p: 0 };
S.table = { seats: Array.from({ length: 6 }, () => ({ t: 'normal' })), btn: 0, me: 2 };
(async () => {
  // BTN (seat 0) opens to 5, SB folds, BB (you, seat 2) calls; everyone else folds first
  let st = preRound(200);
  const acts = { 3: 'f', 4: 'f', 5: 'f', 0: 5, 1: 'f', 2: 5 };
  for (let s; (s = rsNext(st)) != null;) rsApply(st, s, acts[s]);
  L = { hole: [44, 41], board: [43, 21, 2], board2: null, street: 1, hist: [st], log: [] };  // KQ-ish on Kc 7h 2d
  let f = postRound(st);
  rsApply(f, rsNext(f), 0);        // you check
  rsApply(f, rsNext(f), 4);        // BTN bets 4
  L.rs = f;
  const pot = potOf(f), call = f.max - myIn(f);
  const a = await postflop({ opps: 1, pot, call, stack: f.cap - myIn(f) });
  print(JSON.stringify({ act: a.act, amt: a.amt, eq: a.eq }));
  for (const w of a.why) print('- ' + w);
  // the first decision of the flop: you act first against the preflop raiser
  let g = postRound(st); L.rs = g;
  const b = await postflop({ opps: 1, pot: potOf(g), call: 0, stack: g.cap });
  print(JSON.stringify({ act: b.act })); print('- ' + b.why.at(-1));
})();
