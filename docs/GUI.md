# Messenger window reconstruction

The five desktop programs share Win32 controls. Each chooses its layout at compile time. The 2012 protocol profile has no desktop executable here. MSN Messenger 5.0 can sign in to a server. The other four show sample data.

## Sign in to a server with 5.0

![The sign-in dialog with its Server part open](screenshots/live-msn5-signin.png)

Choose **Sign In**, then **Server**. **Server** takes a name with an optional port. **Passport address** is the web address that checks your password. When it is empty, the client asks `https://<server>/rdr/pprdr.asp`. The line below says which address will be used and warns when it is not encrypted. The client remembers the server, the address and your sign-in name under `HKCU\Software\CodaLilitari\ClassicClients\MSN-5.0.0540`. It never stores a password. An empty **Server** brings back the offline sample.

![Two people in a conversation, one of them typing](screenshots/live-msn5-chat.png)

| Task | How |
| --- | --- |
| Add somebody | **Tools → Add a Contact**. The other person is asked whether you may see them |
| Write to somebody | Double-click the name, or press Enter on it. Enter sends, Shift+Enter starts a new line, Alt+S and the Send button send, too |
| Change the font and color of your messages | **Font** above the editor. It lasts until you close the program |
| Bring in more people | **Invite Someone** in the conversation |
| Block or allow, move or copy between groups, delete | Right-click the name. The Delete key and **Tools → Manage Contacts** delete, too |
| Create, rename or delete a group | **Tools → Manage Groups**, or right-click a group's heading. **Tools → Sort Contacts By → Groups** shows the groups |
| Change your name | Click your name at the top, then **Personal Settings** |
| Change your status | Click your name at the top, or use **File → My Status** |

A conversation that somebody else starts opens minimized, with an alert. The transcript follows the newest message unless you have scrolled up or selected text. When the connection ends, conversations stay open, and you can go on in them after signing in again.

Dialog 201 (sign-in) and dialogs 221 (somebody added you) and 225 (invite someone) follow the English resources of the original, as do the menus 109, 200, 208, 223 and 30011. The Server part, the "Sign In..." panel in the main window, the small question for a name and the wording of error messages are ours. The original adds contacts through a wizard (`CAddWizard`). Here one dialog asks for the address.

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

`--preview` uses local fixtures and opens a contact list, a conversation and a notification. It takes precedence over `--demo`, the existing loopback protocol exercise. A first launch, including `--preview`, asks which artwork to use. Choose **Use built-in artwork** for the default view or **Decide later** to try it without saving a choice. In 5.0 the sample needs no account: while no server is set, the name is read-only and there is no password box.

Expand or collapse contact groups with their tree controls. Double-click a person or use Enter to open that conversation. Type into the Windows Live search box to filter the local roster by name or address. Enter opens a match. The compose field accepts Shift+Enter for a line break and Enter to append a local message. The smiley inserts text, the font menu changes input weight and the nudge button adds a transcript event from 7.5 onward. No contact is notified.

## Try the offline alerts

Run any desktop client with `--preview --built-in`. Select **Tools → Preview alert** to replay a sample. A contact or message alert opens the matching local conversation or returns to its existing draft. The 2009 multiple-place alert opens two fictional locations. No messages are sent. The close button dismisses the alert.

| MSN 5.0 | MSN 6.2 | MSN 7.5 |
| --- | --- | --- |
| ![Contact alert](screenshots/alert-msnmsgr.png) | ![Centered notification](screenshots/alert-msn62.png) | ![Nudge](screenshots/alert-msn75.png) |

| Windows Live 8.5 | Windows Live 2009 |
| --- | --- |
| ![Offline message](screenshots/alert-wlm85.png) | ![Multiple places](screenshots/alert-wlm2009.png) |

Use **Options** on MSN, **Settings** on Live or **Tools → Options** in the contact window to change which alerts appear for this run. In 5.0 the server setting remains under **File → Sign In**. F6 selects a visible alert, Tab cycles through its body, settings and close controls, Enter activates and Escape dismisses. Inactive event types and sound controls are placeholders.

| MSN 7.5 alert preferences | Windows Live 2009 |
| --- | --- |
| ![Choose which sample alerts appear](screenshots/alert-options-msn75.png) | ![Two fictional locations after opening the 2009 alert](screenshots/alert-places-wlm2009.png) |

