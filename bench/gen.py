import json, itertools, os
from cards import *
DF=os.path.dirname(os.path.abspath(__file__))+'/dfdata/'
def chart(f, act):
  d=json.load(open(DF+f))['strategy']['upi_ranges'][act]
  return {k:float(v) for k,v in (x.split(':') for x in d.split(','))}
def combos(key):
  hi,lo=R.index(key[0]),R.index(key[1]); out=[]
  for s1 in range(4):
    for s2 in range(4):
      if hi==lo:
        if s2<=s1: continue
      elif (key[2]=='s')!=(s1==s2): continue
      out.append((hi*4+s1, lo*4+s2))
  return out
def weights(ch):
  return {cb:w for k,w in ch.items() for cb in combos(k) if w>0}
BTN=weights(chart('BTN.json','Raise 2.5bb'))
BBC=weights(chart('BTN_2.5bb_BB.json','Call'))
def spec(board, r0, r1, pot, stack, streets, qs, iters=300):
  L=['board %d %s'%(len(board),' '.join(str(c(x)) for x in board)),'pot %g'%pot,'stack %g'%stack,'iters %d'%iters]
  for s,(sz,rz,al,mr) in streets.items(): L.append('street %d %d %s %d %s %d %d'%(s,len(sz),' '.join(map(str,sz)),len(rz),' '.join(map(str,rz)),al,mr))
  for p,r in ((0,r0),(1,r1)):
    L.append('range %d %d'%(p,len(r))); L+=['%d %d %.5f'%(a,b,w) for (a,b),w in r.items()]
  L+=['q '+q for q in qs]
  return '\n'.join(L)+'\n'
