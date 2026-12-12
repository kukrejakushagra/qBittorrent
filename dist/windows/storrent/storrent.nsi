; NSIS script of the sTorrent installer for Windows (x64, English only).
;
; It is a simplified relative of ..\qbittorrent.nsi. It needs no third-party NSIS plugins, so it also
; builds with a plain "makensis" on Linux.
;
; Usage:
;   makensis [-DSTORRENT_VERSION=1.0.0] [-DSTORRENT_DIST_DIR=<folder with storrent.exe>] storrent.nsi
;
; sTorrent and qBittorrent can be installed side by side: all names, folders and registry keys differ.

!define /ifndef STORRENT_VERSION "1.0.0"
!define /ifndef STORRENT_DIST_DIR "sTorrent"
!define /ifndef STORRENT_ARCH "x64"

!define APP_NAME "sTorrent"
!define APP_EXE "storrent.exe"
!define APP_KEY "Software\sTorrent"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\sTorrent"
!define CLASS_TORRENT "sTorrent.File.Torrent"
!define CLASS_MAGNET "sTorrent.Url.Magnet"
!define SOURCE_URL "https://github.com/kukrejakushagra/qBittorrent"

!define SHCNE_ASSOCCHANGED 0x8000000
!define SHCNF_IDLIST 0

!include "FileFunc.nsh"
!include "LogicLib.nsh"
!include "MUI2.nsh"
!include "WinVer.nsh"
!include "x64.nsh"

Unicode true
ManifestDPIAware true
SetCompressor /SOLID LZMA
SetCompressorDictSize 64
RequestExecutionLevel admin

Name "${APP_NAME} ${STORRENT_VERSION}"
OutFile "storrent_${STORRENT_VERSION}_${STORRENT_ARCH}_setup.exe"
InstallDir "$PROGRAMFILES64\${APP_NAME}"
InstallDirRegKey HKLM "${APP_KEY}" "InstallLocation"

VIProductVersion "${STORRENT_VERSION}.0"
VIAddVersionKey "ProductName" "${APP_NAME}"
VIAddVersionKey "CompanyName" "sTorrent contributors"
VIAddVersionKey "LegalCopyright" "Copyright 2006-2026 The qBittorrent project, sTorrent contributors"
VIAddVersionKey "FileDescription" "${APP_NAME} setup"
VIAddVersionKey "FileVersion" "${STORRENT_VERSION}"
VIAddVersionKey "ProductVersion" "${STORRENT_VERSION}"

!define MUI_ICON "..\..\..\src\icons\storrent.ico"
!define MUI_UNICON "..\..\..\src\icons\storrent.ico"
!define MUI_ABORTWARNING
!define MUI_COMPONENTSPAGE_NODESC
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "Start ${APP_NAME}"
!define MUI_FINISHPAGE_RUN_FUNCTION startApp

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\license.txt"
!insertmacro MUI_PAGE_COMPONENTS
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE checkNotRunning
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

; Stops with a message while the program file is in use.
!macro CheckNotRunning
    retry:
    ${If} ${FileExists} "$INSTDIR\${APP_EXE}"
        ClearErrors
        FileOpen $0 "$INSTDIR\${APP_EXE}" a
        ${If} ${Errors}
            MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "${APP_NAME} is running. Exit it from its tray icon, then choose Retry." /SD IDCANCEL IDRETRY retry
            Abort
        ${EndIf}
        FileClose $0
    ${EndIf}
!macroend

Function .onInit
    SetRegView 64
    ${IfNot} ${RunningX64}
        MessageBox MB_OK|MB_ICONEXCLAMATION "${APP_NAME} needs a 64-bit version of Windows." /SD IDOK
        Abort
    ${EndIf}
    ${IfNot} ${AtLeastWin10}
        MessageBox MB_OK|MB_ICONEXCLAMATION "${APP_NAME} needs Windows 10 (version 1809) or later." /SD IDOK
        Abort
    ${EndIf}
FunctionEnd

Function checkNotRunning
    !insertmacro CheckNotRunning
FunctionEnd

; The installer runs as administrator. Starting through Explorer runs the program with the rights of the user.
Function startApp
    Exec '"$WINDIR\explorer.exe" "$INSTDIR\${APP_EXE}"'
FunctionEnd

