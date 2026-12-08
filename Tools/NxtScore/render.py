"""Sunday on the Avenue. Original score and menu sounds for The Simpsons NXT.

Run with Python 3.10+, NumPy and SciPy. Every instrument, transient, room tap
and note is made here. No SoundFonts, sampled recordings or network access.
"""
from pathlib import Path
import argparse
import math
import wave
import numpy as np
from scipy import signal, ndimage

RATE = 32000
BAR = 1.5                  # 160 bpm in four
PULSE = BAR / 12           # swung eighths at 0 and 2 on a triplet grid
TAU = 2 * math.pi


def hz(n):
    return 440. * 2**((n-69.) / 12.)


def band(y, cutoff, mode='lowpass', order=2):
    return signal.sosfilt(signal.butter(order, cutoff, fs=RATE, btype=mode, output='sos'), y)


def attack(t, ms):
    return np.sin(np.clip(t * (math.pi/2) / (.001*ms), 0., math.pi/2)) ** 2


def room(x, rng, loop):
    """Two different stereo early reflections followed by a diffuse dark tail."""
    t = np.arange(int(.81*RATE))/RATE
    out = []
    for channel in (0, 1):
        noise = band(rng.standard_normal(len(t)), [240, 6200], 'bandpass')
        diffuse = noise * (t>.027) * np.exp(-8*t)
        ir = diffuse * .13 / np.linalg.norm(diffuse)
        for d,g in ((.013,.104),(.022,.074),(.034,-.049),(.052,.062),(.096,.046),(.128,-.036)):
            ir[int((d+rng.uniform(-.0014,.0014))*RATE)] += g
        y = signal.fftconvolve(.74*x[channel]+.26*x[1-channel],ir)
        if loop:
            y[:len(y)-x.shape[1]] += y[x.shape[1]:]
        out.append(y[:x.shape[1]])
    return np.array(out)


