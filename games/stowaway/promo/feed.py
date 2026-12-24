import sys,os,subprocess,time
d,o,pid=sys.argv[1:4]; p=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s','128x128','-r','30','-i','-','-c:v','libx264rgb','-preset','veryfast','-threads','1','-qp','0','-g','60',o],stdin=subprocess.PIPE)
alive=lambda: os.path.exists('/proc/'+pid); i=0; dead=0
while 1:
    f=f'{d}/{i:05d}.ppm'; n=f'{d}/{i+1:05d}.ppm'
    if os.path.exists(n) or (dead and os.path.exists(f)):
        b=open(f,'rb').read(); os.remove(f); i+=1
        if len(b)>=49152: p.stdin.write(b[-49152:])
    elif dead: break
    elif not alive(): dead=1
    else: time.sleep(.02)
p.stdin.close(); p.wait(); print(o,i,'frames',os.path.getsize(o)//1024,'kB')
