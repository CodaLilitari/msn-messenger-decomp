# Messenger window reconstruction

The five desktop programs share Win32 controls. Each chooses its layout at compile time. The 2012 protocol profile has no desktop executable here.

## Try the windows offline

After the Win32 build, run any of the following from the build directory.

```powershell
.\msnmsgr.exe --preview
.\msnmsgr.exe --signon
.\msn62.exe --preview
.\msn75.exe --preview
.\wlm85.exe --preview
.\wlm2009.exe --preview
```

`--preview` uses local fixtures and opens a contact list, a conversation and a notification. It takes precedence over `--demo`, the existing loopback protocol exercise. A normal launch keeps the previous startup behavior. The 5.0 account dialog exposes the endpoint under **Server**. The name is read-only and password entry and retention are disabled. **OK** updates the endpoint for that run only.

Expand or collapse contact groups with their tree controls. Double-click a person or use Enter to open that conversation. Type into the Windows Live search box to filter the local roster by name or address. Enter opens a match. The compose field accepts Shift+Enter for a line break and Enter to append a local message. The smiley inserts text, the font menu changes input weight and the nudge button adds a transcript event from 7.5 onward. No contact is notified.

## Current desktop captures

These are the clean builds running at 96 DPI under Wine 10. They use the built-in pictures and local conversation data.

| MSN Messenger 5.0 | 5.0 sign-in dialog |
|---|---|
| ![Version 5.0](screenshots/desktop-msnmsgr.png) | ![Sign-in dialog](screenshots/desktop-signon.png) |
| MSN Messenger 6.2 | MSN Messenger 7.5 |
| ![Version 6.2](screenshots/desktop-msn62.png) | ![Version 7.5](screenshots/desktop-msn75.png) |
| Windows Live Messenger 8.5 | Windows Live Messenger 2009 |
| ![Version 8.5](screenshots/desktop-wlm85.png) | ![Version 2009](screenshots/desktop-wlm2009.png) |

## What informed each layout

| Version | Evidence | Implemented features |
| --- | --- | --- |
| 5.0.0540 | [Garrity's 2002 comparison, lower pair](https://actsofvolition.com/2002/11/whatswrongwith/) and dialog 201 in the English language resource | Compact status and inbox, Online and Not Online groups, right-hand camera, voice and task pane, command row above the editor, sign-in form geometry |
| 6.2.0205 | [6.0 conversation screenshot](https://www.novomilenio.inf.br/ano03/0307d002.htm) and the 6.2 executable's UIFILE 920 | Five action positions, recipient row, separate history and composer, two sizes of right-hand picture. The contact frame remains an approximation. |
| 7.5.0324 | [Contact and chat view](https://msn-messenger-7-5.en.lo4d.com/screenshots), [additional view](https://forum.donanimhaber.com/msn-messenger-7-5-tr-calisan-surum-sistemi-kasmaz--22073296), UIFILE 920 and 923 | Profile picture, song line, mail and services, vertical tabs, add-contact strip, six action positions, voice and nudge strip, stacked Send and Search |
| 8.5.1302 | [2008 contact list](https://www.nybergh.net/notes/2008/05/10/microsoft-blocks-windows-live-messenger-messages-with-links-to-youtube/) and [8.5 beta conversation](https://news.softpedia.com/news/Preview-the-New-Windows-Live-Messenger-8-5-55751.shtml) | Pale gradient, contact filter, narrow icon row and right-side pictures. The beta is a placement reference. |
| 14.0.8117 | [Scene and contact list](https://www.generation-nt.com/astuces/personnaliser-windows-live-messenger-2009-220681) and [conversation view](https://windows-live-messenger-2009.softonic.com/) | Status gems, Favorites, Groups, What's new, left-hand presence frames and formatting controls below the text |

The references include different languages, user customization and OS themes. Native title bars and fonts follow the host. The layouts use 96-DPI pixel dimensions. GDI supplies the default drawings. Toolbars and side tabs include visual placements for commands without services. Web search, ads, mail, profile editing, media, sharing, winks and games are inactive. These programs do not supply live Messenger authentication or delivery through the GUI. The conversation log and drafts last only as long as that window. The screens are approximations of the listed releases.

## Optional artwork from an existing installation

Supply an absolute file path to an authorized local copy at launch. This also works on the first launch. The application reads the file as a resource, checks the exact build's SHA-256 and decodes the selected artwork in memory. It never starts the old executable or runs the DLL's entry point. No automatic download, folder scan, file export or remembered path is involved. Keep that path in a local shortcut if desired. A missing or mismatched source leaves the original GDI drawings active.

```powershell
.\msn75.exe --check-artwork "D:\Messenger 7.5\msnmsgr.exe"
.\msn75.exe --preview --artwork "D:\Messenger 7.5\msnmsgr.exe"
.\wlm85.exe --preview --artwork "D:\Windows Live 8.5\msgsres.dll"
```

`--check-artwork` exits before opening windows. Exit code 0 indicates the expected digest, icon and any required image dimensions matched. Exit code 1 indicates rejection. The [loader](../src/client/local_artwork.h) contains the exact file digests for the English references below.

| Program | Required matching file | Selected resources |
| --- | --- | --- |
| msnmsgr | 5.0.0540 msnmsgr.exe | Group icon 1 and GIF 415 |
| msn62 | 6.2.0205 msnmsgr.exe | Group icon 1, GIF 415 and PNG 298 and 299 |
| msn75 | 7.5.0324 msnmsgr.exe | Group icon 1, GIF 415 and PNG 298 and 299 |
| wlm85 | 8.5.1302 msgsres.dll | Group icon 1 and resource type 4000 entries 234 and 235 |
| wlm2009 | 14.0.8117 msgsres.dll | Group icon 1 only |

The original installation remains the user's own local reference. Keep original files, images and captures showing them out of the project and distributions.

## Verification

The Windows resource checks also passed with the five matching local files. The 2009 executable uses only a native icon. It skips GDI+ startup after a Windows test timed out on exit. The other clients release image resources and shut down GDI+ before returning from WinMain.

The five x86 programs were built using CMake, Ninja and MinGW-w64. Each ran with `--preview` under Wine 10 in an isolated Xvfb desktop. The 5.0 sign-in view was also inspected. In 7.5, Enter appended a message, Nudge added its own line and a double-click on Lilitari opened an independent conversation. The 2009 filter reduced the list to Wren, and Enter opened Wren's chat with an away-colored frame. The artwork check accepted all five matching files and rejected a 6.2 file supplied to 7.5 and an absent file. These checks covered local UI and resource loading. Native Windows rendering and live network operations remain unverified in this pass.
