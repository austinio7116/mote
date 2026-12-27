import gdb,sys
N=['s_ntris','s_ntextris','s_nbbs','s_nspheres','s_ntexsph','s_nshadows','s_nrings','s_npoints','s_nlines']; mx=dict.fromkeys(N,0); used=[0]
class B(gdb.Breakpoint):
    def stop(s):
        for n in N: mx[n]=max(mx[n],int(gdb.parse_and_eval('*(int*)&'+n)))
        return False
gdb.execute('set pagination off'); gdb.execute('set breakpoint pending on'); B('mote_scene_raster')
def done(e): sys.stderr.write('PEAK '+str(mx)+'\n')
gdb.events.exited.connect(done); gdb.execute('run')
