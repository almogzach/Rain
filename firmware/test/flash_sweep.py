#!/usr/bin/env python3
# Rain — how robust is an update WAV (beta 6)? From the eurorack root:
#   python3 rain/test/flash_sweep.py build/rain/rain.wav build/rain/rain_final.bin
# Plays the WAV through a model of the input (level, the codec's full-scale
# clip, 20 Hz AC coupling, 18 kHz low-pass, -70 dBFS noise, 50 Hz hum) into
# the real bootloader decoder (demod_verify, 2 s sector erase stalls), from
# +12 to -50 dBFS. Beta 6: OK from about -30 to +12 dBFS; beta 7: OK from
# -30 to +6, +9 failed: above 0 dBFS the codec clips and decoding is down to
# luck (the level meter's red light). Lossy copies (AAC 128k, e.g.
# Bluetooth) fail, MP3 192k+ and 44.1 kHz playback pass.
import sys, wave, subprocess, numpy as np
from scipy.signal import butter, lfilter, resample_poly
DV='build/poly4_test/demod_verify'
def load(p):
    w=wave.open(p); sr=w.getframerate(); d=np.frombuffer(w.readframes(w.getnframes()),dtype=np.int16).astype(np.float64)/32768
    return d, sr
def save(p, x, sr=48000):
    y=np.clip(np.round(x*32768),-32768,32767).astype(np.int16)
    w=wave.open(p,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(sr); w.writeframes(y.tobytes()); w.close()
def chain(x, gain_db, noise_db=-70, hum_db=-50, hp=20.0, lp=18000.0, drift_ppm=0, seed=1):
    sr=48000
    y=x*10**(gain_db/20)
    if drift_ppm:
        # playback clock off by drift_ppm: resample by (1+ppm)
        up=1000000+drift_ppm; y=resample_poly(y, up//100, 10000) if False else np.interp(np.arange(0,len(y),1+drift_ppm*1e-6), np.arange(len(y)), y)
    b,a=butter(1,hp/(sr/2),'high'); y=lfilter(b,a,y)
    b,a=butter(2,lp/(sr/2),'low'); y=lfilter(b,a,y)
    rng=np.random.default_rng(seed)
    y=y+rng.normal(0,10**(noise_db/20),len(y))+10**(hum_db/20)*np.sin(2*np.pi*50*np.arange(len(y))/sr)
    return np.clip(y,-1,1)   # the codec's full scale
def ok(wav, binf, erase=2.0, **kw):
    x,sr=load(wav); assert sr==48000
    save('/tmp/rain_flash_sweep.wav', chain(x, **kw))
    r=subprocess.run([DV,'/tmp/rain_flash_sweep.wav',binf,'1.0',str(erase)],capture_output=True,text=True)
    return r.returncode==0, r.stdout.strip().split('\n')[-1]
if __name__=='__main__':
    wav,binf=sys.argv[1],sys.argv[2]
    for g in [12,9,6,3,0,-3,-6,-12,-20,-30,-40,-50]:
        res,line=ok(wav,binf,gain_db=g)
        print('level %+3d dBFS: %s   %s'%(g,'OK  ' if res else 'FAIL',line[:70]))
