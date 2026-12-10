import json, subprocess, sys, os
from cards import *
B=os.path.dirname(os.path.abspath(__file__))+'/'
W=B+'work/'  # solver inputs and outputs, engine runs
JSC='/System/Library/Frameworks/JavaScriptCore.framework/Versions/A/Helpers/jsc'
def run_engine(qs, tag='x'):
  json.dump(qs, open(W+tag+'_in.json','w'))
  open(W+tag+'_cfg.js','w').write('var BENCH_IN="%s", BENCH_OUT="%s";'%(W+tag+'_in.json', W+tag+'_out.json'))
  if os.path.exists(W+tag+'_out.json'): os.remove(W+tag+'_out.json')
  subprocess.run([JSC, W+tag+'_cfg.js', W+os.environ.get('ENG','engine')+'.js'], check=True)
  if not os.path.exists(W+tag+'_out.json'): raise RuntimeError('engine run failed: '+tag)
  return json.load(open(W+tag+'_out.json'))
KIND={'加注':'raise','全下':'raise','下注':'bet','跟注':'call','弃牌':'fold','过牌':'check','赢下盲注':'check'}
