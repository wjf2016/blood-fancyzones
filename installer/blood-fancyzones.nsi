; Blood FancyZones NSIS 安装脚本（UTF-8，支持简体中文 / 英文双语自动匹配）
!include "MUI2.nsh"
!include "LogicLib.nsh"

Unicode True

Name "Blood FancyZones"
OutFile "..\dist\BloodFancyZones-Setup-1.0.0.exe"
InstallDir "$LOCALAPPDATA\Programs\BloodFancyZones"
InstallDirRegKey HKCU "Software\BloodFancyZones" "InstallDir"
RequestExecutionLevel user
SetCompressor /SOLID lzma

!define MUI_ICON "..\assets\app.ico"
!define MUI_UNICON "..\assets\app.ico"
!define MUI_ABORTWARNING

; 安装完成页面选项：立即运行（绑定双语 LangString）
!define MUI_FINISHPAGE_RUN "$INSTDIR\BloodFancyZones.exe"
!define MUI_FINISHPAGE_RUN_TEXT "$(STR_FINISH_RUN_TEXT)"

; 向导页面（必须在 MUI_LANGUAGE 之前）
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

; 卸载页面
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

; 语言资源顺序：默认英文放在首位，确保未匹配语言自动回退到英文
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "SimpChinese"

; 双语自定义文案
LangString STR_FINISH_RUN_TEXT ${LANG_ENGLISH}     "Launch Blood FancyZones Editor now"
LangString STR_FINISH_RUN_TEXT ${LANG_SIMPCHINESE} "立即启动 Blood FancyZones 编辑器"

LangString STR_SEC_MAIN ${LANG_ENGLISH}            "Main Application (Required)"
LangString STR_SEC_MAIN ${LANG_SIMPCHINESE}        "主程序 (必需)"

LangString STR_SEC_AUTOSTART ${LANG_ENGLISH}       "Start with Windows"
LangString STR_SEC_AUTOSTART ${LANG_SIMPCHINESE}   "开机自动启动"

LangString STR_UNINSTALL_LNK ${LANG_ENGLISH}       "Uninstall Blood FancyZones.lnk"
LangString STR_UNINSTALL_LNK ${LANG_SIMPCHINESE}   "卸载 Blood FancyZones.lnk"

; 安装与卸载启动时按系统 UI 语言精确匹配：简体中文(zh-CN/zh-SG) -> 中文，其它一律 -> 英文
Function .onInit
    System::Call 'kernel32::GetUserDefaultUILanguage() i .r0'
    IntOp $1 $0 & 0x03FF   ; PRIMARYLANGID
    IntOp $2 $0 >> 10      ; SUBLANGID
    IntOp $2 $2 & 0x003F
    StrCpy $LANGUAGE ${LANG_ENGLISH}
    ${If} $1 == 4
        ${If} $2 == 2
        ${OrIf} $2 == 4
            StrCpy $LANGUAGE ${LANG_SIMPCHINESE}
        ${EndIf}
    ${EndIf}
FunctionEnd

Function un.onInit
    System::Call 'kernel32::GetUserDefaultUILanguage() i .r0'
    IntOp $1 $0 & 0x03FF
    IntOp $2 $0 >> 10
    IntOp $2 $2 & 0x003F
    StrCpy $LANGUAGE ${LANG_ENGLISH}
    ${If} $1 == 4
        ${If} $2 == 2
        ${OrIf} $2 == 4
            StrCpy $LANGUAGE ${LANG_SIMPCHINESE}
        ${EndIf}
    ${EndIf}
FunctionEnd

VIProductVersion "1.0.0.0"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductName" "Blood FancyZones"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileDescription" "Blood FancyZones Installer"
VIAddVersionKey /LANG=${LANG_ENGLISH} "CompanyName" "Blood FancyZones"
VIAddVersionKey /LANG=${LANG_ENGLISH} "LegalCopyright" "Copyright (C) 2026 Blood FancyZones"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileVersion" "1.0.0.0"

VIAddVersionKey /LANG=${LANG_SIMPCHINESE} "ProductName" "Blood FancyZones"
VIAddVersionKey /LANG=${LANG_SIMPCHINESE} "FileDescription" "Blood FancyZones 安装程序"
VIAddVersionKey /LANG=${LANG_SIMPCHINESE} "CompanyName" "Blood FancyZones"
VIAddVersionKey /LANG=${LANG_SIMPCHINESE} "LegalCopyright" "Copyright (C) 2026 Blood FancyZones"
VIAddVersionKey /LANG=${LANG_SIMPCHINESE} "FileVersion" "1.0.0.0"

Section "$(STR_SEC_MAIN)" SecMain
    SectionIn RO
    SetOutPath "$INSTDIR"

    ; 若已有旧进程正在运行，尝试温和关闭
    FindWindow $0 "BloodFancyZones_Host" ""
    StrCmp $0 0 +3
        SendMessage $0 0x0010 0 0 ; WM_CLOSE
        Sleep 400

    File "..\dist\BloodFancyZones.exe"
    File "..\assets\app.ico"

    WriteRegStr HKCU "Software\BloodFancyZones" "InstallDir" "$INSTDIR"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\BloodFancyZones" "DisplayName" "Blood FancyZones"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\BloodFancyZones" "DisplayIcon" "$INSTDIR\app.ico"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\BloodFancyZones" "DisplayVersion" "1.0.0"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\BloodFancyZones" "Publisher" "Blood FancyZones"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\BloodFancyZones" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\BloodFancyZones" "NoModify" 1
    WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\BloodFancyZones" "NoRepair" 1

    WriteUninstaller "$INSTDIR\Uninstall.exe"

    ; 开始菜单与桌面快捷方式
    CreateDirectory "$SMPROGRAMS\Blood FancyZones"
    CreateShortcut "$SMPROGRAMS\Blood FancyZones\Blood FancyZones.lnk" "$INSTDIR\BloodFancyZones.exe" "" "$INSTDIR\app.ico" 0
    CreateShortcut "$SMPROGRAMS\Blood FancyZones\$(STR_UNINSTALL_LNK)" "$INSTDIR\Uninstall.exe" "" "$INSTDIR\app.ico" 0
    CreateShortcut "$DESKTOP\Blood FancyZones.lnk" "$INSTDIR\BloodFancyZones.exe" "" "$INSTDIR\app.ico" 0
SectionEnd

Section "$(STR_SEC_AUTOSTART)" SecAutoStart
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "BloodFancyZones" '"$INSTDIR\BloodFancyZones.exe"'
SectionEnd

Section "Uninstall"
    FindWindow $0 "BloodFancyZones_Host" ""
    StrCmp $0 0 +3
        SendMessage $0 0x0010 0 0
        Sleep 400

    Delete "$INSTDIR\BloodFancyZones.exe"
    Delete "$INSTDIR\app.ico"
    Delete "$INSTDIR\Uninstall.exe"
    RMDir "$INSTDIR"

    Delete "$DESKTOP\Blood FancyZones.lnk"
    Delete "$SMPROGRAMS\Blood FancyZones\Blood FancyZones.lnk"
    Delete "$SMPROGRAMS\Blood FancyZones\Uninstall Blood FancyZones.lnk"
    Delete "$SMPROGRAMS\Blood FancyZones\卸载 Blood FancyZones.lnk"
    RMDir "$SMPROGRAMS\Blood FancyZones"

    DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "BloodFancyZones"
    DeleteRegKey HKCU "Software\BloodFancyZones"
    DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\BloodFancyZones"
SectionEnd
