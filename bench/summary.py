import json,glob,sys,os
B=os.path.dirname(os.path.abspath(__file__))+'/work/'
NODE={'-':'先行动','x':'对手过牌后','x b33':'面对1/3池','x b66':'面对2/3池'}
def load(tag):
  d={}
  for f in glob.glob(B+'post_%s_*.json'%tag): d.update(json.load(open(f)))
  return d
tags=sys.argv[1:]; D={t:load(t) for t in tags}
boards=sorted(set.intersection(*[set(D[t]) for t in tags]))
print('牌面:',boards)
for st in ['flop','turn','river']:
  for n in NODE:
    vals=['%s %.2fbb/%.0f%%'%(t,sum(D[t][b][st][n]['loss_bb'] for b in boards)/len(boards),sum(D[t][b][st][n]['agree'] for b in boards)/len(boards)) for t in tags]
    print('%-5s %-8s'%(st,NODE[n]),'  '.join(vals))
for t in tags:
  tot=[D[t][b][st][n]['loss_bb'] for b in boards for st in ['flop','turn','river'] for n in NODE]
  print(t,'全部节点平均少赚 %.3f bb'%(sum(tot)/len(tot)))