class Stage:
    def __init__(self, duration, seed, loop=False):
        self.loop = loop
        self.length = int(RATE*duration)
        self.mix = np.zeros((2,self.length))
        self.fx = np.zeros_like(self.mix)
        self.rng = np.random.default_rng(seed)

    def play(self, pos, part, note=60, duration=.15, vol=1., pan=0., bend=0.):
        rng = self.rng
        f = hz(note + rng.normal(0.,.018))
        gate = max(.035, duration)
        tail = .18
        if part in ('bell','wood','chime'): tail = .65
        if part in ('ride','splash'): tail = .75
        t = np.arange(int((gate+tail)*RATE))/RATE
        noise = rng.standard_normal(len(t))
        high = band(noise, [1850, 11300], 'bandpass')
        gain = .2
        send = .8
        if part in ('bass','pluck','chop'):
            # A soft finger transient and stretched string partials.
            low = part=='bass'
            decay = (4.2 if low else 11.4) if part!='chop' else 16.
            phi = TAU*f*(t+.00019*(1-np.exp(-110*t)))
            y = np.zeros_like(t)
            for k in range(1, min(19, int(13500/f))):
                boost = 1.3 if low and k in (2,3) else 1.
                partial = np.sin(phi*k*(1+.00012*(k*k-1)) + .06*k)
                y += boost * partial * np.exp(-decay*(1+.16*k)*t) * np.sin(.84*k)/k**1.07
            y += .045*band(noise, [440,4400], 'bandpass')*np.exp(-t*135)
            y *= attack(t,1.2) * np.exp(-np.maximum(0,t-gate)*33)
            gain = {'bass':.55,'pluck':.37,'chop':.22}[part]
            send = .28 if low else 1.
        elif part in ('bell','wood','chime'):
            # Free metal rods and a short, dry rosewood xylophone.
            partials = {'bell':[(1,1,5.1),(2.01,.09,8),(2.755,.34,10),(5.412,.14,20),(8.93,.077,31)],
                        'wood':[(1,1,12),(3.96,.32,48),(9.34,.11,81),(12.6,.05,100)],
                        'chime':[(1,1,7),(2,.23,13),(3,.094,28),(4.88,.23,24),(6.24,.12,38)]}[part]
            y = np.zeros_like(t)
            for k,a,r in partials:
                if f*k < 14000:
                    y += a*np.sin(TAU*f*k*t) * np.exp(-r*t)
            y += .08*high*np.exp(-t*180)
            y *= attack(t,.7)*np.exp(-np.maximum(0,t-gate)*3)
            gain = .20 if part=='wood' else .14
            send = 1.4
        elif part in ('reed','horn','bone','flute'):
            # Pitch settles just above the target then vibrato grows into held notes.
            depth = .041 if part=='flute' else .066
            vib = np.sin(TAU*rng.uniform(4.65,5.94)*t + rng.uniform(-1.,1.))
            glide = bend*np.exp(-t*(21. if part=='bone' else 40.))
            drift = .09*np.exp(-t*24)+depth*vib*attack(t,170)
            phi = TAU*f/RATE*np.cumsum(2**((drift+glide)/12))
            on = {'bone':26,'reed':14,'horn':18,'flute':29}[part]
            base = attack(t,on) * np.exp(-np.maximum(0,t-gate)*(33 if part=='bone' else 49))
            base *= (.75+.25*np.exp(-t*11))*(1+.035*vib)
            y = np.zeros_like(t)
            for k in range(1,min(25,int(13900/f))):
                if part=='reed':
                    a = (1 if k%2 else .14)*k**(-1.1) * (1+.90*math.exp(-((f*k-1360)/600)**2))
                elif part=='flute':
                    a = k**(-2.7)
                else:
                    center = 890 if part=='bone' else 1530
                    a = (1+1.45*math.exp(-((f*k-center)/(.52*center))**2))*k**(-1.09)
                tone = np.cos(k*phi+.7*np.sin(k*1.6))
                # Short-lived bright tongue, then softer sustained tone.
                y += a*tone*(.65+.35*np.exp(-t*k*1.5))*base**(1+.064*k)
            y += (.075 if part=='flute' else .023)*band(noise,[950,5100],'bandpass')*base
            y += .045*high*np.exp(-t*88)*attack(t,2)
            gain = {'reed':.234,'horn':.166,'bone':.217,'flute':.18}[part]
            send = 1.05
        elif part=='kick':
            y = np.sin(TAU*(51*t+.91*(1-np.exp(-t*123))))*np.exp(-t*19)
            y += .28*band(noise,2800)*np.exp(-t*143)
            gain,send=.54,.14
        elif part=='snare':
            y = (.45*np.sin(TAU*(171*t+.14*(1-np.exp(-t*107))))+.23*np.sin(TAU*331*t))*np.exp(-30*t)
            y += .75*band(noise,[1350,8800],'bandpass')*np.exp(-22*t)
            y += .18*high*np.exp(-t*112)
            gain=.242
        elif part in ('hat','ride','splash'):
            r={'hat':41.,'ride':14.,'splash':7.2}[part]
            metallic = sum(np.sin(TAU*k*t) for k in (3197,4231,5347,6263,7515,10051,11777))
            y = (.16*metallic+band(noise,[6200,14100],'bandpass'))*np.exp(-r*t)
            y += .29*high*np.exp(-132*t)
            gain,send=.125,.7
        elif part=='tom':
            y = np.sin(TAU*f*(t+.0013*(1-np.exp(-66*t))))*np.exp(-t*16)
            y += .55*band(noise,3000)*np.exp(-t*47)
            gain=.266
        elif part=='rim':
            y = sum(np.sin(TAU*k*t) for k in (577,953,1371,2362))*np.exp(-t*70)
            y += .52*band(noise,7000)*np.exp(-t*108)
            gain=.113
        elif part=='blip':
            y = np.sin(TAU*(f*t+f*bend*.018*(1-np.exp(-t/.018))))*np.exp(-t*32.)
            y += .24*np.sin(TAU*f*2*t)*np.exp(-72*t)
            gain=.28
        else:
            raise ValueError(part)
        y *= gain*vol*attack(t,.65)*attack(t[-1]-t,13.)
        start = round(pos*RATE)
        if self.loop:
            start %= self.length
        assert start>=0
        left = min(len(y),self.length-start)
        pan = (pan+1)*math.pi/4
        yy = y[None,:]*np.array([[math.cos(pan)],[math.sin(pan)]])
        for bus,level in ((self.mix,1.),(self.fx,send)):
            bus[:,start:start+left] += yy[:,:left]*level
            if self.loop and left<len(y):
                bus[:,:len(y)-left] += yy[:,left:]*level

    def write(self, path, target):
        x = self.mix + room(self.fx,self.rng,self.loop)
        # Circular pre-roll on filters keeps the loop boundary phase coherent.
        for ch in range(2):
            feed = np.r_[x[ch,-RATE//10:],x[ch]] if self.loop else x[ch]
            feed = band(feed,34,'highpass')
            x[ch] = band(feed,12700) [-self.length:]
        # Mild linked compression and soft tape saturation.
        env = np.sqrt(np.maximum(0,ndimage.uniform_filter1d(np.mean(x*x,axis=0),
                     int(RATE*.110),mode='wrap' if self.loop else 'constant')))
        x *= np.maximum(env/.107,1.)**(-.45)
        x *= target / np.sqrt(np.mean(x*x))
        x = np.tanh(x*1.09)*.85
        # Make the exact ending sample compatible with non-looping voice decoders.
        n = int(RATE*(.0017 if self.loop else .032))
        fade = np.sin(np.linspace(0.,math.pi/2,n))**2
        x[:,-n:] *= fade[::-1]
        if self.loop: x[:,:n] *= fade
        x[:,0] = x[:,-1] = 0.
        pcm = np.rint(x.T*32767).astype('<i2')
        with wave.open(str(path),'wb') as out:
            out.setparams((2,2,RATE,0,'NONE','not compressed'))
            out.writeframes(pcm.tobytes())
        print(f'{path.name}  {self.length/RATE:.3f}s  {path.stat().st_size} bytes   '
              f'peak {20*np.log10(np.abs(x).max()):.2f} dBFS   RMS {10*np.log10(np.mean(x*x)):.2f} dBFS')

# Chord roots (bass register) and close voicings (one octave above the walking line).
VOICINGS = {
    'Bb':(34,[50,53,55,60]),'BbD':(38,[53,55,58,62]),'Bb7':(34,[50,53,56,60]),
    'G7':(31,[47,53,57,62]),'Cm':(36,[51,55,58,62]),'F7':(29,[51,55,57,60]),
    'D7':(38,[54,57,60,64]),'Gm':(31,[53,58,62,65]),'C7':(36,[52,55,58,62]),
    'Dm':(38,[53,57,60,64]),'Fm':(29,[51,56,60,63]),'Eb':(39,[51,55,58,60]),
    'Ed':(40,[52,55,58,61]),'F#d':(30,[51,54,57,60]),'Ab':(32,[51,55,60,63]),
}
# The first pair in each row is the harmony for beats 1–2 and 3–4. Then come
# the walking line and the written lead, in triplet-grid pulse/pitch/duration.
CHART = [
('Bb','Bb',[34,38,41,42], '0:77:2 2:74:1 3:70:2 5:69:1 6:70:2 9:74:1 11:77:1'),
('G7','G7',[43,38,35,35], '0:79:4 5:77:1 6:74:2 9:71:1 11:74:1'),
('Cm','Cm',[36,39,43,42], '0:75:2 2:74:1 3:72:2 6:79:1 8:77:1 9:75:2'),
('F7','F7',[41,39,36,33], '0:72:3 5:69:1 6:65:3 9:69:1 11:72:1'),
('Bb','D7',[34,36,38,42], '0:74:2 3:70:2 5:69:1 6:69:2 8:72:1 9:78:2'),
('Gm','C7',[43,41,36,40], '0:79:3 5:77:1 6:76:2 8:74:1 9:72:2'),
('Cm','F7',[36,43,41,33], '0:75:2 3:72:1 5:67:1 6:69:2 8:72:1 9:77:2'),
('Bb','F7',[34,38,41,33], '0:70:4 8:65:1 9:69:1 11:72:1'),
('Bb','Bb',[34,41,38,32], '0:77:2 2:74:1 3:70:2 5:69:1 6:70:2 9:74:1 11:77:1'),
('G7','G7',[31,35,38,35], '0:79:4 5:77:1 6:74:2 8:71:1 9:67:2'),
('Cm','Cm',[36,43,39,36], '0:63:1 2:67:1 3:72:1 5:74:1 6:75:3 9:79:2'),
('F7','F7',[41,36,33,37], '0:81:2 3:79:2 5:77:1 6:75:3 9:72:1 11:69:1'),
('Dm','G7',[38,33,31,35], '0:65:2 2:69:1 3:74:2 6:77:2 8:74:1 9:71:2'),
('Cm','F7',[36,39,41,33], '0:72:3 5:70:1 6:69:2 8:72:1 9:75:2'),
('Bb','Bb',[34,41,43,42], '0:74:2 3:70:2 6:65:1 8:67:1 9:70:3'),
('Fm','Bb7',[41,36,34,38], '2:72:1 3:68:2 5:65:1 6:62:2 8:65:1 9:68:2'),
('Eb','Eb',[39,43,46,39], '0:67:5 6:70:3 9:75:2'),
('Ed','Ed',[40,43,46,40], '0:76:4 5:73:1 6:70:2 8:67:1 9:64:2'),
('BbD','G7',[38,41,43,35], '0:65:2 2:67:1 3:70:3 6:71:2 9:74:2'),
('Cm','F7',[36,39,41,37], '0:75:4 5:72:1 6:69:2 8:67:1 9:65:2'),
('D7','D7',[38,42,45,42], '0:66:3 3:69:2 5:72:1 6:74:3 9:78:2'),
('Gm','Gm',[43,38,34,35], '0:79:5 6:77:1 8:74:1 9:70:2'),
('C7','C7',[36,40,43,46], '0:67:2 2:70:1 3:72:2 5:74:1 6:76:1 8:77:1 9:79:2'),
('F7','F7',[41,36,33,29], '0:81:2 3:77:2 6:72:1 8:69:1 9:65:1 11:69:1'),
('Bb','Bb',[34,38,41,42], '0:77:2 2:74:1 3:70:2 5:69:1 6:70:2 9:74:1 11:77:1'),
('G7','G7',[43,38,35,35], '0:79:4 5:77:1 6:74:2 9:71:1 11:74:1'),
('Cm','Cm',[36,39,43,42], '0:75:2 2:74:1 3:72:2 6:79:1 8:77:1 9:75:2'),
('F7','F7',[41,39,36,33], '0:72:3 5:69:1 6:65:3 9:69:1 11:72:1'),
('Bb','D7',[34,41,38,42], '0:74:2 2:77:1 3:82:2 5:81:1 6:78:2 8:74:1 9:72:2'),
('Gm','C7',[43,38,36,40], '0:70:3 3:67:2 5:65:1 6:64:2 8:67:1 9:70:2'),
('Cm','F7',[36,39,41,33], '0:72:2 2:75:1 3:79:2 5:75:1 6:77:2 8:72:1 9:69:2'),
('Bb','F7',[34,41,29,33], '0:70:5 8:60:1 9:63:1 10:65:1 11:69:1'),
]


def theme(folder):
    stage = Stage(len(CHART)*BAR, 205304, True)
    rng = stage.rng
    for i,(first,second,line,melody) in enumerate(CHART):
        def place(p, part, pitch, length, level, side=0., bend=0.):
            stage.play(i*BAR+p*PULSE+rng.uniform(-.004,.004),part,pitch,PULSE*length,
                       level*rng.uniform(.942,1.035),side,bend)

        # A call-and-response reed/bell combo, with a restrained middle eight.
        middle = 16<=i<24
        for item in melody.split():
            p,n,d=map(int,item.split(':'))
            amp = 1.03 if p%3==0 else .79
            if middle and i < 22:
                place(p,'flute',n+12,d*.89,amp*.81,.13,-.18)
                place(p,'reed',n,d*.93,amp*.72,-.11)
                if p in (0,6): place(p,'bell',n+12,d,amp*.46,.35)
            elif (8<=i<14 or i>=24) and i not in (10,29):
                place(p,'horn',n,d*.80,amp,-.13,-.71 if p in (0,6) else -.17)
                place(p,'reed',n-12,d*.89,amp*.60,.18)
                if p in (0,6) or i==31: place(p,'chime',n+12,d,amp*.45,.33)
            else:
                place(p,'reed',n,d*.84,amp,-.07,-.16)
                place(p,'wood',n+12,d,amp*.49,.24)
                if p==0: place(p,'bell',n+12,d,amp*.49,-.33)

        # Walking bass, sustained in the bridge and broken up for stop time.
        for j,pitch in enumerate(line):
            if i in (7,15,31) and j==3: continue
            if middle and i<20 and j%2: continue
            place(j*3,'bass',pitch,4.6 if middle and i<20 else 2.35,
                  1.02 if j in (0,2) else .86,-.025)
            if j in (0,2) and not middle:
                place(j*3,'pluck',pitch+12,1.45,.52,-.45)

        # Strings on the offbeats with a different syncopation in each phrase.
        times = ((3,9),(2,6,9),(3,8,11),(3,9))[i%4]
        if middle: times=(0,5,9)
        if i in (7,15,23,31): times=(0,3,6)
        for p in times:
            notes=VOICINGS[first if p<6 else second][1]
            for j,n in enumerate(notes):
                place(p+.023*j,'pluck' if middle else 'chop',n+12 if j<2 else n,
                      1.3,.33 if middle else .52,-.5+.32*j)

        # Short ensemble answers and tailgating low brass. Keep space for the lead.
        if i in (1,5,9,13,17,21,25,29):
            root,chord=VOICINGS[first]
            place(.08,'bone',root+12,2.4,.65,-.36,-1.8)
            place(3,'bone',chord[1],1.1,.58,-.32,.83)
        if i in (3,7,11,15,19,23,27,31):
            for p in (0,3,6):
                root,chord=VOICINGS[first if p<6 else second]
                for j,n in enumerate((chord[0],chord[2],chord[3])):
                    place(p,'bone' if j==0 else 'horn',n,1.32,.49 if j==0 else .37,
                          -.52+.5*j,-.87 if p==0 else -.3)
        if i in (0,4,8,12,20,24,28):
            place(0,'splash',60,2,.68,.45)

        # Kit, clacks and three distinct fills into the new sections.
        for p in (0,3,6,9):
            if i%8==7 and p>=6: continue
            place(p,'ride' if i>=8 else 'hat',60,1.2,.68 if p%6 else .52,.38)
            if p%6:
                place(p,'rim' if middle or i<8 else 'snare',60,1.2,
                      .6 if middle else .78,-.14)
                place(p+2,'hat',60,.7,.44,.44)
            else:
                place(p,'kick',60,1.1,.69 if p==0 else .52)
        if i%8==3:
            for p in (8,10,11):
                place(p,'snare',60,.75,.44 if p!=11 else .68,-.20)
        if i%8==7:
            for j,p in enumerate((6,7,8,9,11)):
                place(p,'snare' if j<2 else 'tom',57-4*j,1,.61+.036*j,.3-.165*j)
            place(9,'kick',60,1,.54)
    stage.write(folder/'NXT_Menu.wav',.134)


def menu(folder):
    # Two small, related tonal clicks are more suitable for repeated use than speech.
    switch=Stage(.196,44)
    switch.play(0.,'blip',78,.058,.91,-.07,-.22)
    switch.play(.031,'wood',82,.047,.46,.11)
    switch.write(folder/'NXT_Switch.wav',.080)
    confirm=Stage(.485,45)
    for j,n in enumerate((70,74,77)):
        confirm.play(j*.049,'wood',n,.112,.81,-.16+j*.16)
    confirm.play(.101,'chime',89,.161,.68,.04)
    confirm.write(folder/'NXT_Confirm.wav',.089)
    welcome=Stage(1.68,46)
    for j,n in enumerate((65,70,69,74,77,82)):
        t=(0.,.12,.193,.30,.39,.565)[j]
        welcome.play(t,'wood',n,.097,.84,-.25+j*.10)
        welcome.play(t+.002,'bell',n+12,.16,.52,.25-j*.10)
    for j,n in enumerate((46,53,58,62,67)):
        welcome.play(.558+.007*j,'pluck',n,.30,.70,-.5+j*.24)
    welcome.play(.56,'splash',60,.26,.54,.47)
    welcome.play(.565,'bass',34,.35,.6)
    welcome.write(folder/'NXT_Welcome.wav',.078)


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('output',type=Path,nargs='?',default=Path(__file__).resolve().parents[2]/'AudioSource')
    folder=args.parse_args().output
    folder.mkdir(parents=True,exist_ok=True)
    theme(folder)
    menu(folder)
