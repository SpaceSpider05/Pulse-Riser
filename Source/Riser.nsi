Unicode true
!include MUI2.nsh
!include x64.nsh
!include Sections.nsh
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\PulseRiser2"
Name "Pulse Riser"
OutFile "..\Pulse-Riser-Setup.exe"
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\Programs\Pulse Riser"
SetCompressor /SOLID lzma
VIProductVersion 2.0.0.0
VIAddVersionKey "ProductName" "Pulse Riser"
VIAddVersionKey "FileDescription" "Pulse Riser - Windows x64 preview"
VIAddVersionKey "FileVersion" "2.0.0"
VIAddVersionKey "LegalCopyright" "Pulse FX"
BrandingText "Pulse FX   /   Riser 2.0   /   Preview"
!define MUI_COMPONENTSPAGE_TEXT_TOP "Close your DAW before updating. Select the formats to install for Windows. If VST3 is protected, run Setup as administrator or choose VST2 alone. Existing Bloom and Slice plugins stay in place."
!define MUI_COMPONENTSPAGE_SMALLDESC
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "Scan for Pulse Riser"
!define MUI_FINISHPAGE_TEXT "In FL Studio, go to Options > Manage plugins. Add the selected plugin folder if needed, then click Find installed plugins.$\r$\n$\r$\nVST3$\r$\n$COMMONFILES64\VST3$\r$\n$\r$\nVST2$\r$\n$LOCALAPPDATA\Programs\Pulse FX\Plugins"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
Section "Pulse Riser   /   VST3" V3
 SetOutPath "$COMMONFILES64\VST3"
 File "..\Windows\PulseRiser.vst3"
 WriteRegDWORD HKCU "${KEY}" "V3" 1
SectionEnd
Section "Pulse Riser   /   VST2" V2
 SetOutPath "$LOCALAPPDATA\Programs\Pulse FX\Plugins"
 File "..\Windows\PulseRiser.dll"
 WriteRegDWORD HKCU "${KEY}" "V2" 1
SectionEnd
Section -Support
 SetOutPath "$INSTDIR"
 File "..\Pulse-Riser-Guide.md"
 File "VST3-LICENSE"
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 WriteRegStr HKCU "${KEY}" "DisplayName" "Pulse Riser 2.0 (Preview)"
 WriteRegStr HKCU "${KEY}" "DisplayVersion" "2.0.0"
 WriteRegStr HKCU "${KEY}" "Publisher" "Pulse FX"
 WriteRegStr HKCU "${KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
 WriteRegDWORD HKCU "${KEY}" "NoModify" 1
 WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
SectionEnd
Function .onInit
 ${IfNot} ${RunningX64}
 Abort
 ${EndIf}
 SetRegView 64
FunctionEnd
Function .onSelChange
 ${IfNot} ${SectionIsSelected} ${V3}
 ${AndIfNot} ${SectionIsSelected} ${V2}
 !insertmacro SelectSection ${V3}
 ${EndIf}
FunctionEnd
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
 !insertmacro MUI_DESCRIPTION_TEXT ${V3} "Windows 64-bit VST3 with stereo sidechain input and a resizable editor."
 !insertmacro MUI_DESCRIPTION_TEXT ${V2} "Windows 64-bit VST2 in the existing Pulse FX search path."
!insertmacro MUI_FUNCTION_DESCRIPTION_END
Section "Uninstall"
 SetRegView 64
 ReadRegDWORD $0 HKCU "${KEY}" "V3"
 ReadRegDWORD $1 HKCU "${KEY}" "V2"
 ClearErrors
 StrCmp $0 "1" 0 +2
 Delete "$COMMONFILES64\VST3\PulseRiser.vst3"
 StrCmp $1 "1" 0 +2
 Delete "$LOCALAPPDATA\Programs\Pulse FX\Plugins\PulseRiser.dll"
 IfErrors 0 +3
 MessageBox MB_ICONSTOP "Close your DAW, then retry." /SD IDOK
 Abort
 Delete "$INSTDIR\Pulse-Riser-Guide.md"
 Delete "$INSTDIR\VST3-LICENSE"
 Delete "$INSTDIR\Uninstall.exe"
 DeleteRegKey HKCU "${KEY}"
 RMDir "$INSTDIR"
SectionEnd
