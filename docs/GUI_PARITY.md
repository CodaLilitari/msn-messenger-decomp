# Messenger desktop parity checklist

[Windows regression results](GUI.md#windows-regression-results) cover the artwork dialog, the offline windows of all five clients, and 5.0 on a server, on Windows 11 and Windows Server 2025. The screenshots use Wine 9 and 10. High DPI and the comparison with running originals are still open.

Check a box only for the behavior named on its line. A checked item records a working reconstruction in the offline previews, unless it says "on a server". Historical pixel and service parity remain open. See [screenshots, period references and test conditions](GUI.md).

## MSN Messenger 5.0.0540

- [x] English dialog 201 with three examples, inactive recovery and Passport controls, plus the local Server extension.
- [x] Compact contact list with My Status, seven states, inbox row and grouping under Tools.
- [x] Conversation with right-hand tasks, camera and voice headings, compose toolbar and Send.
- [x] Emoticons button with a 30-choice picker. PNG 727 has 47 cells. The music and envelope positions differ from subsequent releases.
- [x] Timed contact alert with Options, close and local conversation activation.
- [x] On a server: sign in and out through dialog 201, with a signed-out panel in the main window.
- [x] On a server: contact list by status or group, the commands of menus 200, 208 and 223 for adding, deleting, moving, copying and blocking people and for editing groups.
- [x] On a server: the question from dialog 221 when somebody adds you, and dialog 225 for bringing people into a conversation.
- [x] On a server: conversations with the sender's font and color, typing notice and time of the last message in the status bar, titles and the To line for several people.
- [ ] Confirm the six-column grid, wording and notification geometry against a matching capture.
- [ ] Emoticon pictures and clickable links in the transcript, sounds, and a message font that is remembered.
- [ ] File transfer, voice, video, whiteboard, sharing and Remote Assistance. Invitations of these kinds are declined, and a line in the conversation says so.
- [ ] Options pages beyond alerts, above all Privacy with its lists and the setting for people who are not on them.
- [ ] Saved password, automatic sign-in, reconnecting after a lost connection, mail notices, saving conversations.
- [ ] Compare the live windows with a running original.

## MSN Messenger 6.2.0205

- [x] Separate dialog 201 with Cancel, OK and return to the signed-out window.
- [x] Contact tabs, seven states and sorting under Contacts.
- [x] Five conversation actions, recipient row, unequal picture sizes and Backgrounds placement.
- [x] Emoticon button matching UIFILE 920's command 40239 position. PNG 727 has 79 cells.
- [x] UIFILE 921 centered text, branding and three close states with matching local artwork.
- [ ] Compare the signed-out background, contact frame, notification and ten-column picker against 6.2. The conversation screenshot reference is for 6.0.

## MSN Messenger 7.5.0324

- [x] Integrated sign-in using UIFILE 947, status selection, Passport footer and optional PNG 735.
- [x] Contact picture, music line, service tabs, status and grouping.
- [x] Six conversation actions, Voice Clip position, nudge event and stacked Send and Search.
- [x] Ten-column picker and two-row recent capacity. UIFILE 940 defines 31-pixel items and a 2 × 10 recent grid. PNG 727 has 79 cells.
- [x] UIFILE 921 nudge alert with 50-pixel picture and upper Options link.
- [ ] Verify the original sign-in frame and notification timing. Restore pinned and custom emoticons, voice recording and missing service dialogs.

## Windows Live Messenger 8.5.1302

- [x] Type 4004 item 947 sign-in with centered profile tile, status picker and four footer links shown inactive.
- [x] Contact search by name or address, grouping, seven states including In a call.
- [x] Conversation with compact toolbar, right-side pictures and local nudge.
- [x] Eleven-column picker and two-row recent capacity. Resource type 4004 item 940 defines 31-pixel items and a 2 × 11 recent grid. Type 4000 item 202 has 97 cell positions.
- [x] Type 4004 item 921 offline-message alert with 48-pixel tile and lower Settings link.
- [ ] Compare the original frameless sign-in chrome, final 8.5 conversation and notification. Restore pinned items and filter commands.

## Windows Live Messenger 2009 (14.0.8117)

- [x] Type 4010 item 947 sign-in with scene, user tile, password hint and four available initial states.
- [x] Scene header, four presence choices, search, Favorites, Groups and What's new placement.
- [x] Left-side picture borders, local status changes and compose tools below the text.
- [x] Emoticon popup with recent choices. Resource type 4010 item 940 identifies the menu and image host. Type 4000 item 202 has 80 cells.
- [x] Type 4010 items 921 and 982 for the multiple-location alert and local two-place detail dialog.
- [ ] Verify the sign-in layout, eleven-column picker inferred from 8.5 and multiple-location alert against 2009. Restore category management and scene controls.

## Shared follow-up checks

- [x] [Offline alert checks](GUI.md#try-the-offline-alerts) for close, settings, event filtering and draft-preserving conversation activation.
- [ ] Confirm overall notification dimensions, duration, transitions and native styling against matching releases. Restore unsupported event types and sounds.

- [x] Independently select built-in or matching local artwork at startup and reopen the choice from Help.
- [x] Enter the fixed sample roster from [signed-out mode](GUI.md#try-the-sign-in-screens) and return with File → Sign Out in the four releases after 5.0. Password entry, saved accounts and online services remain disabled there.
- [x] Open a conversation, insert a text shortcut from the picker and return to the draft. Only [30 shared choices](../src/client/emoticon_picker.h) are mapped. Source cell counts include positions outside this subset.
- [ ] Verify original keyboard bindings, default ordering, custom and pinned content, animated images and inline rich text. Alt+Down and the shortcut footer are reconstruction conveniences.
- [ ] Compare menu states, accessibility, minimum sizes, focus order, fonts, high DPI and notification placement on native Windows. For 5.0 on a server, see [what was checked](GUI.md#50-on-a-server).
