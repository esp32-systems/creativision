#!/bin/bash
# runpsg.sh : assemble psgtest.s, record it in MAME and in the emulator (700 frames), and
# compare each step : the main frequency, the level and the spectral flatness (noise is
# high), every 0.375s ; then the white noise's bits (the same LFSR sequence : near 1.0).
T=$(cd "$(dirname "$0")" && pwd); R=$(cd "$T/../../.." && pwd); W=$R/tools/work/psg
mkdir -p $W && cd $W || exit 1
ca65 $T/psgtest.s -o psgtest.o && ld65 -t none psgtest.o -o $T/psgtest.rom || exit 1
cp $T/psgtest.rom cart.rom
$R/build/crvision -headless -fast -nostartreset -frames 700 -cart cart.rom -sound ours.wav >/dev/null 2>&1
FRAMES=700 SDL_VIDEODRIVER=dummy timeout 300 mame crvision -rompath ../../mrom -cart cart.rom -nothrottle \
    -video none -wavwrite mame.wav -samplerate 44100 -autoboot_script ../../snap.lua -skip_gameinfo -noplugins >/dev/null 2>&1
python3 -I - <<'PY'
import wave,numpy as np
def load(f):
    w=wave.open(f); return np.frombuffer(w.readframes(w.getnframes()),dtype=np.int16).astype(float),w.getframerate()
rows={}
for f in ('mame.wav','ours.wav'):
    a,r=load(f); rows[f]=[]
    for t in np.arange(0.05,11.5,0.375):
        seg=a[int(t*r):int(t*r)+8192]; seg=seg-seg.mean()
        sp=np.abs(np.fft.rfft(seg*np.hanning(len(seg))))
        rows[f].append(((np.argmax(sp[3:])+3)*r/len(seg),np.sqrt((seg**2).mean()),
                        np.exp(np.mean(np.log(sp[5:]+1e-9)))/np.mean(sp[5:]+1e-9)))
print(' time   MAME Hz  level  flat    ours Hz  level  flat')
for i,(m,o) in enumerate(zip(rows['mame.wav'],rows['ours.wav'])):
    print('%5.2f  %7.0f %6.0f %5.2f    %7.0f %6.0f %5.2f'%(0.05+i*0.375,*m,*o))
rate=2000000/512
def bits(f,phase):
    a,r=load(f); seg=a[int(2.65*r):int(3.2*r)]
    seg=seg-np.convolve(seg,np.ones(301)/301,'same')
    sp=r/rate; n=int(len(seg)/sp)-2
    return np.array([1 if seg[int((k+phase)*sp)+1:int((k+phase+1)*sp)-1].mean()>0 else 0 for k in range(n)])
best=(0,0,0)
o=bits('ours.wav',0.0)
for ph in np.arange(0,1,0.1):
    m=bits('mame.wav',ph)
    for sh in range(-20,20):
        a=m[max(0,sh):]; b=o[max(0,-sh):]; L=min(len(a),len(b))-5
        s=(a[:L]==b[:L]).mean(); s=max(s,1-s)
        if s>best[0]: best=(s,sh,L)
print('white noise bits the same : %.3f of %d'%(best[0],best[2]))
PY