The [notification view](../src/client/alert_view.h) follows English resource 921. In 6.2 the message is centered. In 7.5 the left user tile is 50 pixels high. Both use optional PNG 215 for branding and 1013 through 1015 for the close button. Live 8.5 type 4004 uses a 48-pixel tile and moves the link below the message. Live 2009 type 4010 includes a frameless notification and a separate multiple-place panel in item 982. The [settings](../src/client/alert_options.h) reconstruct the alert section of General dialog 205 in 5.0 and 6.2 and dialog 215 thereafter. The 5.0 appearance, outer dimensions, five-second timeout, hover pause and keyboard shortcuts are reconstruction choices. The new images above use built-in drawings. The five full desktop captures below show their placement at 934 × 660 and 96 DPI.

The optional [test_notifications](../tests/test_notifications.cpp) target runs the five sibling executables on an isolated desktop with built-in images. In Wine 10 the x86 fixture passed all five checks for work-area alignment, non-activating window style, close, keyboard handling by window messages, alert suppression, draft reuse and reopening a closed conversation. It also checked the 2009 locations dialog and suppression choice. These tests do not establish original timing, sound, native Windows rendering or live service behavior.

## Try the sign-in screens

From 6.2 onward, **Sign In** opens local sample contacts. There is one fixed demonstration identity, and password boxes cannot receive text. The same is true for 5.0 while no server is set. In all versions, remembering accounts, automatic sign-in, account recovery, sign-up, privacy and service links are visual references only.

| MSN Messenger 5.0 | MSN Messenger 6.2 |
| --- | --- |
| ![5.0 local settings](screenshots/desktop-signon.png) | ![6.2 .NET Messenger Service dialog](screenshots/desktop-msn62-signon.png) |

