from common import *
from gen import spec
SOL=W
def load(f): return {q['path']:q for q in json.load(open(SOL+f))['queries']}
def label_of(res, labels, pot, call):
  k=KIND[res['act']]
  if k=='fold': return 'f'
  if k=='check': return 'x'
  if k=='call': return 'c'
  if res['act']=='全下': return 'a' if 'a' in labels else max((l for l in labels if l[0] in 'br'), key=lambda l:int(l[1:]))
  if call>0:  # raise to amt
    cands=[l for l in labels if l[0]=='r' or l=='a']
    tgt=res['amt']/call  # multiple of the bet faced
    return min(cands, key=lambda l: abs((int(l[1:])/10 if l[0]=='r' else 99)-tgt))
  cands=[l for l in labels if l[0]=='b' or l=='a']
  frac=res['amt']/pot
  return min(cands, key=lambda l: abs((int(l[1:])/100 if l[0]=='b' else 9)-frac))
def node_queries(q, prev_lines, cur_line, stack0):
  # q: solver query at an action node; player 0 = BB (seat 2), 1 = BTN (seat 0)
  p=q['player']; me=2 if p==0 else 0; o=1-p
  call=q['add'][o]-q['add'][p]; stack=stack0-q['add'][p]
  hs=[h for h in q['hands'][p] if h[2]>1e-4]
  qs=[dict(kind='post',me=me,hole=[h[0],h[1]],board=q['board'],lines=prev_lines+[cur_line],pot=q['pot'],call=call,stack=stack) for h in hs]
  return qs, hs, call
def score(q, hs, res, call):
  L=q['labels']; rows=[]
  for h,r in zip(hs,res):
    lab=label_of(r,L,q['pot'],call); a=L.index(lab); ev=h[4]; best=max(ev)
    rows.append(dict(hand=name(h[0])+name(h[1]),w=h[2],eng=lab,eq=r['eq'],strat=h[3],ev=ev,loss=best-ev[a],freq=h[3][a],best=L[ev.index(best)]))
  W=sum(x['w'] for x in rows)
  out=dict(labels=L,pot=q['pot'],n=len(rows),
    loss_bb=sum(x['w']*x['loss'] for x in rows)/W/2,
    loss_pct=sum(x['w']*x['loss'] for x in rows)/W/q['pot']*100,
    agree=sum(x['w']*x['freq'] for x in rows)/W*100,
    eng_mix={l:round(sum(x['w'] for x in rows if x['eng']==l)/W*100,1) for l in L},
    sol_mix={l:round(sum(x['w']*x['strat'][i] for x in rows)/W*100,1) for i,l in enumerate(L)},
    worst=sorted(rows,key=lambda x:-x['loss']*x['w'])[:12])
  return out
def next_ranges(qc, card):
  # ranges at a chance node, restricted to hands not blocked by the new card
  rs=[]
  for p in (0,1):
    rs.append({(h[0],h[1]):h[2] for h in qc['hands'][p] if h[2]>1e-5 and card not in (h[0],h[1])})
  return rs
