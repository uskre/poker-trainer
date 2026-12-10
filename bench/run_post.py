from post import *
import os
BOARDS={'K72':('Ks 7h 2d','4c','9s'),'986':('9h 8h 6c','2s','Kd'),'QJ4':('Qs Js 4h','Ts','3d'),'A83':('Ac 8d 3h','Kd','2s'),'559':('5s 5d 9c','Jh','2h'),'J85':('Jd 8c 5d','2c','Qs'),'KQ6':('Kh Qh 6h','3c','9s'),'T44':('Ts 4c 4h','Ah','7d')}
FULL={1:([0.33,0.66],[3.0],1,3),2:([0.33,0.66],[3.0],1,3)}
NODES=['-','x','x b33','x b66']
def line_bet(pot0, amt): return {'rz':[0],'vol':[0,2],'bets':{'0':amt,'2':amt},'pot0':pot0,'seen':[2,0,2],'raiser':0,'max':amt}
def cur_line(path, q):
  # actions this street before the node: '-' none, 'x' BB checked, 'x bNN' BTN bet
  a0,a1=q['add']; pot0=q['pot']-a0-a1
  if path=='-': return {'rz':[],'vol':[],'bets':{},'pot0':pot0,'seen':[],'max':0}
  if path=='x': return {'rz':[],'vol':[],'bets':{'2':0},'pot0':pot0,'seen':[2],'max':0}
  return {'rz':[0],'vol':[0],'bets':{'2':0,'0':a1},'pot0':pot0,'seen':[2,0],'raiser':0,'max':a1}
def bench(tag, solf, prev, stack0, board_name, street):
  Q=load(solf); res={}
  allq=[]; meta=[]
  for path in NODES:
    qs,hs,call=node_queries(Q[path],prev,cur_line(path,Q[path]),stack0); allq+=qs; meta.append((path,hs,call,len(qs)))
  r=run_engine(allq,os.environ.get('TAG','x')+'_'+tag); i=0
  for path,hs,call,n in meta:
    res[path]=score(Q[path],hs,r[i:i+n],call); i+=n
    print('%s %s %-6s 少赚 %.2f bb (%.1f%% 底池)  一致 %.0f%%  引擎 %s  解算器 %s'%(board_name,street,path,res[path]['loss_bb'],res[path]['loss_pct'],res[path]['agree'],res[path]['eng_mix'],res[path]['sol_mix']),flush=True)
  return Q,res
def solve(f):
  if os.path.exists(SOL+f.replace('.txt','.json')) and os.path.getsize(SOL+f.replace('.txt','.json'))>0: return
  os.system('cd %s && ./solver %s > %s 2> %s'%(SOL,f,f.replace('.txt','.json'),f.replace('.txt','.err')))
  print(open(SOL+f.replace('.txt','.err')).read().strip().split('\n')[-1],flush=True)
out={}
import sys
os.makedirs(W, exist_ok=True)
if not os.path.exists(W+'solver'): os.system('clang -O3 -march=native -o %ssolver %ssolver.c'%(W,B))
if not os.path.exists(W+'engine.js'): os.system('sh %sbuild.sh'%B)
# flop solve: BTN opens 2.5bb, BB calls (chips with sb 1, bb 2: pot 11, 195 behind); coarse turn and river so it fits in memory
MASTER={0:([0.33,0.66],[3.0],1,3),1:([0.66],[],1,2),2:([0.66],[],0,1)}
for k in sys.argv[1:]:
  fl,tc,rc=BOARDS[k]; board=fl.split()
  if not os.path.exists(W+'m_%s.txt'%k):
    from gen import BBC, BTN
    open(W+'m_%s.txt'%k,'w').write(spec(board,BBC,BTN,11,195,MASTER,['-','x','x b33','x b66','x b33 c','x b66 c'],iters=300))
  solve('m_%s.txt'%k)
  Qm,rf=bench('f'+k,'m_%s.json'%k,[],195,k,'翻牌')
  r0,r1=next_ranges(Qm['x b33 c'],c(tc))
  pot=Qm['x b33 c']['pot']; add=Qm['x b33 c']['add'][0]; st=195-add
  open(SOL+'t_%s.txt'%k,'w').write(spec(board+[tc],r0,r1,pot,st,FULL,NODES+['x b66 c'],iters=600)); solve('t_%s.txt'%k)
  FL=line_bet(11,add)
  Qt,rt=bench('t'+k,'t_%s.json'%k,[FL],st,k,'转牌')
  r0,r1=next_ranges(Qt['x b66 c'],c(rc))
  pot2=Qt['x b66 c']['pot']; st2=st-Qt['x b66 c']['add'][0]
  open(SOL+'r_%s.txt'%k,'w').write(spec(board+[tc,rc],r0,r1,pot2,st2,FULL,NODES,iters=1500)); solve('r_%s.txt'%k)
  TL=line_bet(pot,Qt['x b66 c']['add'][0])
  Qr,rr=bench('r'+k,'r_%s.json'%k,[FL,TL],st2,k,'河牌')
  out[k]={'flop':rf,'turn':rt,'river':rr,'cards':[fl,tc,rc]}
  json.dump(out,open(W+'post_%s_%s.json'%(os.environ.get('TAG','x'),'_'.join(sys.argv[1:])),'w'),ensure_ascii=False)
