  INF MdeModulePkg/Core/Dxe/DxeMain.inf
  INF MdeModulePkg/Universal/PCD/Dxe/Pcd.inf

  INF Binaries/ace7p/QcomPkg/Drivers/EnvDxe/EnvDxeEnhanced.inf

  INF MdeModulePkg/Universal/ReportStatusCodeRouter/RuntimeDxe/ReportStatusCodeRouterRuntimeDxe.inf
  INF MdeModulePkg/Universal/StatusCodeHandler/RuntimeDxe/StatusCodeHandlerRuntimeDxe.inf
  INF ArmPkg/Drivers/CpuDxe/CpuDxe.inf
  INF MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
  INF MdeModulePkg/Universal/SecurityStubDxe/SecurityStubDxe.inf

  INF Binaries/ace7p/QcomPkg/Drivers/ShmBridgeDxe/ShmBridgeDxeLA.inf
  INF Binaries/ace7p/QcomPkg/Drivers/TzDxe/ScmDxeCompat.inf
  INF Binaries/ace7p/QcomPkg/Drivers/TzDxe/TzDxeLA.inf

  INF MdeModulePkg/Universal/WatchdogTimerDxe/WatchdogTimer.inf
  INF MdeModulePkg/Universal/CapsuleRuntimeDxe/CapsuleRuntimeDxe.inf
  INF MdeModulePkg/Universal/Variable/RuntimeDxe/VariableRuntimeDxe.inf
  INF EmbeddedPkg/EmbeddedMonotonicCounter/EmbeddedMonotonicCounter.inf
  INF MdeModulePkg/Universal/ResetSystemRuntimeDxe/ResetSystemRuntimeDxe.inf
  INF EmbeddedPkg/RealTimeClockRuntimeDxe/RealTimeClockRuntimeDxe.inf
  INF EmbeddedPkg/MetronomeDxe/MetronomeDxe.inf
  INF MdeModulePkg/Universal/HiiDatabaseDxe/HiiDatabaseDxe.inf
  INF ArmPkg/Drivers/ArmGicDxe/ArmGicDxe.inf
  INF ArmPkg/Drivers/TimerDxe/TimerDxe.inf

  INF Binaries/ace7p/QcomPkg/Drivers/ChipInfoDxe/ChipInfoDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/PlatformInfoDxe/PlatformInfoDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/DALSYSDxe/DALSYSDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/HALIOMMUDxe/HALIOMMUDxe.inf 
  INF Binaries/ace7p/QcomPkg/Drivers/HWIODxe/HWIODxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/QupDxe/QupDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/GpiDxe/GpiDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/I2CDxe/I2CDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/I3CMasterDxe/I3CMasterDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/SPIDxe/SPIDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/TLMMDxe/TLMMDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/PmicDxe/PmicDxeLa.inf

  INF MdeModulePkg/Universal/DevicePathDxe/DevicePathDxe.inf

  INF Binaries/ace7p/MdeModulePkg/Universal/Disk/DiskIoDxe/DiskIoDxe.inf
  INF Binaries/ace7p/MdeModulePkg/Universal/Disk/PartitionDxe/PartitionDxe.inf

  INF FatPkg/EnhancedFatDxe/Fat.inf
  INF MdeModulePkg/Universal/Disk/UnicodeCollation/EnglishDxe/EnglishDxe.inf

  INF Binaries/ace7p/QcomPkg/Drivers/CmdDbDxe/CmdDbDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/PwrUtilsDxe/PwrUtilsDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/RpmhDxe/RpmhDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/NpaDxe/NpaDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/ULogDxe/ULogDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/MailboxDxe/MailboxDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/QcomScmiDxe/QcomScmiDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/VcsDxe/VcsDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/SPMIDxe/SPMIDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/ICBDxe/ICBDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/SmemDxe/SmemDxe.inf
  INF MdeModulePkg/Universal/BdsDxe/BdsDxe.inf

  INF Binaries/ace7p/QcomPkg/Drivers/RscDxe/RscDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/QcomWDogDxe/QcomWDogDxe.inf

  INF EmbeddedPkg/SimpleTextInOutSerial/SimpleTextInOutSerial.inf
  INF MdeModulePkg/Universal/PrintDxe/PrintDxe.inf
  INF MdeModulePkg/Universal/Console/ConPlatformDxe/ConPlatformDxe.inf
  INF MdeModulePkg/Universal/Console/ConSplitterDxe/ConSplitterDxe.inf
  INF MdeModulePkg/Universal/Console/GraphicsConsoleDxe/GraphicsConsoleDxe.inf

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/ace7p/QcomPkg/Drivers/CPRDxe/CPRDxe.inf
!endif
  INF Binaries/ace7p/QcomPkg/Drivers/FeatureEnablerDxe/FeatureEnablerDxe.inf

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/ace7p/QcomPkg/Drivers/DisplayDxe/DisplayDxe.inf
!else
  INF SiliciumPkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf
!endif
  INF SiliciumPkg/Drivers/MarkerDxe/MarkerDxe.inf
  INF SiliciumPkg/Drivers/MarkerDxe/Marker2Dxe.inf
  INF SiliciumPkg/Drivers/MarkerDxe/Marker3Dxe.inf
  INF SiliciumPkg/Drivers/MarkerDxe/Marker4Dxe.inf
  INF SiliciumPkg/Drivers/MarkerDxe/Marker5Dxe.inf
  INF SiliciumPkg/Drivers/MarkerDxe/Marker6Dxe.inf

  INF Binaries/ace7p/QcomPkg/Drivers/ButtonsDxe/ButtonsDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/ChargerExDxe/ChargerExDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/OplusExGpio/TLMMExDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/IPCCDxe/IPCCDxe.inf
  #INF Binaries/ace7p/QcomPkg/Drivers/GLinkDxe/GLinkDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/PmicGlinkDxe/PmicGlinkSoccpDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/QcomChargerDxe/QcomChargerDxeLAGio.inf
  INF Binaries/ace7p/QcomPkg/Drivers/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/TsensDxe/TsensDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/DDRInfoDxe/DDRInfoDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/XhciPciEmulationDxe/XhciPciEmulationDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/XhciDxe/XhciDxe.inf

  INF MdeModulePkg/Bus/Usb/UsbBusDxe/UsbBusDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbKbDxe/UsbKbDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbMassStorageDxe/UsbMassStorageDxe.inf

  INF Binaries/ace7p/QcomPkg/Drivers/UsbMsdDxe/UsbMsdDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/UsbDeviceDxe/UsbDeviceDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/UsbConfigDxe/UsbConfigDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/UsbInitDxe/UsbInitDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/UCDxe/UCDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/RNGDxe/RngDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/PILDxe/PILDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/PILProxyDxe/PILProxyDxe.inf
  INF Binaries/ace7p/QcomPkg/Drivers/SPSSDxe/SPSSDxe.inf
  INF SiliciumPkg/Drivers/FaultHookDxe/FaultHookDxe.inf
  INF SiliciumPkg/Drivers/MarkerDxe/Marker7Dxe.inf
