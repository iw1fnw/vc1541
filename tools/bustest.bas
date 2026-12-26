10 rem vc1541 iec bus test - real c64, lpt cable
20 poke55,0:poke56,64:clr
30 dv=8:bu=16384:lb=49152
40 print chr$(147);"vc1541 iec bus test":print
50 print "writes test1 and test2 to the current"
60 print "directory of the pc. delete them first!":print
70 input "device number  8{left}{left}{left}";dv
80 open 15,dv,15:poke 144,0
82 n$="test1":gosub 3600:n$="test2":gosub 3600
84 if ex then print:print "delete them on the pc and run again.":close 15:end
100 print:print "1 error channel, get#"
110 gosub 2000:print "  first: ";r$
120 f=0:for i=1 to 5:gosub 2000
130 if r$<>"00, OK,00,00" or er>0 then f=1:print "  bad: ";r$;er
140 next:gosub 4000
200 print "2 error channel, input#"
210 f=0:for i=1 to 5:input#15,a,b$,c,d
220 if a<>0 or b$<>"OK" then f=1:print "  bad:";a;b$;c;d
230 next:gosub 4000
300 print "3 save 8 kbytes (basic rom)"
310 n$="test1":gosub 3000
320 poke 251,0:poke 252,160:t=ti
330 poke 780,251:poke 781,0:poke 782,192:sys 65496
340 f=peek(783) and 1:gosub 3300:gosub 4000:gosub 3400
350 print "  same name again:":n$="test1":gosub 3000
360 poke 251,0:poke 252,160:poke 780,251:poke 781,2:poke 782,160:sys 65496
370 gosub 3400:gosub 2000:print "  channel: ";r$
380 f=left$(r$,2)<>"63":gosub 4000
400 print "4 load and compare, 3 times"
410 f=0:for i=1 to 3:n$="test1":gosub 3000:t=ti
420 poke 780,1:poke 781,0:poke 782,160:sys 65493
430 c=peek(783) and 1:s=peek(144) and 191
435 e=peek(781)+256*peek(782)
440 if c or s or e<>lb then f=1:print "  bad: c";c;"st";s;"end";e
450 gosub 3300:next:gosub 4000
500 print "5 directory"
510 gosub 3500:gosub 4000
600 print "6 atn while the pc is sending"
610 f=0:t=ti:open 2,dv,0,"test1"
620 for i=1 to 10:poke 144,0
630 poke 780,dv:sys 65460:if peek(144) and 128 then f=1:goto 690
640 poke 780,96:sys 65430:for j=0 to 4:sys 65445:a(j)=peek(780):next
650 sys 65451:s=peek(144):if s then f=1:print "  bad: st";s
660 if a(0)<>0 or a(1)<>160 then f=1:print "  bad start";a(0);a(1)
670 for j=2 to 4:if a(j)<>peek(40958+j) then f=1:print "  bad data"
680 next:next
690 poke 144,0:close 2:gosub 3300:gosub 4000:gosub 3400
700 print "7 atn while the pc is receiving"
710 f=0:open 2,dv,1,"test2":poke 144,0
720 poke 780,dv:sys 65457:if peek(144) and 128 then f=1:goto 790
730 poke 780,97:sys 65427:restore
740 for j=1 to 7:read a:poke 780,a:sys 65448:next
750 poke 148,0:sys 65454:s=peek(144):if s then f=1:print "  bad: st";s
760 gosub 3400
770 for j=0 to 9:poke bu+j,0:next:n$="test2":gosub 3000
780 poke 780,0:poke 781,0:poke 782,64:sys 65493
783 e=peek(781)+256*peek(782)-bu:print "  bytes:";e;"(must be 4)"
785 if e<>4 or (peek(783) and 1) then f=1
787 for j=0 to 3:if peek(bu+j)<>65+j then f=1
788 next
789 if e=5 and peek(bu+4)=63 then print "  command byte stored as data!"
790 poke 144,0:close 2:gosub 4000:gosub 3400
800 print "8 file not found"
810 n$="nofile":gosub 3000
820 poke 780,0:poke 781,0:poke 782,64:sys 65493
830 f=1:if (peek(783) and 1) and peek(780)=4 then f=0
840 gosub 4000:poke 144,0:gosub 2000:print "  channel: ";r$
850 f=left$(r$,2)<>"62":gosub 4000
900 print "9 press run/stop while loading,"
910 print "  then type cont":n$="test1":gosub 3000:t=ti
920 poke 780,0:poke 781,0:poke 782,64:sys 65493
930 e=peek(781)+256*peek(782)-bu
940 if peek(783) and 1 then print "  stopped, now the directory:":goto 960
950 print "  not stopped, test skipped":goto 970
960 gosub 3500:gosub 4000
970 close 15:print:print "ok:";ok;"  failed:";no
980 end
1000 data 1,8,65,66,67,68,69
2000 rem read error channel, one talk for each character
2010 r$="":er=0
2020 get#15,a$:s=peek(144):poke 144,0:if s then er=s
2030 if a$=chr$(13) then return
2040 r$=r$+a$:if len(r$)<40 and er=0 then 2020
2050 return
3000 rem file name and parameters for load/save
3010 for k=1 to len(n$):poke 827+k,asc(mid$(n$,k)):next
3020 poke 780,len(n$):poke 781,60:poke 782,3:sys 65469
3030 poke 780,1:poke 781,dv:poke 782,0:sys 65466
3040 poke 144,0:return
3300 print "  time:";int((ti-t)/6)/10;"s":return
3400 rem the pc reads the directory again after a save
3410 w=ti
3420 if ti-w<180 then 3420
3430 poke 144,0:return
3500 rem load directory and check its end
3510 f=0:n$="$":gosub 3000
3520 poke 780,0:poke 781,0:poke 782,64:sys 65493
3530 e=peek(781)+256*peek(782):print "  bytes:";e-bu
3540 if (peek(783) and 1) or (peek(144) and 191) or e<bu+8 then f=1:return
3550 if peek(e-1) or peek(e-2) or peek(e-3) then f=1
3560 return
3600 rem vc1541 does not write a file that exists already
3610 gosub 3000:poke 780,0:poke 781,0:poke 782,64:sys 65493
3620 if (peek(783) and 1)=0 then ex=1:print n$;" exists already"
3630 poke 144,0:return
4000 if f then no=no+1:print "  *** failed":return
4010 ok=ok+1:print "  ok":return
