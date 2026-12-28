import re,sys
t=open(sys.argv[1],encoding='utf-8',errors='replace').read()
b=[int(x,16) if x!='XX' else 0 for x in ' '.join(l.split('_')[0] for l in t.splitlines() if re.match(r'^([0-9a-fX]{2} ){20,}',l)).split()]
if len(b)<512: print('no log',t[-800:]); sys.exit()
bank=b[0x47]; A=b[0x4b:0xc0]; B=b[0x14b:0x1c0]; q=b[0x46]-0x4b; print('push %02x bank %d'%(b[0x46],bank))
s=(A[q:]+B+A[:q]) if bank==0 else (B[q:]+A+B[:q]); i=0
while s[i:i+2]!=[3,14]: i+=1
print('oldest -> newest')
for j in range(i,len(s)-3,4):
    st,ev,h,l=s[j:j+4]; v=h<<8|l
    if ev==6: print(' RESET',{0x80:'POWER KEY HELD',0x81:'VOL-DOWN',0x82:'POWER+VOL-DOWN',0x83:'PMIC WATCHDOG',0x84:'PS_HOLD (SoC/software)',0x85:'SW'}.get(v,hex(v)))
    elif ev==7: print('   type',{1:'warm',4:'shutdown',7:'hard'}.get(l,l))
    elif ev in(9,10,11,12): print('   FAULT',ev,hex(v))
