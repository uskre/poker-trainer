R='23456789TJQKA'; S='shdc'
def c(s): return R.index(s[0])*4+S.index(s[1])
def name(x): return R[x>>2]+S[x&3]
