// ---- round 2 scenario tests T1-T9 (appended after harness_s.js helpers; BENCH_MODE 't') ----
const NEW = typeof bluffShare === 'function';
const Hh = s => cards(s.replace(/(..)(..)/, '$1 $2'));
const pick = a => ({ act: a.act, amt: a.amt, eq: +a.eq.toFixed(1), need: a.need == null ? null : +a.need.toFixed(1), why: a.why.filter(w => /诈唬|防守|范围/.test(w)) });
const T1 = (t, hole) => { table(['normal', 'normal', t, 'normal', 'normal', 'normal'].map((x, i) => i === 0 ? t : 'normal'), 2); return hand(hole, ['f', 'f', 'f', 5, 'f', 5], [['Ks 7h 2d', [0, 4, 4]], ['4c', [0, 0]], ['9s', [0, { a: 19, sh: true }]]]); };
const T4 = () => { table(['normal', 'normal', 'normal', 'normal', 'normal', 'fun', 'normal', 'normal'], 4); return hand(cards('Ad Kd'), ['f', 28.5, 28.5, 'f', 'f', 'f', 'f', 'f'], [['3s 6h 9s', [0, 15, 15]], ['Ks', [0, 45, 45]], ['As', [0, 100]]]); };
const T7 = hole => { table(['normal', 'normal', 'normal', 'normal', 'normal', 'normal'].map((x, i) => i === 0 ? 'unk' : x), 2); return hand(hole, ['f', 'f', 'f', 5, 'f', 5], [['Ks 7h 2d', [0, 4, 4]], ['4c', [0, 0]], ['9s', [0, 19 / 3]]]); };
async function runT(P) {
  const r = {};
  T1('unk', Hh(P.T1)); r.T1 = pick(await advise1(31)); r.T1.range = rangeFor(0).steps.at(-1);
  T1('tight', Hh(P.T1)); r.T2 = pick(await advise1(32)); r.T2.range = rangeFor(0).steps.at(-1);
  if (NEW) { T1('unk', Hh(P.T1)); Object.assign(sdOf(T()).allin, { n: 3, b: 0 }); r.T3 = pick(await advise1(33)); r.T3.share = bluffShare(0, 'allin', 1); }
  T4(); r.T4 = pick(await advise1(34)); r.T4.range = rangeFor(5).steps.at(-1);
  if (NEW) {
    T4(); addSD(5, 'big', 0); r.T5 = pick(await advise1(35)); r.T5.share = bluffShare(5, 'big', 100 / 180);
    T4(); addSD(5, 'big', 1); r.T6 = pick(await advise1(36)); r.T6.share = bluffShare(5, 'big', 100 / 180);
  }
  T7(Hh(P.T7)); r.T7 = pick(await advise1(37)); r.T7.why = (await advise1(37)).why;
  SC.flop3_last('normal', Hh(P.T8)); r['T8 main'] = pick(await advise1(38));
  SC.flop3_last('normal', Hh(P.T8)); const hl = await helper(39, 'catch'); r['T8 helper'] = { act: hl.act, why: hl.why.filter(w => /胜率/.test(w)) };
  if (NEW) {
    T4(); const before = JSON.stringify([T().sd, T().seats[5].sd]);
    addSD(5, 'allin', 1); addSD(3, 'small', 0); const mid = JSON.stringify([T().sd, T().seats[5].sd]);
    unrecordSD(L.sdrec); r.T9 = { before, mid, after: JSON.stringify([T().sd, T().seats[5].sd]) };
    // E: the toggle and the stack both mark an all-in through replay
    table(['normal', 'normal', 'normal', 'normal', 'normal', { t: 'normal', st: 60 }], 0);
    const st0 = round(preRound(200), [5, 'f', 5, 'f', 'f', 'f']), mk = () => postRound(st0);
    const e1 = replay({ mk, a0: 0, a1: 30, s1: true }, 2), e2 = replay({ mk, a0: 0, a1: 55 }, 2), e3 = replay({ mk, a0: 0, a1: 55, s1: false }, 2), e4 = replay({ mk, a0: 0, a1: 20 }, 2);
    r.E = { toggle: e1.shove, stack: e2.shove, off: e3.shove ?? [], small: e4.shove ?? [], log: e2.log };
  }
  return r;
}
(async () => { writeFile(BENCH_OUT, JSON.stringify(await runT(JSON.parse(readFile(BENCH_IN))), null, 1)); })();
