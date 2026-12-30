10 rem vc1541 direct access test - real c64, lpt cable
20 print chr$(147);"vc1541 direct access test":print
30 print "highlight a prg file in vc1541, in a d64"
40 print "or in a directory, then press a key":print
50 get a$:if a$="" then 50
60 dv=8:open 15,dv,15:gosub 2000
100 print "1 read sector 18/0"
110 f=0:open 2,dv,2,"#":print#15,"u1:2 0 18 0"
120 gosub 3000:b=a:gosub 3000:print "  bytes:";b;a;"(must be 18 1)"
130 if b<>18 or a<>1 then f=1
140 gosub 2000:if e then f=1:print "  channel:";e;e$
150 gosub 4000
200 print "2 same sector again"
210 f=0:print#15,"u1:2 0 18 0":gosub 3000
220 print "  byte:";a;"(must be 18)":if a<>18 then f=1
230 gosub 4000
300 print "3 wrong commands"
310 f=0:c$="u1:16 0 18 0":x=70:gosub 3100
320 c$="u1:2 0":x=30:gosub 3100
330 c$="u1:2 0 99 0":x=66:gosub 3100
340 gosub 4000
400 print "4 command with 1250 characters"
410 f=0:l$="":for i=1 to 250:l$=l$+"x":next
420 print#15,l$;l$;l$;l$;l$:gosub 2000
430 print "  error:";e;"(must be 32)":if e<>32 then f=1
440 gosub 4000
500 print "5 open and close 20 times"
510 f=0:close 2:for i=1 to 20:open 2,dv,2,"#":close 2:next
520 open 2,dv,2,"#":print#15,"u1:2 0 18 0":gosub 3000
530 print "  byte:";a;"(must be 18)":if a<>18 then f=1
540 gosub 2000:if e then f=1:print "  channel:";e;e$
550 gosub 4000
600 print "6 normal file, channel still open"
610 f=0:open 3,dv,2,"*":get#3,a$:a=asc(a$+chr$(0))
620 print "  first byte:";a;"(must not be 18)":if a=18 then f=1
625 for i=1 to 2000:next:rem wait, vc1541 closes the file here
630 gosub 2000:if e then f=1:print "  channel:";e;e$
640 gosub 4000:close 3:close 2:close 15
700 print:print "ok:";ok;"  failed:";no
710 end
2000 rem read error channel
2010 input#15,e,e$,t,s:return
3000 rem read one byte
3010 get#2,a$:a=asc(a$+chr$(0)):return
3100 rem send a wrong command and check the error
3110 print#15,c$:gosub 2000
3120 print "  ";c$;":";e;"(must be";x;")":if e<>x then f=1
3130 return
4000 if f then no=no+1:print "  *** failed":return
4010 ok=ok+1:print "  ok":return
