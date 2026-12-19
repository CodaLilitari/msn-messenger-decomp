# Messenger desktop parity checklist

Check a box only for the behavior named on its line. A checked item records a working reconstruction in the offline previews. Historical pixel and service parity remain open. See [screenshots, period references and test conditions](GUI.md).

## MSN Messenger 5.0.0540

- [x] Account dialog based on English dialog 201, including the server control.
- [x] Compact contact list with My Status, seven states, inbox row and grouping under Tools.
- [x] Conversation with right-hand tasks, camera and voice headings, compose toolbar and Send.
- [x] Emoticons button with a 30-choice picker. PNG 727 has 47 cells. The music and envelope positions differ from subsequent releases.
- [x] Local sign-in notification window.
- [ ] Confirm the six-column grid, wording and notification geometry against a matching capture. Restore task dialogs and complete the remaining images.

## MSN Messenger 6.2.0205

- [x] Contact tabs, seven states and sorting under Contacts.
- [x] Five conversation actions, recipient row, unequal picture sizes and Backgrounds placement.
- [x] Emoticon button matching UIFILE 920's command 40239 position. PNG 727 has 79 cells.
- [x] Local notification window.
- [ ] Rebuild the sign-in screen. Verify the contact frame, notification and ten-column picker against 6.2. The conversation screenshot reference is for 6.0.

## MSN Messenger 7.5.0324

- [x] Contact picture, music line, service tabs, status and grouping.
- [x] Six conversation actions, Voice Clip position, nudge event and stacked Send and Search.
- [x] Ten-column picker and two-row recent capacity. UIFILE 940 defines 31-pixel items and a 2 × 10 recent grid. PNG 727 has 79 cells.
- [x] Local nudge notification window.
- [ ] Rebuild sign-in, pinned and custom emoticons, voice recording and the missing service dialogs. Verify the notification timing.

## Windows Live Messenger 8.5.1302

- [x] Contact search by name or address, grouping, seven states including In a call.
- [x] Conversation with compact toolbar, right-side pictures and local nudge.
- [x] Eleven-column picker and two-row recent capacity. Resource type 4004 item 940 defines 31-pixel items and a 2 × 11 recent grid. Type 4000 item 202 has 97 cell positions.
- [x] Local offline-message notification window.
- [ ] Rebuild sign-in, pinned items and filter commands. Verify the conversation against the final 8.5 release and compare the notification to the original.

## Windows Live Messenger 2009 (14.0.8117)

- [x] Scene header, four presence choices, search, Favorites, Groups and What's new placement.
- [x] Left-side picture borders, local status changes and compose tools below the text.
- [x] Emoticon popup with recent choices. Resource type 4010 item 940 identifies the menu and image host. Type 4000 item 202 has 80 cells.
- [x] Local multiple-location notification window.
- [ ] Rebuild sign-in, category management and scene controls. Verify the eleven-column layout inferred from 8.5 and the multiple-location alert against 2009.

## Shared follow-up checks

- [x] Independently select built-in or matching local artwork at startup and reopen the choice from Help.
- [x] Open a conversation, insert a text shortcut from the picker and return to the draft. Only [30 shared choices](../src/client/emoticon_picker.h) are mapped. Source cell counts include positions outside this subset.
- [ ] Verify original keyboard bindings, default ordering, custom and pinned content, animated images and inline rich text. Alt+Down and the shortcut footer are reconstruction conveniences.
- [ ] Compare menu states, accessibility, minimum sizes, focus order, fonts, high DPI and notification placement on native Windows. No live account, delivery or network behavior is certified here.
