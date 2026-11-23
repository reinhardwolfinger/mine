# Microsoft Visual C++ generated build script - Do not modify

PROJ = MINE
DEBUG = 1
PROGTYPE = 0
CALLER = 
ARGS = 
DLLS = 
D_RCDEFINES = -d_DEBUG
R_RCDEFINES = -dNDEBUG
ORIGIN = MSVC
ORIGIN_VER = 1.00
PROJPATH = D:\DATA\MINE\
USEMFC = 0
CC = cl
CPP = cl
CXX = cl
CCREATEPCHFLAG = 
CPPCREATEPCHFLAG = 
CUSEPCHFLAG = 
CPPUSEPCHFLAG = 
FIRSTC =             
FIRSTCPP = MINEWND.CPP 
RC = rc
CFLAGS_D_WEXE = /nologo /G2 /W3 /Zi /AM /Od /D "_DEBUG" /GA /Fd"MINE.PDB"
CFLAGS_R_WEXE = /nologo /W3 /AM /D "NDEBUG" /GA 
LFLAGS_D_WEXE = /NOLOGO /NOD /PACKC:61440 /STACK:10240 /ALIGN:16 /ONERROR:NOEXE /CO  
LFLAGS_R_WEXE = /NOLOGO /NOD /PACKC:61440 /STACK:10240 /ALIGN:16 /ONERROR:NOEXE  
LIBS_D_WEXE = oldnames libw mlibcew ctl3dv2 commdlg.lib olecli.lib olesvr.lib shell.lib 
LIBS_R_WEXE = oldnames libw mlibcew ctl3dv2 commdlg.lib olecli.lib olesvr.lib shell.lib 
RCFLAGS = /nologo
RESFLAGS = /nologo
RUNFLAGS = 
DEFFILE = MINE.DEF
OBJS_EXT = 
LIBS_EXT = 
!if "$(DEBUG)" == "1"
CFLAGS = $(CFLAGS_D_WEXE)
LFLAGS = $(LFLAGS_D_WEXE)
LIBS = $(LIBS_D_WEXE)
MAPFILE = nul
RCDEFINES = $(D_RCDEFINES)
!else
CFLAGS = $(CFLAGS_R_WEXE)
LFLAGS = $(LFLAGS_R_WEXE)
LIBS = $(LIBS_R_WEXE)
MAPFILE = nul
RCDEFINES = $(R_RCDEFINES)
!endif
!if [if exist MSVC.BND del MSVC.BND]
!endif
SBRS = MINEWND.SBR \
		MINE.SBR


MINEWND_DEP = d:\msvc\include\ctl3d.h \
	d:\data\mine\mine.h


MINE_DEP = d:\data\mine\mine.h


MINE_RCDEP = d:\data\mine\ico100.ico


all:	$(PROJ).EXE

MINEWND.OBJ:	MINEWND.CPP $(MINEWND_DEP)
	$(CPP) $(CFLAGS) $(CPPCREATEPCHFLAG) /c MINEWND.CPP

MINE.OBJ:	MINE.CPP $(MINE_DEP)
	$(CPP) $(CFLAGS) $(CPPUSEPCHFLAG) /c MINE.CPP

MINE.RES:	MINE.RC $(MINE_RCDEP)
	$(RC) $(RCFLAGS) $(RCDEFINES) -r MINE.RC


$(PROJ).EXE::	MINE.RES

$(PROJ).EXE::	MINEWND.OBJ MINE.OBJ $(OBJS_EXT) $(DEFFILE)
	echo >NUL @<<$(PROJ).CRF
MINEWND.OBJ +
MINE.OBJ +
$(OBJS_EXT)
$(PROJ).EXE
$(MAPFILE)
d:\msvc\lib\+
d:\msvc\mfc\lib\+
d:\sqlbase\capi\+
$(LIBS)
$(DEFFILE);
<<
	link $(LFLAGS) @$(PROJ).CRF
	$(RC) $(RESFLAGS) MINE.RES $@
	@copy $(PROJ).CRF MSVC.BND

$(PROJ).EXE::	MINE.RES
	if not exist MSVC.BND 	$(RC) $(RESFLAGS) MINE.RES $@

run: $(PROJ).EXE
	$(PROJ) $(RUNFLAGS)


$(PROJ).BSC: $(SBRS)
	bscmake @<<
/o$@ $(SBRS)
<<
