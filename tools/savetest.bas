10 rem vc1541 - load immediately after save
20 dv=8:poke 144,0
30 for i=0 to 26:read a:poke 900+i,a:next
40 print chr$(147);"load immediately after save":print
50 print "writes zz1 to zz5 (1 kbyte each)":print
60 for n=1 to 5:gosub 300
70 poke 780,1:poke 781,0:poke 782,160:sys 65493
80 if (peek(783) and 1)=0 then print n$;" exists, delete it first":end
90 next:gosub 400
100 for n=1 to 5:gosub 300
110 poke 251,0:poke 252,160:poke 253,0:poke 254,0
120 sys 900
130 c=peek(783) and 1:a=peek(780):s=peek(144) and 191
140 print n$;":  save st";peek(254);
150 if peek(253)=0 then print " save error";a:goto 190
160 if c then print " load error";a:goto 190
170 if s then print " load st";s:goto 190
180 print " ok":ok=ok+1
190 gosub 400:next
200 print:print "ok:";ok;"of 5":end
300 n$="zz"+chr$(48+n)
310 for k=1 to 3:poke 827+k,asc(mid$(n$,k)):next
320 poke 780,3:poke 781,60:poke 782,3:sys 65469
330 poke 780,1:poke 781,dv:poke 782,0:sys 65466
340 poke 144,0:return
400 t=ti
410 if ti-t<120 then 410
420 return
500 data 169,251,162,0,160,164,32,216,255
510 data 176,15,165,144,133,254,169,1,133,253
520 data 162,0,160,160,32,213,255,96
