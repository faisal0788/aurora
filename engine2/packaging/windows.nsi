Unicode true
!include "MUI2.nsh"
!include "FileFunc.nsh"
Var UpdatePID
Name "Aurora Tideline"
OutFile "${OUTPUT}"
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\AuroraTideline"
SetCompressor /SOLID lzma
!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\tideline.exe"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
Function .onInit
  ${GetParameters} $0
  ClearErrors
  ${GetOptions} $0 "/TIDEUPDATE=" $UpdatePID
  IfErrors normal
  ; Windows keeps the running executable locked until the client exits.
  System::Call 'kernel32::OpenProcess(i 0x100000, i 0, i $UpdatePID) p .r1'
  StrCmp $1 0 ready
  System::Call 'kernel32::WaitForSingleObject(p r1, i 30000) i .r2'
  System::Call 'kernel32::CloseHandle(p r1)'
  StrCmp $2 0 ready
  Abort
  normal:
  StrCpy $UpdatePID ""
  ready:
FunctionEnd
Function .onInstSuccess
  StrCmp $UpdatePID "" done
  SetOutPath "$INSTDIR"
  Exec '"$INSTDIR\tideline.exe"'
  done:
FunctionEnd
Section
 SetShellVarContext current
 SetOutPath "$INSTDIR"
 File "${PAYLOAD}/tideline.exe"
 File "${PAYLOAD}/tideline-server.exe"
 !if /FileExists "${PAYLOAD}/tideline-network.exe"
 File "${PAYLOAD}/tideline-network.exe"
 File "${PAYLOAD}/NETWORK-LICENSE.txt"
 !endif
 File "${PAYLOAD}/tide-balance.exe"
 File "${PAYLOAD}/report.py"
 !if /FileExists "${PAYLOAD}/SDL3_ttf.dll"
 ; Retire the previous renderer's packaged runtime on in-place updates.
 ReadRegStr $0 HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\AuroraTideline" "UninstallString"
 StrCmp $0 '"$INSTDIR\Uninstall.exe"' 0 native
 Delete "$INSTDIR\SDL2.dll"
 Delete "$INSTDIR\SDL2_ttf.dll"
 Delete "$INSTDIR\tide-chart.dll"
 Delete "$INSTDIR\assets\SDL-LICENSE.txt"
 Delete "$INSTDIR\assets\SDL_ttf-LICENSE.txt"
 native:
 File "${PAYLOAD}/SDL3_ttf.dll"
 File "${PAYLOAD}/SDL3_ttf-LICENSE.txt"
 !else
 File "${PAYLOAD}/SDL2.dll"
 File "${PAYLOAD}/SDL2_ttf.dll"
 !if /FileExists "${PAYLOAD}/tide-chart.dll"
 File "${PAYLOAD}/tide-chart.dll"
 !endif
 !endif
 !if /FileExists "${PAYLOAD}/SDL3.dll"
 File "${PAYLOAD}/SDL3-LICENSE.txt"
 File "${PAYLOAD}/SDL3.dll"
 !endif
 File "${PAYLOAD}/README.md"
 File "${PAYLOAD}/FIELD-CONTROLS.md"
 File "${PAYLOAD}/ADVANCED-WARFARE.md"
 File "${PAYLOAD}/MULTIPLAYER.md"
 File "${PAYLOAD}/ALPHA13-BALANCE.md"
 File "${PAYLOAD}/BETA4-BALANCE.md"
 File "${PAYLOAD}/Fleet-roster.csv"
 SetOutPath "$INSTDIR\assets"
 ; Beta 6 replaced the opening film.
 Delete "$INSTDIR\assets\IronTide.mpg"
 Delete "$INSTDIR\assets\IronTide.srt"
 File "${PAYLOAD}/assets/*.*"
 SetOutPath "$INSTDIR\assets\audio"
 File /r "${PAYLOAD}/assets/audio/*.*"
 SetOutPath "$INSTDIR\assets\aurora"
 File "${PAYLOAD}/assets/aurora/*.*"
 SetOutPath "$INSTDIR"
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 CreateShortCut "$SMPROGRAMS\Aurora Tideline.lnk" "$INSTDIR\tideline.exe"
 CreateShortCut "$DESKTOP\Aurora Tideline.lnk" "$INSTDIR\tideline.exe"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\AuroraTideline" "DisplayName" "Aurora Tideline"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\AuroraTideline" "DisplayVersion" "2.0.0-beta.6"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\AuroraTideline" "UninstallString" '"$INSTDIR\Uninstall.exe"'
SectionEnd
Section "Uninstall"
 SetShellVarContext current
 Delete "$SMPROGRAMS\Aurora Tideline.lnk"
 Delete "$DESKTOP\Aurora Tideline.lnk"
 Delete "$INSTDIR\tideline.exe"
 Delete "$INSTDIR\tideline-server.exe"
 Delete "$INSTDIR\tideline-network.exe"
 Delete "$INSTDIR\NETWORK-LICENSE.txt"
 Delete "$INSTDIR\tide-balance.exe"
 Delete "$INSTDIR\report.py"
 Delete "$INSTDIR\SDL2.dll"
 Delete "$INSTDIR\tide-chart.dll"
 Delete "$INSTDIR\SDL3-LICENSE.txt"
 Delete "$INSTDIR\SDL3.dll"
 Delete "$INSTDIR\SDL3_ttf-LICENSE.txt"
 Delete "$INSTDIR\SDL3_ttf.dll"
 Delete "$INSTDIR\SDL2_ttf.dll"
 Delete "$INSTDIR\README.md"
 Delete "$INSTDIR\FIELD-CONTROLS.md"
 Delete "$INSTDIR\ADVANCED-WARFARE.md"
 Delete "$INSTDIR\MULTIPLAYER.md"
 Delete "$INSTDIR\ALPHA13-BALANCE.md"
 Delete "$INSTDIR\BETA4-BALANCE.md"
 Delete "$INSTDIR\Fleet-roster.csv"
 Delete "$INSTDIR\assets\SilentChannel.mpg"
 Delete "$INSTDIR\assets\SilentChannel.srt"
 Delete "$INSTDIR\assets\PL_MPEG-LICENSE.txt"
 Delete "$INSTDIR\assets\Display.ttf"
 Delete "$INSTDIR\assets\Hangar.bmp"
 Delete "$INSTDIR\assets\Interface.ttf"
 Delete "$INSTDIR\assets\Heading.ttf"
 Delete "$INSTDIR\assets\Body.ttf"
 Delete "$INSTDIR\assets\Barlow-LICENSE.txt"
 Delete "$INSTDIR\assets\SDL-LICENSE.txt"
 Delete "$INSTDIR\assets\SDL_ttf-LICENSE.txt"
 Delete "$INSTDIR\assets\Font-LICENSE.txt"
 Delete "$INSTDIR\assets\Freetype-NOTICE.txt"
 Delete "$INSTDIR\assets\Harfbuzz-NOTICE.txt"
 Delete "$INSTDIR\assets\aurora\fleet.dat"
 Delete "$INSTDIR\assets\aurora\surface.vert"
 Delete "$INSTDIR\assets\aurora\surface.frag"
 Delete "$INSTDIR\assets\aurora\works.bmp"
 Delete "$INSTDIR\assets\aurora\earth.bmp"
 RMDir "$INSTDIR\assets\aurora"
 !include "${PAYLOAD}/audio-remove.nsh"
 RMDir "$INSTDIR\assets"
 Delete "$INSTDIR\Uninstall.exe"
 RMDir "$INSTDIR"
 DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\AuroraTideline"
SectionEnd
