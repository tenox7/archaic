@echo off
rem mkos2ppc.cmd - build Archaic for OS/2 Warp, PowerPC Edition, on OS/2
rem for Intel: the compiler of IBM's OS/2 PPC SDK (Dec 1995), MetaWare
rem High C/C++ (hcoppc), is an OS/2 Intel program. Its folders: HCDIR (the
rem compiler) and TKLIBDIR (the toolkit's PPC\LIB), as the SDK's install
rem sets them. Run it in src: it makes archaic.exe, a PM program (pm.c)
rem with its own SLIP and TCP on COM2 (nslip.c).
if "%HCDIR%"=="" echo mkos2ppc: set HCDIR and TKLIBDIR (the SDK's folders)
if "%HCDIR%"=="" goto end
if exist archaic.exe del archaic.exe
for %%f in (main page html http gif pic update pm nslip) do hcoppc -c -O %%f.c
if errorlevel 1 goto end
hcoppc -Hpm -Hdef=archaic.def -o archaic.exe main.obj page.obj html.obj http.obj gif.obj pic.obj update.obj pm.obj nslip.obj
:end