**5.0 and 6.2** use the same English dialog 201 geometry. Pass `--signon` to open it immediately. The [shared controls](../src/client/passport_dialog.h) follow the original 275 × 119 dialog units, including three example addresses, recovery button and Passport block. In 5.0 the **Server** button opens the [settings for a real server](#sign-in-to-a-server-with-50). In 6.2, Escape or Cancel returns to the [signed-out window](screenshots/desktop-msn62-home-signon.png). Click **Sign In** to reopen the dialog and **OK** to view the sample roster.

| MSN Messenger 7.5 | Windows Live Messenger 8.5 | Windows Live Messenger 2009 |
| --- | --- | --- |
| ![7.5 status and Passport links](screenshots/desktop-msn75-signon.png) | ![8.5 tile and status](screenshots/desktop-wlm85-signon.png) | ![2009 scene and account fields](screenshots/desktop-wlm2009-signon.png) |

**7.5, 8.5 and 2009** start with the [sign-in controls](../src/client/sign_in_view.h) inside the main window. Choose an initial status and press Enter or click **Sign In**. Keyboard users can press Shift+Tab from the button, change status with the arrows, then press Enter. The status choices match each version. A fresh sign-in starts with Online or Available selected.

From 6.2 onward **File → Sign Out** returns to the signed-out view and hides conversations. Signing back in restores their drafts for this run. **Help → Artwork** works in either view. For a direct contact list and conversation, use `--preview`. Both `--preview` and `--signon` suppress the loopback demo. The optional artwork dialog still runs before these modes unless bypassed or previously answered.

The release-specific layouts follow resource 947 in each client. MSN 7.5 UIFILE 947 specifies the top gradient, 175-pixel password field and PNG 735 watermark. The same 141 × 132 PNG also exists in 6.2. Its use in the 6.2 background is an approximation. Live 8.5 type 4004 item 947 describes the centered tile area, options, sign-in controls and lower link group. Live 2009 type 4010 item 947 identifies the scene, tile, heading, field hints and status controls. Positions inferred from control names and native window chrome still need a matching screen comparison.

## Insert an emoticon

Click the smiley in a conversation or press **Alt+Down** while typing. In MSN 5.0 through 7.5, **Actions → Insert an Emoticon** also opens the grid. Move the pointer over an image or navigate with the arrow keys to read its name and shortcut. Click, press Enter or press Space to insert the shortcut at the caret or replace selected text. Escape cancels. From 7.5 onward the chooser also lists recent picks for this run, shared between conversations.

| MSN Messenger 5.0 | MSN Messenger 6.2 |
| --- | --- |
| ![5.0 six-column picker](screenshots/desktop-msnmsgr-emoticons.png) | ![6.2 ten-column picker](screenshots/desktop-msn62-emoticons.png) |
| MSN Messenger 7.5 | Windows Live Messenger 8.5 |
| ![7.5 recently used row](screenshots/desktop-msn75-emoticons.png) | ![8.5 eleven-column picker](screenshots/desktop-wlm85-emoticons.png) |

![Windows Live Messenger 2009 picker above the lower toolbar](screenshots/desktop-wlm2009-emoticons.png)

These offline previews use built-in artwork. The [picker](../src/client/emoticon_picker.h) supports 30 shortcuts from the [local shortcut table](../src/core/emoticons.cpp). Selected artwork supplies the corresponding 19 × 19 image cells. The composer and transcript still show text shortcuts, also on a server. See the [per-screen checklist](GUI_PARITY.md) for layout evidence and outstanding differences.

## Change your status and organize contacts

Click the status line beside your picture or use **File → My Status** in MSN Messenger and **File → Status** in Windows Live. The same checked menu opens either way. In 5.0 on a server the others see the change. Otherwise it is local and lasts until the program exits. In 2009 the colored border on your picture also changes in open conversations.

| Versions | Status choices | Contact sorting |
| --- | --- | --- |
| 5.0 | Online, Busy, Be Right Back, Away, On The Phone, Out To Lunch, Appear Offline | Tools → Sort Contacts By |
| 6.2 and 7.5 | Same seven choices as 5.0 | Contacts → Sort Contacts By |
| 8.5 | Seven choices with In a call in place of On The Phone | Contacts → Sort contacts by |
| 2009 | Available, Busy, Away, Appear offline | Retains Favorites, Groups and Other Contacts |

Choose **Groups** to see Friends and Work in the sample roster. Check **Group Offline Contacts Together** to collect offline members under one heading. Switch back with **Online / Offline** in MSN or **Status** in 8.5. Filtering in 8.5 follows the selected grouping. Groups on a server can be edited in 5.0. Everywhere else the sample's two groups are fixed.

The command order and names follow the English msgslang.dll menu resources 200 and 223 for the five versions below. The [status menu](../src/client/status_menu.h) accounts for the change of command 40169 from Be Right Back to Away in 2009. The [contact list](../src/client/contact_view.h) uses the two sorting modes from menu 200 in releases through 8.5.

## Desktop captures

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

The references include different languages, user customization and OS themes. Native title bars and fonts follow the host. The layouts use 96-DPI pixel dimensions. GDI supplies the default drawings. Toolbars and side tabs include visual placements for commands without services. Web search, ads, mail, profile editing, media, sharing, winks and games are inactive. Only 5.0 signs in and delivers messages. The conversation log and drafts last only as long as that window. The screens are approximations of the listed releases.

## Choose artwork in the client

![First launch in MSN Messenger 7.5](screenshots/desktop-msn75-choose.png)

The **Choose artwork** dialog appears at first launch for each version. To reopen it from a contact window, choose **Help → Artwork…** or press **Alt+H**, then **W**. The same menu is available in the 5.0, 6.2 and 7.5 conversation windows.

1. Choose **Use built-in artwork** to keep the client-drawn pictures. No original files are needed.
2. To use artwork from an authorized installation, paste the full path to the matching English file below, or select it with **Browse**. Choose **Use selected artwork**. The client checks the exact release before accepting the path.
3. With **Remember** checked, the client stores the path or built-in choice in this Windows user's registry under `HKCU\Software\CodaLilitari\ClassicClients\Artwork`, separately for each version. Clear **Remember** to be asked again next time. **Decide later** uses the built-in pictures for this launch. A change made from Help takes effect on the next launch. Choose **Reset and ask on next launch** there to forget a saved choice.

If a remembered file goes missing or changes, the dialog offers a replacement. The client only reads the selected file. It never starts the old program, calls the DLL entry point, searches for an installation or writes the images to disk. The selected images stay in memory until shutdown.

### Command-line overrides

Use `--built-in` or `--artwork` to bypass the dialog for one run without changing the saved choice. A mismatched command-line source falls back to the client drawings. The file must be on a fixed, removable or optical drive with a Windows drive letter. The loopback demo and artwork check also bypass setup.

```powershell
.\msn75.exe --preview --built-in
.\msn75.exe --check-artwork "D:\Messenger 7.5\msnmsgr.exe"
.\msn75.exe --preview --artwork "D:\Messenger 7.5\msnmsgr.exe"
.\wlm85.exe --preview --artwork "D:\Windows Live 8.5\msgsres.dll"
```

`--check-artwork` exits before opening windows. Exit code 0 indicates the expected SHA-256 digest, icon and required image dimensions matched. Exit code 1 indicates rejection. The [loader](../src/client/local_artwork.h) contains the exact file digests for the English references below.

| Program | Required matching file | Selected resources |
| --- | --- | --- |
| msnmsgr | 5.0.0540 msnmsgr.exe | Group icon 1, GIF 415 and PNG 727 |
| msn62 | 6.2.0205 msnmsgr.exe | Group icon 1, GIF 415, PNG 215, 298–299, 727, 735, 808–812, 1013–1015 and 1041 |
| msn75 | 7.5.0324 msnmsgr.exe | Group icon 1, GIF 415, PNG 215, 298–299, 727, 735, 808–813, 1013–1015, 1041, 1091–1092, 1096, 2006 and 2044 |
| wlm85 | 8.5.1302 msgsres.dll | Group icon 1 and resource type 4000 entries 202, 234, 235 and 1472 |
| wlm2009 | 14.0.8117 msgsres.dll | Group icon 1 and resource type 4000 entries 202, 582, 608 and 1472 |

The 6.2 and 7.5 chat toolbar positions follow their respective UIFILE 920 image references. The 7.5 mail, space, today, add-contact and song icons use UIFILE 923 associations. The Windows Live clients use the 234 × 60 banner. The 2009 release uses a common default user tile for both people and a separate group picture when a group conversation opens. The smiley button uses the first frame of each version's face strip. Other artwork and service controls remain approximations.

The original installation remains the user's own local reference. Keep original files, images and captures showing them out of the project and distributions.

## Verification

### 5.0 on a server

Checked on 22 December 2026 under Wine 9.0, on a 1280 × 900 screen at 96 DPI with built-in artwork. The server was a private copy of Escargot on the same computer.

- `tools/check_desktop.sh` runs three copies of the client and drives them with window messages. It covers choosing a server, a wrong password, a password page with `https`, signing in, adding each other, messages in several alphabets, typing notices, alerts, status, display names, three people in one conversation, groups, blocking, a second sign-in elsewhere and carrying on afterwards, somebody who is offline, removing a contact and signing out.
- Real key presses and mouse clicks, sent through the X server: the Sign In button, typing the password and Enter, Alt+T and A for a new contact, letters with accents and Cyrillic, Shift+Enter, Enter, Alt+S, Tab from the editor to Send, a double-click on a contact and the right-click menu.
- Dialogs, menus and conversations were looked at in pictures and compared with the original's resources, not with a running original.

The script also passed [on Windows](#50-on-a-server-and-all-five-clients). Not checked: high DPI, the public Escargot service, and an original client on the other side.

### Sign-in checks

The rebuilt x86 programs ran in a 934 × 660 Xvfb desktop under Wine with the existing 96-DPI profile. Screenshots above use built-in artwork only. The following checks passed.

1. Start 5.0 with `--signon --built-in`. From OK use Shift+Tab and Enter to expand Server, then Escape to dismiss.
2. Start 6.2 with the same switches. Escape returns to the signed-out view. Click Sign In, then press Enter in dialog 201 to see the roster.
3. In 7.5, 8.5 and 2009 use Shift+Tab, Down and Enter on the signed-out view. The roster shows Busy. File → Sign Out restores the initial selection.
4. Start each of the four later clients with `--preview --built-in`. Type an unsent draft. Sign out, verify the conversation disappears, maximize and restore the signed-out window, then use the mouse to enter the roster again. In each version the editor pixels changed after typing and matched the written draft after returning.
5. Launch each later version with its matching local file. The 6.2 logo, the three later tiles and both MSN watermarks differed from the built-in render. Alt+H then W opened Artwork from the signed-out view. A missing 7.5 file produced the same tile pixels as the built-in choice.

These checks exercised local windows and sample data. They used no original program execution, live sign-in or native file picker.

### Conversations and contacts

The five x86 previews opened the picker with Alt+Down, inserted Laugh with Right and Enter and reopened from the smiley button. Escape dismissed the popup. A second mouse selection replaced the highlighted shortcut with Smile. In the 2009 preview, the keyboard check also covered opening the popup under a stationary pointer. For each matching local file the image cells differed from the built-in display. These are sampled interaction and rendering checks. They do not cover every shortcut or a full recent list.

The menu tests used the five x86 previews in a 934 × 660 Wine virtual desktop under Xvfb, with the default 96-DPI profile and the clients' Tahoma and Segoe UI font requests. Font substitution can affect text widths. Clicking the profile and using the menu keys produced seven distinct header renderings in each of the first four versions and four in 2009. Returning to the default restored the initial header pixels. In 2009 the open conversation frame changed and returned to its initial appearance with built-in and matching local artwork.

All four sortable previews switched to groups, combined offline members and returned to the original status grouping. The 8.5 search field opened Wren's conversation with Enter while grouped. In 7.5, the matching artwork also passed the grouping check and a maximize, change to On The Phone, restore and return to Online sequence. These checks used local sample contacts. They do not establish live presence, complete menu coverage or pixel identity with retail clients.

All five programs release decoded images and shut down GDI+ before returning from WinMain. The first-run and Help dialogs were exercised separately in an isolated Wine profile for all five versions. In 7.5 and 2009, saving a matching local file and relaunching changed the rendered toolbar or user tile and banner. The 2009 group view also changed the picture. Pixel checks of these areas returned to baseline with `--built-in`. The tests used the path text box and never opened a native file picker.

The five x86 programs were built using CMake, Ninja and MinGW-w64. Each ran with `--preview` under Wine 10 in an isolated Xvfb desktop. The 5.0 sign-in view was also inspected. In 7.5, Enter appended a message, Nudge added its own line and a double-click on Lilitari opened an independent conversation. The 2009 filter reduced the list to Wren, and Enter opened Wren's chat with an away-colored frame. The artwork check accepted all five matching files and rejected a 6.2 file supplied to 7.5 and an absent file. These checks covered local UI and resource loading. Native Windows rendering and live network operations remain unverified in this pass.

### Artwork setup regression test

Build the optional Win32 target `test_art_setup` and run `test_art_setup.exe` on an isolated desktop. It uses a temporary test preference and a simulated source to exercise the real dialog, including deferred setup, one-session use, mismatch handling, saved choices, default focus, cancellation, missing files and reset. It does not open the system picker or verify original image decoding.

## Windows regression results

### 5.0 on a server, and all five clients

Checked on 22 December 2026 with built-in artwork and a private copy of Escargot.

| | Windows 11 Pro, build 26300 | Windows Server 2025 at GitHub |
| --- | --- | --- |
| Desktop | Hidden, 1280 × 720, 96 DPI | The visible one |
| The client library, offline and on the server | Passed | Passed |
| `test_art_setup`, `test_sign_in`, `test_notifications` | Passed | Passed |
| `live_desktop`, the whole session [described above](#50-on-a-server) | Passed three times | Passed, now with every change |
| A password page with `https` and a certificate that nobody vouches for | Refused. The server saw no password | Refused |
| The same page when the computer trusts the certificate | Not run, because it would change the computer's list of trusted certificates | Signed in |

Pictures of the session and of all five clients on Windows 11 showed one mistake, now corrected: the handle of the magnifying glass in the right-hand pane of 5.0 could not be seen.

**Still open:** a visible screen with high DPI, a person with mouse and keyboard, and running originals beside them. The programs do not announce support for high DPI, so Windows draws them at 96 DPI and enlarges the picture.

To repeat all of it, run `tools/check_desktop.sh` in Git Bash. It opens many windows and changes the settings of MSN Messenger, so it starts only with `CI=true`. Use a virtual machine for that.

### Earlier tests without a server

The MinGW-w64 x86 tests passed on isolated desktops in Windows 11 Pro build 26300 and Wine 10. Windows reported 96 logical DPI. Run the optional `test_art_setup` target's executable there to check the per-user dialog with simulated files. On Windows the original test binary returned error 740 before launch. Its new MinGW manifest requests the caller's existing privileges (`asInvoker`), and the test passed without elevation.

**MSN Messenger and Windows Live Messenger**

The new [sign-in fixture](../tests/test_sign_in.cpp) ran all five x86 clients using `--built-in --signon`. It verified the read-only account field and disabled password placeholder in 5.0 and 6.2, expanded and cancelled the local server view in 5.0, then cancelled, reopened and confirmed 6.2. It resized the 7.5, 8.5 and 2009 windows, checked 7, 7 and 4 status choices, selected Busy and sent Enter to the Sign In button. From 6.2 onward it verified that the roster appeared and that signing out returned to the form.

Build the optional `test_sign_in` target. Run `test_sign_in.exe` next to the five rebuilt programs. Windows confirmed all three Busy menu check marks. In Wine 10 the parent process could not read the child menu. The test reported three explicit skips there, while checking the selected value and its reset after sign-out. The separate noninteractive reader tests also passed for all five matching local artwork files on Windows.

Both `test_sign_in.exe` and `test_notifications.exe` passed on Windows 11 with all five rebuilt clients. The notification fixture checked work-area placement, the no-activation style, closing, keyboard access to settings, alert suppression, preservation of drafts and the 2009 places dialog. Timing and the visual match still need comparison.

These checks drive controls with window messages. The gallery still shows Wine.
