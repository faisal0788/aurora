Unicode true
!include "MUI2.nsh"
!include "FileFunc.nsh"
!include "x64.nsh"
Name "Aurora Preview"
OutFile "${OUTPUT}"
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\AuroraPreview"
SetCompressor /FINAL zlib
ShowInstDetails show
Var Game
Var Params
!define MUI_WELCOMEPAGE_TITLE "Install Aurora Preview"
!define MUI_WELCOMEPAGE_TEXT "Aurora runs locally on 64-bit Windows with OpenGL. Setup copies the data it needs from your installed Yuri's Revenge 1.001, downloads a 271 MiB compiler and builds the game on this PC.$\r$\n$\r$\nAllow 10 GB of free space and several minutes. This preview is for local single-player games."
!insertmacro MUI_PAGE_WELCOME
!define MUI_DIRECTORYPAGE_VARIABLE $Game
!define MUI_DIRECTORYPAGE_TEXT_TOP "Select the existing game folder with gamemd.exe and the MIX archives. Aurora installs separately under your local application data."
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "Yuri's Revenge game folder"
!define MUI_PAGE_HEADER_TEXT "Locate your game"
!define MUI_PAGE_HEADER_SUBTEXT "Your original installation will stay unchanged."
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE ValidateGame
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
Function .onInit
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP "Windows x64 is required."
        Abort
    ${EndIf}
    StrCpy $Game "$PROGRAMFILES32\Steam\steamapps\common\Command & Conquer Red Alert II"
    ReadRegStr $0 HKCU "Software\Valve\Steam" "SteamPath"
    IfFileExists "$0\steamapps\common\Command & Conquer Red Alert II\gamemd.exe" 0 +2
        StrCpy $Game "$0\steamapps\common\Command & Conquer Red Alert II"
    IfFileExists "$PROGRAMFILES64\EA Games\Command and Conquer Red Alert II\gamemd.exe" 0 +2
        StrCpy $Game "$PROGRAMFILES64\EA Games\Command and Conquer Red Alert II"
    IfFileExists "C:\Westwood\RA2\gamemd.exe" 0 +2
        StrCpy $Game "C:\Westwood\RA2"
    IfFileExists "$INSTDIR\runtime\host\game\gamemd.exe" 0 +2
        StrCpy $Game "$INSTDIR\runtime\host\game"
    ${GetParameters} $Params
    ClearErrors
    ${GetOptions} $Params "/GAME=" $0
    IfErrors +2 0
        StrCpy $Game $0
FunctionEnd
Function ValidateGame
    IfFileExists "$Game\gamemd.exe" +3 0
    MessageBox MB_ICONEXCLAMATION "Please choose the game directory containing gamemd.exe."
    Abort
FunctionEnd
Section
    SetOutPath "$INSTDIR"
    File /r "${PAYLOAD}\*"
    DetailPrint "Building your private copy. Progress logs are in $INSTDIR\logs."
    nsExec::ExecToLog '"$INSTDIR\py\python.exe" -X utf8 -u "$INSTDIR\app\packaging\setup.py" --root "$INSTDIR" --game "$Game"'
    Pop $0
    StrCmp $0 "0" done
    DetailPrint "Build failed. See $INSTDIR\logs."
    SetErrorLevel 1
    Abort
done:
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    CreateShortcut "$SMPROGRAMS\Aurora Online.lnk" "$INSTDIR\Play Aurora.cmd" "--online" "$INSTDIR\work\aurora\aurora.exe" 0 SW_SHOWMINIMIZED
    CreateShortcut "$SMPROGRAMS\Aurora Preview.lnk" "$INSTDIR\Play Aurora.cmd" "" "$INSTDIR\work\aurora\aurora.exe" 0 SW_SHOWMINIMIZED
    CreateShortcut "$DESKTOP\Aurora Preview.lnk" "$INSTDIR\Play Aurora.cmd" "" "$INSTDIR\work\aurora\aurora.exe" 0 SW_SHOWMINIMIZED
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\AuroraPreview" "DisplayName" "Aurora Preview"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\AuroraPreview" "UninstallString" '"$INSTDIR\Uninstall.exe"'
SectionEnd
Section "Uninstall"
    Delete "$SMPROGRAMS\Aurora Online.lnk"
    Delete "$INSTDIR\Aurora Online.exe"
    Delete "$SMPROGRAMS\Aurora Preview.lnk"
    Delete "$DESKTOP\Aurora Preview.lnk"
    DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\AuroraPreview"
    Delete "$INSTDIR\Play Aurora.cmd"
    Delete "$INSTDIR\Uninstall.exe"
    RMDir /r "$LOCALAPPDATA\.AuroraPreview-updates\python"
    RMDir /r "$INSTDIR\app"
    RMDir /r "$INSTDIR\py"
    RMDir /r "$INSTDIR\sdk"
    RMDir /r "$INSTDIR\cache"
    RMDir /r "$INSTDIR\toolchain"
    RMDir /r "$INSTDIR\work\aurora"
    RMDir /r "$INSTDIR\work\mesh-edits"
    RMDir /r "$INSTDIR\runtime\pcrecomp"
    RMDir /r "$INSTDIR\runtime\host\work"
    RMDir /r "$INSTDIR\runtime\host\src"
    DetailPrint "Saved games, settings and local game data remain under $INSTDIR."
SectionEnd
