"""once only: the game's words from capitals into ordinary writing (src/words.h)"""
import re,sys
P='Amber Coast|Baltic Sea|Bohemia|Czech Hills|Zabargad|Red Sea|Nishapur|Persia|Badakhshan|Afghan Peaks|Kashmir|High Himalaya|Ceylon|Sri Lanka|Mogok|Burma|Hpakan|Jade River|Ise Bay|Japan|Lightning Ridge|Australia|Madagascar|Baobab Road|Katanga|Copper Hills|Griqualand|South Africa|Kimberley|The Big Hole|Minas Gerais|Brazil|Ouro Preto|Artigas|Uruguay|Muzo|Colombia|Queretaro|Mexico|Labrador|Canada|The Amber Coast|I|Gem Road'.split('|')
def conv(t):
    o=t.lower(); o=re.sub(r'(^|[.!?]"? +"?|^")([a-z])',lambda m:m[1]+m[2].upper(),o); o=re.sub(r'(: )([a-z])',lambda m:m[0],o)
    if t and t[0]=='"': o='"'+o[1].upper()+o[2:]
    for p in sorted(P,key=len): o=re.sub(r"\b"+p+r"\b",p,o,flags=re.I) if p!='I' else re.sub(r"\bi\b",'I',o)
    return re.sub(r'\brb\b','RB',re.sub(r'\bhold a\b','hold A',o,flags=re.I).replace('hold A','Hold A') if o.lower().startswith('hold a') else o,flags=re.I)
if __name__=='__main__':
    f=sys.argv[1]; s=open(f).read(); s=re.sub(r'"((?:[^"\\]|\\.)*)"',lambda m:'"'+conv(m[1].replace('\\"','"')).replace('"','\\"')+'"',s); open(f,'w').write(s)
