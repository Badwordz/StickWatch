# Verzamelt alle Engelse teksten die vertaald moeten worden, in een vaste volgorde.
import re,os
D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','StickWatch','')
STR=r'"((?:[^"\\]|\\.)*)"'
rd=lambda f:open(D+f,encoding='utf8').read()
def keys():
    K=[]
    def add(x):
        if x and x not in K: K.append(x)
    skip={'WEP','WPA','WPA2','WPA2/3','WPA3','OK'}          # overal hetzelfde
    for f in('ui.cpp','watch.cpp'):
        for m in re.finditer(r'\[2\]\[\w+\]=\{\{(.*?)\}',rd(f)):
            for x in re.findall(STR,m[1]):
                if x not in skip: add(x)
    for m in re.finditer(r'^ \{"[^"]*",'+STR,rd('ui.cpp'),re.M): add(m[1])
    m=re.search(r'ZNAME.*?=\{\{(.*?)\}',rd('fonts2.h')); [add(x) for x in re.findall(STR,m[1])]
    for f in('ui.cpp','watch.cpp','radio.cpp','phone.cpp','weer.cpp'):
        for m in re.finditer(r'\bTR\(\s*'+STR+r'\s*,\s*'+STR+r'\s*\)',rd(f)): add(m[2])
    TEST=('11pm–7am','LOOK','Arm down','round %d of 12','Signal OK!','Nothing back','hold white paper near the LED  %d/%d','Infrared capture','press a remote button')   # testschermen via de kabel en een tijd die overal gelijk is: blijven Engels
    return [k for k in K if k not in TEST]
if __name__=='__main__':
    import sys; sys.stdout.reconfigure(encoding='utf8'); k=keys(); print(len(k)); print('\n'.join(k))
