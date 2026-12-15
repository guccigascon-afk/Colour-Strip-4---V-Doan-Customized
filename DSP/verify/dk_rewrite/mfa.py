exec(open('m.py').read().split('jobs=')[0])
jobs=[('fa',f,l,'dBu') for f in (100,1000,10000) for l in (-20,0,8,12,16,20)]
with ThreadPoolExecutor(2) as ex:
    for s in ex.map(lambda j:static(*j),jobs): print(s,flush=True)