Section "${APP_NAME} (required)"
    SectionIn RO

    SetOutPath "$INSTDIR"
    File "${STORRENT_DIST_DIR}\${APP_EXE}"
    File /nonfatal /r /x "${APP_EXE}" "${STORRENT_DIST_DIR}\*.*"
    File /oname=license.txt "..\license.txt"

    WriteRegStr HKLM "${APP_KEY}" "InstallLocation" "$INSTDIR"

    ; Lets the user pick sTorrent in "Default apps" of Windows
    WriteRegStr HKLM "${APP_KEY}\Capabilities" "ApplicationDescription" "A minimal interface for qBittorrent"
    WriteRegStr HKLM "${APP_KEY}\Capabilities" "ApplicationName" "${APP_NAME}"
    WriteRegStr HKLM "${APP_KEY}\Capabilities\FileAssociations" ".torrent" "${CLASS_TORRENT}"
    WriteRegStr HKLM "${APP_KEY}\Capabilities\UrlAssociations" "magnet" "${CLASS_MAGNET}"
    WriteRegStr HKLM "Software\RegisteredApplications" "${APP_NAME}" "${APP_KEY}\Capabilities"
    WriteRegStr HKLM "Software\Classes\${CLASS_TORRENT}" "" "Torrent file"
    WriteRegStr HKLM "Software\Classes\${CLASS_TORRENT}\DefaultIcon" "" '"$INSTDIR\${APP_EXE}",1'
    WriteRegStr HKLM "Software\Classes\${CLASS_TORRENT}\shell\open\command" "" '"$INSTDIR\${APP_EXE}" "%1"'
    WriteRegStr HKLM "Software\Classes\${CLASS_MAGNET}" "" "Magnet link"
    WriteRegStr HKLM "Software\Classes\${CLASS_MAGNET}" "URL Protocol" ""
    WriteRegStr HKLM "Software\Classes\${CLASS_MAGNET}\DefaultIcon" "" '"$INSTDIR\${APP_EXE}",1'
    WriteRegStr HKLM "Software\Classes\${CLASS_MAGNET}\shell\open\command" "" '"$INSTDIR\${APP_EXE}" "%1"'

    nsExec::Exec 'netsh advfirewall firewall delete rule name="${APP_NAME}"'
    Pop $0
    nsExec::Exec 'netsh advfirewall firewall add rule name="${APP_NAME}" dir=in action=allow program="$INSTDIR\${APP_EXE}" enable=yes'
    Pop $0

    WriteUninstaller "$INSTDIR\uninst.exe"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "${APP_NAME}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${STORRENT_VERSION}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" '"$INSTDIR\${APP_EXE}",0'
    WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "sTorrent contributors"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "URLInfoAbout" "${SOURCE_URL}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninst.exe"'
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
    ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
    IntFmt $0 "0x%08X" $0
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "EstimatedSize" "$0"
SectionEnd

Section "Start menu shortcut"
    CreateShortCut "$SMPROGRAMS\${APP_NAME}.lnk" "$INSTDIR\${APP_EXE}"
SectionEnd

Section /o "Desktop shortcut"
    CreateShortCut "$DESKTOP\${APP_NAME}.lnk" "$INSTDIR\${APP_EXE}"
SectionEnd

Section /o "Open .torrent files with ${APP_NAME}"
    WriteRegStr HKLM "Software\Classes\.torrent" "" "${CLASS_TORRENT}"
    WriteRegStr HKLM "Software\Classes\.torrent" "Content Type" "application/x-bittorrent"
    System::Call 'shell32::SHChangeNotify(i ${SHCNE_ASSOCCHANGED}, i ${SHCNF_IDLIST}, p 0, p 0)'
SectionEnd

Section /o "Open magnet links with ${APP_NAME}"
    WriteRegStr HKLM "Software\Classes\magnet" "" "URL:Magnet link"
    WriteRegStr HKLM "Software\Classes\magnet" "Content Type" "application/x-magnet"
    WriteRegStr HKLM "Software\Classes\magnet" "URL Protocol" ""
    WriteRegStr HKLM "Software\Classes\magnet\DefaultIcon" "" '"$INSTDIR\${APP_EXE}",1'
    WriteRegStr HKLM "Software\Classes\magnet\shell\open\command" "" '"$INSTDIR\${APP_EXE}" "%1"'
    System::Call 'shell32::SHChangeNotify(i ${SHCNE_ASSOCCHANGED}, i ${SHCNF_IDLIST}, p 0, p 0)'
SectionEnd

Function un.onInit
    SetRegView 64
FunctionEnd

Section "Uninstall"
    !insertmacro CheckNotRunning

    ; Remove only the files that the installer put there. Downloaded files are never touched.
    Delete "$INSTDIR\${APP_EXE}"
    Delete "$INSTDIR\license.txt"
    Delete "$INSTDIR\qt.conf"
    Delete "$INSTDIR\*.dll"
    RMDir /r "$INSTDIR\plugins"
    RMDir /r "$INSTDIR\translations"
    Delete "$INSTDIR\uninst.exe"
    RMDir "$INSTDIR"

    Delete "$SMPROGRAMS\${APP_NAME}.lnk"
    Delete "$DESKTOP\${APP_NAME}.lnk"

    ; Give ".torrent" and "magnet" back only when they still point to sTorrent
    ReadRegStr $0 HKLM "Software\Classes\.torrent" ""
    ${If} $0 == "${CLASS_TORRENT}"
        DeleteRegValue HKLM "Software\Classes\.torrent" ""
    ${EndIf}
    ReadRegStr $0 HKLM "Software\Classes\magnet\shell\open\command" ""
    ${If} $0 == '"$INSTDIR\${APP_EXE}" "%1"'
        DeleteRegKey HKLM "Software\Classes\magnet"
    ${EndIf}
    DeleteRegKey HKLM "Software\Classes\${CLASS_TORRENT}"
    DeleteRegKey HKLM "Software\Classes\${CLASS_MAGNET}"
    DeleteRegValue HKLM "Software\RegisteredApplications" "${APP_NAME}"
    DeleteRegKey HKLM "${APP_KEY}"
    DeleteRegKey HKLM "${UNINSTALL_KEY}"
    System::Call 'shell32::SHChangeNotify(i ${SHCNE_ASSOCCHANGED}, i ${SHCNF_IDLIST}, p 0, p 0)'

    nsExec::Exec 'netsh advfirewall firewall delete rule name="${APP_NAME}"'
    Pop $0

    ; "Start with Windows" entry written by the program itself
    DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "${APP_NAME}"

    MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON1 "Keep your ${APP_NAME} settings and torrent list?$\r$\n$\r$\nDownloaded files are not removed in either case." /SD IDYES IDYES keepSettings
        RMDir /r "$APPDATA\${APP_NAME}"
        RMDir /r "$LOCALAPPDATA\${APP_NAME}"
    keepSettings:
SectionEnd
