REM SPDX-FileCopyrightText: 2026 The NewGUI Authors
REM
REM SPDX-License-Identifier: MIT
REM
REM Shows the controls of the Window Manager at fixed places, for desktop.sh.
REM The numbers are OS units, two to a pixel; Menu opens a menu.
ON ERROR SYS "Wimp_ReportError",FNerr,1,"Controls":END
SYS "Wimp_Initialise",310,&4B534154,"Controls" TO ,t%
DIM b% 4096,s% 16384,m% 2048:sp%=s%
w%=FNwindow(100,340,1020,1000,"Controls",&FF000012)
PROCicon(20,-80,150,52,"Button","R5,3",&1700313D)
PROCicon(190,-88,170,68,"Default","R6,3",&1700313D)
PROCicon(380,-80,170,52,"Disabled","R5,3",&1740313D)
PROCicon(570,-80,150,52,"Held","R5,3",&1720313D)
PROCicon(20,-150,150,44,"Off","Soptoff,opton",&17003113)
PROCicon(190,-150,150,44,"On","Soptoff,opton",&17203113)
PROCicon(380,-150,170,44,"Disabled","Soptoff,opton",&17603113)
PROCicon(570,-150,150,44,"Off","Sradiooff,radioon",&17003113)
PROCicon(730,-150,150,44,"On","Sradiooff,radioon",&17203113)
PROCicon(20,-220,200,52,"Field","R7;Ktar;Pptr_write",&0700F135)
PROCicon(240,-220,170,52,"Shaded","R7;Ktar;Pptr_write",&0740F135)
PROCicon(430,-220,170,52,"Display","R2",&1700013D)
PROCicon(608,-218,44,44,"","R5;Sgright,pgright",&1700311B)
PROCicon(670,-220,80,52,"12","R7;Ktar A0-9;Pptr_write",&0700F33D)
PROCicon(762,-210,32,32,"","R5;Sdown,pdown",&1700511B)
PROCicon(794,-210,32,32,"","R5;Sup,pup",&1700511B)
PROCicon(20,-400,300,150,"","R4",&1700013D)
PROCicon(36,-270,100,44,"Group","",&17000139)
PROCicon(340,-400,150,150,"","R1",&1700013D)
PROCicon(510,-400,150,150,"","R2",&1700013D)
PROCicon(680,-400,150,150,"","R3",&1700013D)
PROCicon(20,-470,300,44,"Label","",&17000111)
PROCicon(340,-470,300,44,"Shaded label","",&17400111)
PROCicon(660,-470,150,44,"Selected","",&07200131)
v%=FNwindow(840,80,700,220,"Other",&FF000012)
PROCopen(v%):PROCopen(w%)
REPEAT
SYS "Wimp_Poll",0,b% TO r%
CASE r% OF
WHEN 2:SYS "Wimp_OpenWindow",,b%
WHEN 6:IF b%!12=w% AND b%!8=2 THEN PROCmenu
WHEN 17,18:IF b%!16=0 THEN SYS "Wimp_CloseDown",t%,&4B534154:END
ENDCASE
UNTIL FALSE
END
DEF FNerr:b%!0=ERR:$(b%+4)=REPORT$+" at "+STR$ERL+CHR$0:=b%
DEF FNwindow(x%,y%,dx%,dy%,t$,f%)
b%!0=x%:b%!4=y%:b%!8=x%+dx%:b%!12=y%+dy%:b%!16=0:b%!20=0:b%!24=-1
b%!28=f%
b%?32=7:b%?33=2:b%?34=7:b%?35=1:b%?36=3:b%?37=1:b%?38=12:b%?39=0
b%!40=0:b%!44=-1600:b%!48=1600:b%!52=0
b%!56=&19:b%!60=0:b%!64=1:b%!68=0
$(b%+72)=t$:b%!84=0
SYS "Wimp_CreateWindow",,b% TO h%
=h%
DEF PROCopen(h%)
!b%=h%:SYS "Wimp_GetWindowState",,b%:b%!28=-1:SYS "Wimp_OpenWindow",,b%
ENDPROC
DEF FNs(a$):LOCAL p%:p%=sp%:$p%=a$:sp%+=LENa$+20:=p%
DEF PROCicon(x%,y%,dx%,dy%,t$,v$,f%)
b%!0=w%:b%!4=x%:b%!8=y%:b%!12=x%+dx%:b%!16=y%+dy%:b%!20=f%
b%!24=FNs(t$):b%!28=FNs(v$):b%!32=20
SYS "Wimp_CreateIcon",,b%
ENDPROC
DEF PROCmenu
RESTORE
$m%="Menu":m%?12=7:m%?13=2:m%?14=7:m%?15=0:m%!16=200:m%!20=44:m%!24=0
p%=m%+28
REPEAT
READ a$,f%,i%
IF a$<>"" THEN
p%!0=f%:p%!4=-1:IF f% AND 16 THEN p%!4=m%+1024
p%!8=i%:$(p%+12)=a$:p%+=24
ENDIF
UNTIL a$=""
$(m%+1024)="More":m%?1036=7:m%?1037=2:m%?1038=7:m%?1039=0
m%!1040=120:m%!1044=44:m%!1048=0
m%!1052=128:m%!1056=-1:m%!1060=&7000021:$(m%+1064)="One"
SYS "Wimp_CreateMenu",,m%,1180,1100
ENDPROC
DATA "Copy",0,&7000021
DATA "Ticked",1,&7000021
DATA "Shaded",2,&7400021
DATA "More",16,&7000021
DATA "Delete",128,&7000021
DATA "",0,0
