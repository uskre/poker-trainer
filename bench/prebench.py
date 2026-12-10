from common import *
from gen import chart, combos
DF=B+'dfdata/'
KEYS=[]
for a in range(12,-1,-1):
  for b in range(a,-1,-1):
    KEYS.append(R[a]*2 if a==b else R[a]+R[b]+'o')
    if a!=b: KEYS.append(R[a]+R[b]+'s')
def ncomb(k): return 6 if len(k)==2 else 4 if k[2]=='s' else 12
def charts(f):
  d=json.load(open(DF+f))['strategy']['upi_ranges']; out={}
  for act,s in d.items():
    kind='fold' if act=='Fold' else 'call' if act=='Call' else 'raise'
    for x in s.split(','):
      k,v=x.split(':'); out.setdefault(k,{}).setdefault(kind,0); out[k][kind]+=float(v)
  for k in KEYS:
    o=out.setdefault(k,{}); o['fold']=max(0,1-o.get('raise',0)-o.get('call',0))
  return out
SPOTS=[  # name, chart file, engine context
 ('UTG 开池','UTG.json',dict(me=3,c=dict(posted=0,stack=200,call=2,pot=3,behind=5,before=0,act='limp'))),
 ('HJ 开池','MP.json',dict(me=4,c=dict(posted=0,stack=200,call=2,pot=3,behind=4,before=0,act='limp'))),
 ('CO 开池','CO.json',dict(me=5,c=dict(posted=0,stack=200,call=2,pot=3,behind=3,before=0,act='limp'))),
 ('BTN 开池','BTN.json',dict(me=0,c=dict(posted=0,stack=200,call=2,pot=3,behind=2,before=0,act='limp'))),
 ('SB 开池','SB.json',dict(me=1,c=dict(posted=1,stack=199,call=1,pot=3,behind=1,before=0,act='limp'))),
 ('BB 对 BTN 开池','BTN_2.5bb_BB.json',dict(me=2,c=dict(posted=2,stack=198,call=3,pot=8,behind=0,before=1,act='raise',rpos='late',rtype='normal',rname='BTN'))),
 ('SB 对 BTN 开池','BTN_2.5bb_SB.json',dict(me=1,c=dict(posted=1,stack=199,call=4,pot=8,behind=1,before=1,act='raise',rpos='late',rtype='normal',rname='BTN'))),
 ('BTN 对 CO 开池','CO_2.5bb_BTN.json',dict(me=0,c=dict(posted=0,stack=200,call=5,pot=8,behind=2,before=1,act='raise',rpos='late',rtype='normal',rname='CO'))),
 ('BTN 开池后面对 BB 3bet','BTN_2.5bb_BB_11.0bb_BTN.json',dict(me=0,c=dict(posted=5,stack=195,call=17,pot=28,behind=2,before=1,act='3bet',mine=True,rblind=True))),
]
qs=[]
for name,f,ctx in SPOTS:
  for k in KEYS:
    cb=combos(k)[0]; c=dict(sb=1,bb=2,mine=False); c.update(ctx['c'])
    qs.append(dict(kind='pre',me=ctx['me'],hole=list(cb),c=c))
res=run_engine(qs,'pre'); i=0
rows=[]; detail={}
for name,f,ctx in SPOTS:
  ch=charts(f); agree=0; eng={'raise':0,'call':0,'fold':0}; sol={'raise':0,'call':0,'fold':0}; miss=[]
  for k in KEYS:
    a=KIND[res[i]['act']]; i+=1
    if a=='check': a='fold' if ctx['c']['behind']>0 else 'call'
    n=ncomb(k); fr=ch[k]
    agree+=n*fr.get(a,0); eng[a]+=n
    for x in sol: sol[x]+=n*fr.get(x,0)
    best=max(fr,key=fr.get)
    if fr.get(a,0)<0.25: miss.append((k,a,best,round(fr[best],2)))
  rows.append((name,agree/1326*100,{x:round(eng[x]/13.26,1) for x in eng},{x:round(sol[x]/13.26,1) for x in sol},len(miss)))
  detail[name]=miss
for r in rows: print('%-22s 一致 %.1f%%  引擎 %s  图表 %s  明显偏离 %d 类'%r)
json.dump(dict(rows=rows,detail=detail),open(W+'pre_result.json','w'),ensure_ascii=False)
for n,m in detail.items(): print(n, ' '.join('%s:%s(图表%s %.0f%%)'%(k,a,b,f*100) for k,a,b,f in m[:40]))
