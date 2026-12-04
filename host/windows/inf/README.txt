Pocket Windows naming extension prototype - 2026-12-04

What this version does
  package/pocket_names.inf is a settings-only Extension INF for Windows10/11 x64.
  It requests two device-instance friendly names:
    USB input parent -> Wendell Pocket Console
    HID mouse child  -> Wendell Pocket Mouse
  Windows retains input.inf / HidUsb and msmouse.inf / mouhid. There are no
  replacement SYS files, filters, services, WinUSB bindings or firmware changes.
  Extension INF is Microsoft's documented mechanism for this kind of override.

What it does NOT mean
  The INF is not uploaded by Pocket when plugged in. Each new PC must first
  install a valid signed extension package (or receive it through an appropriate
  distribution channel). Until then the standard generic names remain normal.
  USB iProduct already reports Wendell Pocket Mouse, independently of this INF.
  An INF does not create a WebHID protocol or a firmware updater.

Current status
  Source exists; Windows SetupAPI parser and actual-device hardware-ID matching
  passed. Only read-only checks were performed; device properties were not changed.
  Microsoft WDK 10.0.28000.3231 tools were obtained locally under ignored Debug.
  InfVerif /u passed; Inf2Cat reported no errors or warnings and generated CAT.
  Latest validated package for this session:
    Debug/windows-driver/names-20261204-112340-7ad3bd4b/
  The CAT is UNSIGNED. Signing/trust and actual naming installation remain pending.
  No certificate, driver package or system security setting was installed/changed.

Matching scope
  USB\VID_1209&PID_0001&REV_0100
  HID\VID_1209&PID_0001&REV_0100
  These match the current actual Pocket nodes. No broad HID_DEVICE match is used.
  1209:0001 is shared for PRIVATE tests; REV0100 is not globally unique either.
  The connected-device check also verifies the bench serial POCKET-0001, but INF
  hardware-ID matching itself cannot use that serial to exclude all other devices.
  Use only on the Pocket bench. Assigned product IDs are required before release;
  update these models when the product identity/interface layout changes.

Files and layers
  host/windows/inf/package/pocket_names.inf : distributable INF source
  host/windows/inf/check_package.ps1       : read-only SetupAPI/structure checks
  host/windows/inf/build_catalog.ps1       : WDK validation + unsigned CAT generation
  No host tooling is placed under board/components/app firmware layers.

1. Inspect/check (no administrator or installation is needed for INF parsing)
  From the firmware project root:
    .\host\windows\inf\check_package.ps1
  With Pocket connected, also match the two live nodes:
    .\host\windows\inf\check_package.ps1 -CheckConnectedDevice
  Reading live PnP properties may require additional access in a restricted tool
  process; this does not mean that parsing requires an administrator.

2. WDK validation/catalog (passed locally)
  On this development PC, the helper discovers the local Debug tools:
    .\host\windows\inf\build_catalog.ps1
  On another PC, provide installed tool paths or put WDK tools on PATH:
    .\host\windows\inf\build_catalog.ps1 -InfVerif '<path-to-InfVerif.exe>' -Inf2Cat '<path-to-Inf2Cat.exe>'
  The script creates a fresh package directory under Debug/windows-driver,
  runs InfVerif /u, then Inf2Cat /os:10_X64 /uselocaltime. Windows10 x64 targeting
  includes Windows11 x64. Inspect results with the WDK version used for release.
  The catalog is unsigned at this point. The script does not stage any package,
  import a certificate, change boot policy or install a driver.

3. Signing and installation (pending a deliberate test/release signing setup)
  A trusted signed catalog is required for normal PnP package installation.
  A developer/test certificate is not automatically trusted on another PC.
  Generating a CAT and signing it are separate steps; changing the INF afterwards
  requires regenerating and re-signing the catalog. Keep private keys out of Git.
  Do not try to install this source directory as though signing were complete.
  Once an appropriately signed package and test-PC trust are ready, an elevated
  terminal in the completed package directory can run:
    pnputil /add-driver .\pocket_names.inf /install
  Review pnputil and C:/Windows/INF/setupapi.dev.log; then reconnect the device.
  No need to replace a working mouse driver through Have Disk or WinUSB tools.

4. Acceptance
  Device Manager should show both requested names. Confirm the USB node remains
  HidUsb/input.inf, the child remains mouhid/msmouse.inf, and both report statusOK.
  Verify RTT h, j and physical key controls still work. Repeat on another test PC
  after installing the signed extension there; generic names before installation
  are expected. Actual naming/driver-store installation has not been tested yet.

5. Remove the extension
  Use pnputil /enum-drivers and identify the published oemNN.inf whose original
  name is pocket_names.inf. For THAT package only:
    pnputil /delete-driver oemNN.inf /uninstall
  Never remove input.inf or msmouse.inf. Reconnect/re-enumerate and inspect names;
  cached instance properties may require an additional device reinstall to refresh.

Primary references
  https://learn.microsoft.com/en-us/windows-hardware/drivers/install/using-an-extension-inf-file
  https://learn.microsoft.com/en-us/windows-hardware/drivers/install/devpkey-device-friendlyname
  https://learn.microsoft.com/en-us/windows-hardware/drivers/install/driver-store
  https://learn.microsoft.com/en-us/windows-hardware/drivers/devtest/infverif
  https://learn.microsoft.com/en-us/windows-hardware/drivers/devtest/inf2cat
