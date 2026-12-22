# MSN Messenger 5.0.0540 MSVC RTTI Class & VTable Catalog

Auto-generated from unmodified `msnmsgr.exe` and `msgsc.dll` via `tools/rtti_dump.py` (excluding pure ATL `CComObject<T>` / `__InvokeHandlers_*` template instantiations for readability).

This list was made before the tool read names over 240 characters. Four template classes of `msnmsgr.exe` with 29 virtual tables are missing here.

## msnmsgr.exe (5.0.0540) (`525` TypeDescriptors, `849` VTables, `368` unique classes)

| Class | Primary VTable VA | Offset | Methods | Base Classes |
|---|---|---:|---:|---|
| `?$CEmptyDispatchImpl@UIMSNMessengerConversationWnd` | `0x004921BC` | 0 | 24 | `IMSNMessengerConversationWnd, IMSNMessengerWindow, IDispatch, IUnknown` |
| `?$CEmptyDispatchImpl@UIMSNMessengerWindow` | `0x0049237C` | 0 | 47 | `IMSNMessengerWindow, IDispatch, IUnknown` |
| `?$CMSNSessionManagerDisp@UIMSNMsgrSessionManager` | `0x004998A4` | 0 | 12 | `?$CEmptyDispatchImpl@UIMSNMsgrSessionManager, IMSNMsgrSessionManager, IDispatch, IUnknown` |
| `?$CMessengerPrivateInst@VCMSNMessengerPrivateBase@@UIMSNMsgrLock@@UDMSNMessengerPrivateEvents` | `0x004C50A4` | 0 | 6 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, IMSNMsgrLock, IUnknown` |
| `?$CMessengerPrivateInst@VCWinMessengerPrivateBase@@UIMsgrLock@@UDMessengerPrivateEvents` | `0x004C513C` | 0 | 6 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, IMsgrLock, IUnknown` |
| `?$CMessengerWndBaseNoDisp@UIMSNMessengerConversationWnd` | `0x00492288` | 0 | 3 | `CSafeScriptBase, ?$CEmptyDispatchImpl@UIMSNMessengerConversationWnd, IMSNMessengerConversationWnd, IMSNMessengerWindow` |
| `?$CMessengerWndBaseNoDisp@UIMSNMessengerWindow` | `0x0049242C` | 0 | 3 | `CSafeScriptBase, ?$CEmptyDispatchImpl@UIMSNMessengerWindow, IMSNMessengerWindow, IDispatch` |
| `?$CMessengerWndIM@V?$CMessengerIMWndDisp@UIMessengerConversationWnd@@@@UIMessengerWindow@@$1?NewBasicIMUsersRO@?$CBasicIMUsersRO@VCWinBasicIMUsers@@UIMessengerContacts@@@@SGPAUIDispatch@@PAUIMsgrUsers@@W4SAFESCRIPT@@@Z` | `0x00499DF0` | 0 | 5 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, ?$CMessengerIMWndDisp@UIMessengerConversationWnd, ?$CMessengerWndBase@UIMessengerConversationWnd` |
| `?$CMessengerWndIM@V?$CMessengerWndBaseNoDisp@UIMSNMessengerConversationWnd@@@@UIMSNMessengerWindow@@$1?NewBasicIMUsersRO@?$CBasicIMUsersRO@VCMSNBasicIMUsers@@UIMSNMessengerContacts@@@@SGPAUIDispatch@@PAUIMsgrUsers@@W4SAFESCRIPT@@@Z` | `0x00499520` | 0 | 5 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, ?$CMessengerWndBaseNoDisp@UIMSNMessengerConversationWnd, CSafeScriptBase` |
| `?$CMessengerWndMain@V?$CMessengerWndBase@UIMessengerWindow` | `0x004A11A4` | 0 | 3 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, ?$CMessengerWndBase@UIMessengerWindow, CSafeScriptBase` |
| `?$CMessengerWndMain@V?$CMessengerWndBaseNoDisp@UIMSNMessengerWindow` | `0x004A12BC` | 0 | 3 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, ?$CMessengerWndBaseNoDisp@UIMSNMessengerWindow, CSafeScriptBase` |
| `?$CMessengerWndPhone@V?$CMessengerWndBase@UIMessengerWindow` | `0x004992F8` | 0 | 3 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, ?$CMessengerWndBase@UIMessengerWindow, CSafeScriptBase` |
| `?$CMessengerWndPhone@V?$CMessengerWndBaseNoDisp@UIMSNMessengerWindow` | `0x004993D8` | 0 | 3 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, ?$CMessengerWndBaseNoDisp@UIMSNMessengerWindow, CSafeScriptBase` |
| `?$CProxyDContactsPickerEvents@VCContactPickerImpl` | `0x004FD56C` | 0 | 8 | `?$IConnectionPointImpl@VCContactPickerImpl@@$1?DIID_DMessengerContactsPickerEvents@@3U_GUID@@BVCComDynamicUnkArray@ATL@@@ATL, ?$_ICPLocator@$1?DIID_DMessengerContactsPickerEvents@@3U_GUID@@B@ATL` |
| `?$CSessionInstance@VCMSNSessionInstanceDisp@@UIMSNMsgrSession@@UIMSNMsgrLock@@UDMSNMsgrSessionEvents` | `0x004C5778` | 0 | 3 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CMSNSessionInstanceDisp, CSessionInstanceBase` |
| `?$CSessionInstance@VCWinSessionInstanceDisp@@UIMsgrSession@@UIMsgrLock@@UDMsgrSessionEvents` | `0x0049C088` | 0 | 4 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CWinSessionInstanceDisp, IUnknown` |
| `?$CSessionManagerInstance@V?$CWinSessionManagerDisp@UIMsgrSessionManager@@@@UIMsgrLock@@UDMsgrSessionManagerEvents@@V?$CSessionInstance@VCWinSessionInstanceDisp@@UIMsgrSession@@UIMsgrLock@@UDMsgrSessionEvents@@@@$0A` | `0x00499D88` | 0 | 1 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CSessionManagerInstanceBase, ?$CWinSessionManagerDisp@UIMsgrSessionManager` |
| `?$CSetting@K` | `0x00475B20` | 0 | 1 | `—` |
| `?$CSetting@V?$CStringT@DV?$StrTraitATL@DV?$ChTraitsCRT@D@ATL@@@ATL@@@ATL` | `0x00444CC4` | 0 | 1 | `—` |
| `?$CSetting@V?$CStringT@GV?$StrTraitATL@GV?$ChTraitsCRT@G@ATL@@@ATL@@@ATL` | `0x00470A7C` | 0 | 1 | `—` |
| `?$CWinSessionManagerDisp@UIMsgrSessionManager` | `0x00476F2C` | 0 | 13 | `CBaseDispatch, IMsgrSessionManager, IDispatch, IUnknown` |
| `?$TEventSink@VCSMgrSinkImpl` | `0x0049D9A8` | 0 | 7 | `IDispatch, IUnknown` |
| `?$TEventSink@VCSessSinkImpl` | `0x0049CC28` | 0 | 7 | `IDispatch, IUnknown` |
| `?$TImplementCP@V?$CSessionInstance@VCMSNSessionInstanceDisp@@UIMSNMsgrSession@@UIMSNMsgrLock@@UDMSNMsgrSessionEvents` | `0x0049BB24` | 0 | 5 | `IConnectionPointContainer, IUnknown, IConnectionPoint, IUnknown` |
| `?$TImplementCP@V?$CSessionInstance@VCWinSessionInstanceDisp@@UIMsgrSession@@UIMsgrLock@@UDMsgrSessionEvents` | `0x0049C164` | 0 | 5 | `IConnectionPointContainer, IUnknown, IConnectionPoint, IUnknown` |
| `?$TImplementCP@V?$CSessionManagerInstance@V?$CWinSessionManagerDisp@UIMsgrSessionManager@@@@UIMsgrLock@@UDMsgrSessionManagerEvents@@V?$CSessionInstance@VCWinSessionInstanceDisp@@UIMsgrSession@@UIMsgrLock@@UDMsgrSessionEvents@@@@$0A` | `0x00499664` | 0 | 5 | `IConnectionPointContainer, IUnknown, IConnectionPoint, IUnknown` |
| `?$TImplementCP@VCSessionInstanceWin` | `0x0049EA40` | 0 | 5 | `IConnectionPointContainer, IUnknown, IConnectionPoint, IUnknown` |
| `?$TImplementCP@VCSessionManagerWinInst` | `0x0049E72C` | 0 | 5 | `IConnectionPointContainer, IUnknown, IConnectionPoint, IUnknown` |
| `AUTO_PROXY_HELPER_APIS` | `0x0052A668` | 0 | 4 | `—` |
| `BPEventSink` | `0x00496E44` | 0 | 1 | `CEventSink, RefCount, DMsgrObjectEvents, IDispatch` |
| `BuddyPicker` | `0x0049EFF0` | 0 | 4 | `CMsgFilter` |
| `CABChSearchItem` | `0x00441090` | 0 | 14 | `CSearchItem` |
| `CActivityMonitor` | `0x0047538C` | 0 | 14 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, ?$CEmptyDispatchImpl@UISensLogon, ISensLogon` |
| `CAddWizard` | `0x0049DCA0` | 0 | 1 | `CEventSink, RefCount, DMsgrObjectEvents, IDispatch` |
| `CAddWizardAddPage` | `0x00496404` | 0 | 8 | `CAddWizardPage, CWizardPage` |
| `CAddWizardEMailPage` | `0x004965B4` | 0 | 7 | `CAddWizardPage, CWizardPage` |
| `CAddWizardInfoPage` | `0x004964B0` | 0 | 7 | `CAddWizardPage, CWizardPage` |
| `CAddWizardPage` | `0x00439B08` | 0 | 7 | `CWizardPage` |
| `CAddWizardSearchResultPage` | `0x0048BA34` | 0 | 8 | `CAddWizardPage, CWizardPage` |
| `CAddWizardSelect` | `0x004974BC` | 0 | 7 | `CAddWizardPage, CWizardPage` |
| `CAddressBookSync` | `0x0049741C` | 0 | 8 | `ISoapAddressBookEvents` |
| `CAdviseObject` | `0x00453EA4` | 0 | 2 | `RefCount` |
| `CAdviseObjectBL@CBLObject` | `0x00453DA0` | 0 | 3 | `CAdviseObjectLock, CAdviseObject, RefCount` |
| `CAdviseObjectLock` | `0x00453E1C` | 0 | 3 | `CAdviseObject, RefCount` |
| `CAdviseObjectSessMgr@?$CSessionManagerInstance@V?$CWinSessionManagerDisp@UIMsgrSessionManager@@@@UIMsgrLock@@UDMsgrSessionManagerEvents@@V?$CSessionInstance@VCWinSessionInstanceDisp@@UIMsgrSession@@UIMsgrLock@@UDMsgrSessionEvents@@@@$0A` | `0x00493F4C` | 0 | 3 | `CAdviseObjectLock, CAdviseObject, RefCount` |
| `CAdviseObject_App@CMessengerAppInst` | `0x00411EE0` | 0 | 3 | `CAdviseObjectLock, CAdviseObject, RefCount` |
| `CAdviseObject_BIM@CMessengerAppInst` | `0x00411F5C` | 0 | 2 | `CAdviseObject, RefCount` |
| `CAdviseObject_MessPri@?$CMessengerPrivateInst@VCMSNMessengerPrivateBase@@UIMSNMsgrLock@@UDMSNMessengerPrivateEvents` | `0x00411A6C` | 0 | 3 | `CAdviseObjectLock, CAdviseObject, RefCount` |
| `CAdviseObject_MessPri@?$CMessengerPrivateInst@VCWinMessengerPrivateBase@@UIMsgrLock@@UDMessengerPrivateEvents` | `0x00411BD0` | 0 | 3 | `CAdviseObjectLock, CAdviseObject, RefCount` |
| `CAlertLineItem` | `0x00494074` | 0 | 42 | `CLineItem` |
| `CAnimatedBMP` | `0x0049F0F4` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CAnimatedBMPSequence` | `0x00473DE8` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CAppSessionHotmail` | `0x0049761C` | 0 | 5 | `CAppSessionWrapper, RefCount, IAppInvite, IUnknown` |
| `CAppSessionWrapper` | `0x0046FDA8` | 0 | 5 | `RefCount, IAppInvite, IUnknown` |
| `CAsyncAnimation` | `0x00441B80` | 0 | 12 | `CAnimatedBMP, CMsgrWnd, CMsgrWndBase` |
| `CBLInstance` | `0x00498340` | 0 | 1 | `RefCount, IMsgrObject3, IMsgrObject2, IMsgrObject` |
| `CBLObject` | `0x00498528` | 0 | 1 | `RefCount, CBaseDispatch, IMsgrObject3, IMsgrObject2` |
| `CBackgroundDownload` | `0x004C6924` | 0 | 2 | `—` |
| `CBanner` | `0x0049F35C` | 0 | 12 | `CMsgrWnd, CMsgrWndBase, IBannerWindow` |
| `CBaseIdleDetect` | `0x0049EF3C` | 0 | 4 | `—` |
| `CBasicIMUser` | `0x00436774` | 0 | 7 | `IUnknown` |
| `CBasicIMUsers` | `0x00490FD8` | 0 | 5 | `IUnknown` |
| `CBitsDownload` | `0x004C695C` | 0 | 4 | `CBackgroundDownload` |
| `CBkgndModeDlg` | `0x00497FC4` | 0 | 1 | `CDialogMsgFilter, CMsgFilter` |
| `CBrowserEvent` | `0x0049F7EC` | 0 | 6 | `—` |
| `CBrowserSite` | `0x0049F7C0` | 0 | 5 | `CPluginSite, RefCount, IOleInPlaceSite, IOleWindow` |
| `CBrowserToolbarParent` | `0x0045F9B4` | 0 | 2 | `—` |
| `CBrowserWindow` | `0x0049F9B0` | 0 | 3 | `COleInPlaceFrame, RefCount, IOleInPlaceFrame, IOleInPlaceUIWindow` |
| `CBuddies` | `0x00498544` | 0 | 1 | `RefCount, CBaseDispatch, IMsgrUsers, IDispatch` |
| `CBuddy` | `0x004A0BF4` | 0 | 1 | `RefCount, CBaseDispatch, IMsgrUserInternal, IMsgrUser2` |
| `CBuddyLineItem` | `0x00498A9C` | 0 | 42 | `CSubLineItem, CLineItem` |
| `CBuddyList` | `0x004A0958` | 0 | 1 | `RefCount` |
| `CButtonMesg` | `0x0042B444` | 0 | 25 | `CSkinButton, CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CCLClassFactory` | `0x00493FE4` | 0 | 6 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, IClassFactory, IUnknown` |
| `CChatBrowser` | `0x004913EC` | 0 | 3 | `CBrowserWindow, COleInPlaceFrame, RefCount, IOleInPlaceFrame` |
| `CChatDataObject` | `0x004498B8` | 0 | 1 | `RefCount, IDataObject, IUnknown` |
| `CColorizer` | `0x004957DC` | 0 | 6 | `CImageProducer` |
| `CComposite` | `0x0045EAB0` | 0 | 6 | `CImageProducer` |
| `CContactPickerImpl` | `0x0049EBE0` | 0 | 4 | `BuddyPicker, CMsgFilter, ?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL` |
| `CCoronaSlider` | `0x00458F6C` | 0 | 12 | `CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CCorpLogoWnd` | `0x00498880` | 0 | 12 | `CMsgrWnd, CMsgrWndBase, IBannerWindow` |
| `CCutout` | `0x00496F94` | 0 | 6 | `CImageProducer` |
| `CDialogMsgFilter` | `0x00497F74` | 0 | 1 | `CMsgFilter` |
| `CDontShowDlg` | `0x0049F04C` | 0 | 1 | `CDialogMsgFilter, CMsgFilter` |
| `CDoubleBufferDC` | `0x0049F0A0` | 0 | 1 | `CMemoryDC, ?$CDCT@$00@WTL` |
| `CDrizzleDownload` | `0x004C6950` | 0 | 7 | `CBackgroundDownload` |
| `CDropDownSkinButton` | `0x004727A4` | 0 | 25 | `CSkinButton, CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CEchoClient` | `0x0049FE4C` | 0 | 11 | `IPortManager, IUnknown, IRTCPortManager, IUnknown` |
| `CEmoticonPopup` | `0x004988C8` | 0 | 12 | `CMsgrWnd, CMsgrWndBase, RefCount` |
| `CEmoticons` | `0x00485938` | 0 | 1 | `RefCount` |
| `CEnumBuddies` | `0x004A093C` | 0 | 1 | `RefCount, IEnumBuddies, IUnknown` |
| `CEnumConnections` | `0x004C6B4C` | 0 | 1 | `RefCount, IEnumConnections, IUnknown` |
| `CEnumGroups` | `0x0043E640` | 0 | 1 | `RefCount, IEnumGroups, IUnknown` |
| `CEnumVARIANT` | `0x00497B90` | 0 | 1 | `RefCount, IEnumVARIANT, IUnknown` |
| `CEventSink` | `0x0049C3E0` | 0 | 1 | `RefCount, DMsgrObjectEvents, IDispatch, IUnknown` |
| `CExchangeSearchItem` | `0x004A0E20` | 0 | 14 | `CSearchItem` |
| `CFTConnection` | `0x0049897C` | 0 | 16 | `CNetConnection, RefCount, CMsgrWndBase` |
| `CFTNet` | `0x00498A44` | 0 | 16 | `CFTConnection, CNetConnection, RefCount, CMsgrWndBase` |
| `CFileTransferStatusBar` | `0x00442DB0` | 0 | 4 | `CBaseStatusBar` |
| `CGenericWnd` | `0x0049F174` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CGroup` | `0x004A0C10` | 0 | 1 | `RefCount, IMsgrGroupInternal, IMsgrGroup, IMsgrUsers` |
| `CGroupLineItem` | `0x0045B354` | 0 | 49 | `CLineItem` |
| `CGroupPredicate` | `0x00494C0C` | 0 | 2 | `CPredicate` |
| `CGroupWrap` | `0x0041179C` | 0 | 5 | `IUnknown` |
| `CGroupWrapMap` | `0x00474C64` | 0 | 4 | `COBLIST` |
| `CGroups` | `0x0043A448` | 0 | 1 | `RefCount, IMsgrGroups, IUnknown` |
| `CGroupsWrap` | `0x004CF494` | 0 | 5 | `IUnknown` |
| `CHiddenWnd` | `0x004857B8` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CHintLineItem` | `0x0049491C` | 0 | 42 | `CSubLineItem, CLineItem` |
| `CHotmailService` | `0x004A0920` | 0 | 1 | `RefCount, CBaseDispatch, IConnectionPointContainer, IUnknown` |
| `CHttp` | `0x00497488` | 0 | 1 | `—` |
| `CIMSessionCollection` | `0x0048F3F8` | 0 | 1 | `RefCount, IMsgrIMSessions, IDispatch, IUnknown` |
| `CIMTasklist` | `0x0049CE4C` | 0 | 17 | `CTaskList, CMsgrWnd, CMsgrWndBase` |
| `CIMUsersCollection` | `0x00498560` | 0 | 1 | `RefCount, IMsgrUsers, IDispatch, IUnknown` |
| `CIMWindowsCollection` | `0x0048E80C` | 0 | 1 | `RefCount, IMessengerIMWindows, IDispatch, IUnknown` |
| `CIMesg` | `0x00498790` | 0 | 1 | `RefCount, IMessengerIMWindow, IDispatch, IUnknown` |
| `CImageProducer` | `0x0042A918` | 0 | 6 | `—` |
| `CImageRenderer` | `0x0042A888` | 0 | 2 | `—` |
| `CInfoBar` | `0x0045E254` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CLastInputInfoIdleDetect` | `0x0049EF94` | 0 | 4 | `CBaseIdleDetect` |
| `CLineItem` | `0x00434A5C` | 0 | 42 | `—` |
| `CLineItemDragObject` | `0x004C4808` | 0 | 1 | `RefCount, IDataObject, IUnknown, IDropSource` |
| `CLockableObject` | `0x00474DB4` | 0 | 4 | `—` |
| `CLogonWindow` | `0x00498FA4` | 0 | 12 | `CMsgrWnd, CMsgrWndBase, CDialogMsgFilter, CMsgFilter` |
| `CMNSConnection` | `0x0046A92C` | 0 | 18 | `CVirtualConn, CNetConnection, RefCount, CMsgrWndBase` |
| `CMNSNet` | `0x004A0AD4` | 0 | 18 | `CMNSConnection, CVirtualConn, CNetConnection, RefCount` |
| `CMSBLApp` | `0x00493340` | 0 | 1 | `RefCount` |
| `CMSBLPlugin` | `0x0049C3C4` | 0 | 1 | `RefCount, IOleObject, IUnknown, IOleInPlaceObject` |
| `CMSBLStatusBar` | `0x00442CE8` | 0 | 4 | `CBaseStatusBar` |
| `CMSBLWindow` | `0x0049C4E8` | 0 | 1 | `CEventSink, RefCount, DMsgrObjectEvents, IDispatch` |
| `CMSNAdviseObject_UA@CMSNMessengerInst` | `0x00452554` | 0 | 3 | `CAdviseObject_UA@CMessengerInst, CAdviseObjectLock, CAdviseObject, RefCount` |
| `CMSNBasicIMUser` | `0x00497994` | 0 | 7 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBasicIMUser, IUnknown` |
| `CMSNBasicIMUsers` | `0x00490ED8` | 0 | 5 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBasicIMUsers, IUnknown` |
| `CMSNGroupWrap` | `0x004C48B0` | 0 | 67 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CGroupWrap` |
| `CMSNGroupsWrap` | `0x004C40D4` | 0 | 5 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CGroupsWrap` |
| `CMSNGroupsWrapRO` | `0x004A1094` | 0 | 5 | `CMSNGroupsWrap, ?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch` |
| `CMSNMessengerInst` | `0x0049A224` | 0 | 21 | `CMessengerInst, CUIInstance, CBaseDispatch, IConnectionPointContainer` |
| `CMSNMessengerPrivateBase` | `0x00491FBC` | 0 | 20 | `CUIInstance, CBaseDispatch, IConnectionPointContainer, IUnknown` |
| `CMSNServiceWrap` | `0x0049C984` | 0 | 6 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CServiceWrap` |
| `CMSNServiceWraps` | `0x004918B0` | 0 | 5 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CServiceWraps` |
| `CMSNSessMgrSink` | `0x004919FC` | 0 | 9 | `?$CSessMgrSink@VCMSNSessMgrSink@@UDMSNMsgrSessionManagerEvents@@$1?_GUID_390fa3c0_b87c_40dd_b3db_a88f5749b986@@3U__s_GUID@@B, ?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CSink` |
| `CMSNTodayWin` | `0x0045F814` | 0 | 3 | `CBrowserWindow, COleInPlaceFrame, RefCount, IOleInPlaceFrame` |
| `CMailLineItem` | `0x0042E10C` | 0 | 42 | `CLineItem` |
| `CMainTaskList` | `0x00497384` | 0 | 17 | `CTaskList, CMsgrWnd, CMsgrWndBase` |
| `CMediaSessionManager` | `0x0049E4F8` | 0 | 1 | `CVoiceEventSink, CEventSink, RefCount, DMsgrObjectEvents` |
| `CMessengerAppInst` | `0x0049DFBC` | 0 | 20 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CUIInstance, CBaseDispatch` |
| `CMessengerInst` | `0x004991CC` | 0 | 21 | `CUIInstance, CBaseDispatch, IConnectionPointContainer, IUnknown` |
| `CMessengerModule` | `0x00473BD0` | 0 | 7 | `?$CAtlExeModuleT@VCMessengerModule@@@ATL, ?$CAtlModuleT@VCMessengerModule@@@ATL, CAtlModule@ATL, _ATL_MODULE70@ATL` |
| `CMessengerPrivateBase` | `0x004C4C68` | 0 | 23 | `—` |
| `CMsgFilter` | `0x00497F28` | 0 | 1 | `—` |
| `CMsgrHost` | `0x004C69D8` | 0 | 5 | `CBaseDispatch, RefCount, IMsgrHost, IDispatch` |
| `CMsgrPassportClient` | `0x004C69E0` | 0 | 3 | `CBaseDispatch, RefCount, IMsgrPassportClient, IDispatch` |
| `CMsgrWnd` | `0x00428684` | 0 | 12 | `CMsgrWndBase` |
| `CMsgrWndBase` | `0x004286F8` | 0 | 6 | `—` |
| `CMsgsSignOnDlg` | `0x0049D864` | 0 | 4 | `CSignOnDlg, RefCount` |
| `CMsidleIdleDetect` | `0x004C693C` | 0 | 12 | `CBaseIdleDetect` |
| `CMyPane` | `0x0049C504` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CNATMgr` | `0x0049FBE4` | 0 | 1 | `RefCount, CMsgrWndBase` |
| `CNetConnection` | `0x0049FC68` | 0 | 12 | `RefCount, CMsgrWndBase` |
| `COBLIST` | `0x00493554` | 0 | 4 | `—` |
| `CObjectSite` | `0x0046E004` | 0 | 2 | `—` |
| `COleInPlaceFrame` | `0x0049F2D0` | 0 | 1 | `RefCount, IOleInPlaceFrame, IOleInPlaceUIWindow, IOleWindow` |
| `COptionsAccountsDlg` | `0x0040C148` | 0 | 5 | `COptionsPage` |
| `COptionsConnectionDlg` | `0x0040C1D0` | 0 | 5 | `COptionsPage` |
| `COptionsMessageDlg` | `0x0040C06C` | 0 | 5 | `COptionsPage` |
| `COptionsPage` | `0x00473024` | 0 | 5 | `—` |
| `COptionsPersonalDlg` | `0x00472F94` | 0 | 5 | `COptionsPage` |
| `COptionsPrivacyDlg` | `0x00497110` | 0 | 5 | `COptionsPage, CEventSink, RefCount, DMsgrObjectEvents` |
| `COptionsReverseDlg` | `0x004A13A0` | 0 | 1 | `CEventSink, RefCount, DMsgrObjectEvents, IDispatch` |
| `CPNGImageProducer` | `0x0043A55C` | 0 | 6 | `CImageProducer` |
| `CPNGSkinButton` | `0x00428244` | 0 | 25 | `CSkinButton, CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CPNGSkinCheckBox` | `0x0042815C` | 0 | 25 | `CPNGSkinButton, CSkinButton, CGenericWnd, CMsgrWnd` |
| `CParentVideoWnd` | `0x00495470` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CParentalRequest` | `0x004C6208` | 0 | 3 | `CRequestEventSink, RefCount, IPCRequestLineCallback, IUnknown` |
| `CPassportLogin` | `0x00494B30` | 0 | 6 | `CMsgrWndBase` |
| `CPhoneBrowser` | `0x00491224` | 0 | 3 | `CBrowserWindow, COleInPlaceFrame, RefCount, IOleInPlaceFrame` |
| `CPhoneControl` | `0x004A02B4` | 0 | 1 | `CVoiceEventSink, CEventSink, RefCount, DMsgrObjectEvents` |
| `CPhoneInfoPane` | `0x004A0500` | 0 | 1 | `COleInPlaceFrame, RefCount, IOleInPlaceFrame, IOleInPlaceUIWindow` |
| `CPhoneKeypad` | `0x004959A0` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CPhoneNumberCtryCode` | `0x004729BC` | 0 | 15 | `CSkinComboBox, CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CPhoneNumberDisplay` | `0x00495B20` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CPhoneNumberMRU` | `0x0048688C` | 0 | 15 | `CSkinComboBox, CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CPhoneNumberParent` | `0x00465AEC` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CPhoneWnd` | `0x004A03C0` | 0 | 1 | `RefCount, IBannerParent, CMsgFilter, CMsgrWnd` |
| `CPlatformGroupLineItem` | `0x00490D44` | 0 | 49 | `CPlatformLineItem, CGroupLineItem, CLineItem` |
| `CPlatformLineItem` | `0x0045B20C` | 0 | 49 | `CGroupLineItem, CLineItem` |
| `CPlatformServiceLineItem` | `0x00498C4C` | 0 | 49 | `CPlatformLineItem, CGroupLineItem, CLineItem` |
| `CPluginHost` | `0x0049C708` | 0 | 1 | `COleInPlaceFrame, RefCount, IOleInPlaceFrame, IOleInPlaceUIWindow` |
| `CPluginSite` | `0x0049F578` | 0 | 5 | `RefCount, IOleInPlaceSite, IOleWindow, IUnknown` |
| `CPopupMsg` | `0x0049C780` | 0 | 12 | `CMsgrWnd, CMsgrWndBase, CDialogMsgFilter, CMsgFilter` |
| `CPredicate` | `0x0045C894` | 0 | 2 | `—` |
| `CRLPromptDlg` | `0x004A1498` | 0 | 1 | `CEventSink, RefCount, DMsgrObjectEvents, IDispatch` |
| `CRTCSearchItem` | `0x004A0FA8` | 0 | 14 | `CSearchItem` |
| `CRequestEventSink` | `0x004C610C` | 0 | 1 | `RefCount, IPCRequestLineCallback, IUnknown` |
| `CRequestLine` | `0x004C6210` | 0 | 1 | `CRequestEventSink, RefCount, IPCRequestLineCallback, IUnknown` |
| `CSBControl` | `0x0049CFAC` | 0 | 22 | `CMsgrWnd, CMsgrWndBase, ISBControl, IUnknown` |
| `CSBControlAudio` | `0x0049D694` | 0 | 22 | `CSBControlRTC, CSBControl, CMsgrWnd, CMsgrWndBase` |
| `CSBControlPage` | `0x0049D394` | 0 | 22 | `CSBControl, CMsgrWnd, CMsgrWndBase, ISBControl` |
| `CSBControlRTC` | `0x0049D0A4` | 0 | 22 | `CSBControl, CMsgrWnd, CMsgrWndBase, ISBControl` |
| `CSBControlT120` | `0x0049D7F4` | 0 | 22 | `CSBControlRTC, CSBControl, CMsgrWnd, CMsgrWndBase` |
| `CSBControlTList` | `0x0049D4F4` | 0 | 22 | `CSBControl, CMsgrWnd, CMsgrWndBase, ISBControl` |
| `CSBControlVideo` | `0x0049D21C` | 0 | 22 | `CSBControlRTC, CSBControl, CMsgrWnd, CMsgrWndBase` |
| `CSIPClient` | `0x0049FD1C` | 0 | 34 | `CVoiceSPWrapper, RefCount, IRTCEventNotification, IUnknown` |
| `CSMgrSinkAmunVoice` | `0x004C5DA4` | 0 | 1 | `RefCount, CSessionMgrSink, IUnknown, ISMgrSinkAmunVoice` |
| `CSMgrSinkImpl` | `0x0049DA48` | 0 | 1 | `RefCount, ?$TEventSink@VCSMgrSinkImpl, IDispatch, IUnknown` |
| `CSPEntry` | `0x0049835C` | 0 | 1 | `RefCount, DMsgrObjectEvents, IDispatch, IUnknown` |
| `CSWBNet` | `0x004A09DC` | 0 | 18 | `CMNSConnection, CVirtualConn, CNetConnection, RefCount` |
| `CSafeDispatch` | `0x004C5A7C` | 0 | 75 | `RefCount, IDispatch, IUnknown` |
| `CSafeScriptBase` | `0x00498FEC` | 0 | 2 | `—` |
| `CSafeService` | `0x00411C74` | 0 | 1 | `CSafeDispatch, RefCount, IDispatch, IUnknown` |
| `CSafeServices` | `0x00492628` | 0 | 1 | `CSafeDispatch, RefCount, IDispatch, IUnknown` |
| `CSafeUser` | `0x0049288C` | 0 | 1 | `CSafeDispatch, RefCount, IDispatch, IUnknown` |
| `CSafeUsers` | `0x004927A0` | 0 | 1 | `CSafeDispatch, RefCount, IDispatch, IUnknown` |
| `CSearchItem` | `0x004412F0` | 0 | 14 | `—` |
| `CSensDetect` | `0x0048E780` | 0 | 1 | `RefCount, ISensNetwork, IDispatch, IUnknown` |
| `CServicePredicate` | `0x004C5A6C` | 0 | 2 | `CPredicate` |
| `CServiceWrap` | `0x00411CF8` | 0 | 6 | `IUnknown` |
| `CServiceWrapMap` | `0x00474BB8` | 0 | 4 | `COBLIST` |
| `CServiceWraps` | `0x00411D70` | 0 | 5 | `IUnknown` |
| `CServices` | `0x0049C838` | 0 | 1 | `RefCount, CBaseCollection, CBaseDispatch, IMsgrServices` |
| `CSessMgrImpl` | `0x0049CBA4` | 0 | 1 | `RefCount, CSessionManager, IUnknown` |
| `CSessSinkImpl` | `0x0049CCC8` | 0 | 9 | `RefCount, ?$TEventSink@VCSessSinkImpl, IDispatch, IUnknown` |
| `CSession` | `0x0049B854` | 0 | 14 | `IUnknown` |
| `CSessionImpl` | `0x0049CB1C` | 0 | 1 | `RefCount, CSession, IUnknown` |
| `CSessionInstanceBase` | `0x0046DFB0` | 0 | 2 | `—` |
| `CSessionInstanceWin` | `0x004908C4` | 0 | 2 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CObjectSite` |
| `CSessionManager` | `0x0049903C` | 0 | 6 | `IUnknown` |
| `CSessionManagerInstanceBase` | `0x004993FC` | 0 | 1 | `—` |
| `CSessionManagerWinInst` | `0x004C5EA4` | 0 | 118 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CObjectSite` |
| `CSessionMgrSink` | `0x0049D8C4` | 0 | 8 | `IUnknown` |
| `CSessionOBLIST` | `0x0049345C` | 0 | 4 | `COBLIST` |
| `CSessionSink` | `0x0049CBC0` | 0 | 7 | `IUnknown` |
| `CSidebar` | `0x00495D54` | 0 | 12 | `CMsgrWnd, CMsgrWndBase, ISBControlParentRTC, ISBControlParent` |
| `CSignOnDlg` | `0x0046A440` | 0 | 4 | `RefCount` |
| `CSink` | `0x00411FF4` | 0 | 9 | `IDispatch, IUnknown` |
| `CSkinButton` | `0x0049F1DC` | 0 | 25 | `CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CSkinButtonGradBkgnd` | `0x0045DF9C` | 0 | 25 | `CSkinButton, CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CSkinButtonGradSep` | `0x0045DEB4` | 0 | 25 | `CSkinButtonGradBkgnd, CSkinButton, CGenericWnd, CMsgrWnd` |
| `CSkinButtonTextLink` | `0x00484FFC` | 0 | 25 | `CSkinButton, CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CSkinComboBox` | `0x00472A74` | 0 | 15 | `CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CSoap` | `0x0046D418` | 0 | 1 | `CHttp` |
| `CSoapAddressBook` | `0x0049FBC8` | 0 | 1 | `RefCount, CSoap, CHttp, ISoapEvents` |
| `CSolidComposite` | `0x0043649C` | 0 | 6 | `CImageProducer` |
| `CSqmSession` | `0x00495DD0` | 0 | 1 | `RefCount` |
| `CStateGroupLineItem` | `0x0044C70C` | 0 | 49 | `CGroupLineItem, CLineItem` |
| `CStatePredicate` | `0x0045CB10` | 0 | 2 | `CPredicate` |
| `CStatusButton` | `0x004726C4` | 0 | 25 | `CDropDownSkinButton, CSkinButton, CGenericWnd, CMsgrWnd` |
| `CSubLineItem` | `0x00434904` | 0 | 42 | `CLineItem` |
| `CTLEAddContact` | `0x004944B0` | 0 | 8 | `CTaskListEntry` |
| `CTLEAddContactToIM` | `0x00409CFC` | 0 | 8 | `CTaskListEntry` |
| `CTLEAddGroup` | `0x0042E484` | 0 | 8 | `CTaskListEntry` |
| `CTLEAddressBook` | `0x0046B57C` | 0 | 8 | `CTaskListEntry` |
| `CTLEAppInvite` | `0x00411E50` | 0 | 8 | `CTaskListEntry` |
| `CTLEAppSharing` | `0x00404564` | 0 | 8 | `CTaskListEntry` |
| `CTLEBuddyBrowse` | `0x00404444` | 0 | 8 | `CTaskListEntry` |
| `CTLEChat` | `0x0047289C` | 0 | 8 | `CTaskListEntry` |
| `CTLEPage` | `0x004945EC` | 0 | 8 | `CTaskListEntry` |
| `CTLEPhone` | `0x00439320` | 0 | 8 | `CTaskListEntry` |
| `CTLERemoteAssistance` | `0x004044D4` | 0 | 8 | `CTaskListEntry` |
| `CTLESearch` | `0x00404204` | 0 | 8 | `CTaskListEntry` |
| `CTLESendFile` | `0x00404174` | 0 | 8 | `CTaskListEntry` |
| `CTLESendMail` | `0x004043B4` | 0 | 8 | `CTaskListEntry` |
| `CTLESendMessage` | `0x00494558` | 0 | 8 | `CTaskListEntry` |
| `CTLEVideo` | `0x00404324` | 0 | 8 | `CTaskListEntry` |
| `CTLEVoice` | `0x00404294` | 0 | 8 | `CTaskListEntry` |
| `CTLEWhiteboard` | `0x004795F8` | 0 | 8 | `CTaskListEntry` |
| `CTabComposite` | `0x0043A7A0` | 0 | 6 | `CImageProducer` |
| `CTaskList` | `0x0049DA64` | 0 | 17 | `CMsgrWnd, CMsgrWndBase` |
| `CTaskListEntry` | `0x00439A58` | 0 | 8 | `—` |
| `CTaskbar` | `0x0049DB2C` | 0 | 1 | `CEventSink, RefCount, DMsgrObjectEvents, IDispatch` |
| `CTextLinkButton` | `0x00465B8C` | 0 | 25 | `CSkinButton, CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CTransEdit` | `0x0045E2F4` | 0 | 12 | `CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CTransStatic` | `0x004880F0` | 0 | 12 | `CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `CTruePredicate` | `0x004941AC` | 0 | 2 | `CPredicate` |
| `CUIInstance` | `0x00499754` | 0 | 20 | `CBaseDispatch, IConnectionPointContainer, IUnknown, IConnectionPoint` |
| `CUIManager` | `0x0049DC50` | 0 | 1 | `CEventSink, RefCount, DMsgrObjectEvents, IDispatch` |
| `CUIObject` | `0x00477320` | 0 | 1 | `RefCount` |
| `CVSSinkImpl` | `0x0049CDB8` | 0 | 9 | `CSessSinkImpl, RefCount, ?$TEventSink@VCSessSinkImpl, IDispatch` |
| `CVideoOptWnd` | `0x004887E8` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CVideoWnd` | `0x00455910` | 0 | 12 | `CMsgrWnd, CMsgrWndBase` |
| `CVirtualConn` | `0x004A0C9C` | 0 | 16 | `CNetConnection, RefCount, CMsgrWndBase` |
| `CVoiceEventSink` | `0x0049E5E4` | 0 | 1 | `CEventSink, RefCount, DMsgrObjectEvents, IDispatch` |
| `CVoiceSP` | `0x0049FF5C` | 0 | 1 | `RefCount, IMsgrVoice, IUnknown, IConnectionPoint` |
| `CVoiceSPWrapper` | `0x0048EC3C` | 0 | 34 | `RefCount` |
| `CVoiceSessionAmun` | `0x004C3F5C` | 0 | 5 | `CAppSessionWrapper, RefCount, IAppInvite, IUnknown` |
| `CVoiceSessionHotmail` | `0x00497744` | 0 | 5 | `CAppSessionHotmail, CAppSessionWrapper, RefCount, IAppInvite` |
| `CWebScriptManager` | `0x004C69E8` | 0 | 1 | `CBaseDispatch, RefCount, IMsgrWebScriptManager, IDispatch` |
| `CWhistlerSignOnDlg` | `0x0046A37C` | 0 | 4 | `CSignOnDlg, RefCount` |
| `CWinAdviseObject_UA@CWinMessengerInst` | `0x004525E8` | 0 | 3 | `CAdviseObject_UA@CMessengerInst, CAdviseObjectLock, CAdviseObject, RefCount` |
| `CWinBasicIMUser` | `0x00497AEC` | 0 | 7 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CBasicIMUser` |
| `CWinBasicIMUsers` | `0x00490BD4` | 0 | 5 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CBasicIMUsers` |
| `CWinGroupWrap` | `0x004C4880` | 0 | 79 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CGroupWrap` |
| `CWinGroupsWrap` | `0x004C40A4` | 0 | 17 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CGroupsWrap` |
| `CWinGroupsWrapRO` | `0x004CF564` | 0 | 5 | `CWinGroupsWrap, ?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch` |
| `CWinMessengerInst` | `0x00499FAC` | 0 | 21 | `CMessengerInst, CUIInstance, CBaseDispatch, IConnectionPointContainer` |
| `CWinMessengerPrivateBase` | `0x00491D0C` | 0 | 20 | `CUIInstance, CBaseDispatch, IConnectionPointContainer, IUnknown` |
| `CWinServiceWrap` | `0x0049C854` | 0 | 6 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CServiceWrap` |
| `CWinServiceWraps` | `0x004EE2C8` | 0 | 5 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CBaseDispatch, CServiceWraps` |
| `CWinSessMgrSink` | `0x00491B3C` | 0 | 9 | `?$CSessMgrSink@VCWinSessMgrSink@@UDMsgrSessionManagerEvents@@$1?_GUID_52ac8b62_8f88_46ca_902a_1f9106b0a9f4@@3U__s_GUID@@B, ?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CSink` |
| `CWizardPage` | `0x00457074` | 0 | 6 | `—` |
| `CWndViewportImageProducer` | `0x004942E8` | 0 | 6 | `CImageProducer` |
| `CWndViewportImageRenderer` | `0x0049F27C` | 0 | 2 | `CImageRenderer` |
| `CWrapMap` | `0x00474B1C` | 0 | 4 | `COBLIST` |
| `DialHangupButton` | `0x0041E3DC` | 0 | 25 | `CSkinButton, CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `DialerButtonEntry` | `0x00495A44` | 0 | 25 | `CSkinButton, CGenericWnd, CMsgrWnd, CMsgrWndBase` |
| `IAppInvite` | `0x0046E3DC` | 0 | 20 | `IUnknown` |
| `IAppSessionSink` | `0x00497770` | 0 | 11 | `IUnknown` |
| `IAppSessionUI` | `0x00455620` | 0 | 10 | `—` |
| `IBannerWindow` | `0x004987AC` | 0 | 7 | `—` |
| `IBuddyPickerEvent` | `0x00493B9C` | 0 | 1 | `—` |
| `ILogonWindowParent` | `0x004781E0` | 0 | 4 | `—` |
| `IPhoneControl` | `0x0046CB0C` | 0 | 9 | `—` |
| `IPhoneControlParent` | `0x0046C904` | 0 | 3 | `—` |
| `IPluginSiteParent` | `0x0049C584` | 0 | 5 | `IUnknown` |
| `IRelayOut` | `0x0049C190` | 0 | 1 | `—` |
| `ISBControl` | `0x00445AB4` | 0 | 20 | `IUnknown` |
| `ISBControlPage` | `0x00485AAC` | 0 | 6 | `IUnknown` |
| `ISBControlParentRTC` | `0x00495594` | 0 | 13 | `ISBControlParent` |
| `ISBControlRTC` | `0x004458C4` | 0 | 6 | `IUnknown` |
| `ISMgrSinkAmunVoice` | `0x004F26FC` | 0 | 5 | `—` |
| `ISoapAddressBookEvents` | `0x0048B6A0` | 0 | 8 | `—` |
| `ISoapEvents` | `0x0046D37C` | 0 | 1 | `—` |
| `IVoiceControlsParent` | `0x0049CDF4` | 0 | 3 | `—` |
| `RefCount` | `0x00421FCC` | 0 | 1 | `—` |
| `VoiceControls` | `0x004A010C` | 0 | 1 | `CVoiceEventSink, CEventSink, RefCount, DMsgrObjectEvents` |
| `type_info` | `0x00412094` | 0 | 1 | `—` |

## msgsc.dll (5.0.0540) (`69` TypeDescriptors, `110` VTables, `31` unique classes)

| Class | Primary VTable VA | Offset | Methods | Base Classes |
|---|---|---:|---:|---|
| `?$CSetting@K` | `0x69005810` | 0 | 1 | `—` |
| `CCLClassFactory` | `0x6900159C` | 0 | 1 | `RefCount, IClassFactory, IUnknown` |
| `CComModule@ATL` | `0x69001F58` | 0 | 9 | `?$CAtlModuleT@VCComModule@ATL@@@ATL, CAtlModule@ATL, _ATL_MODULE70@ATL` |
| `CContactsPickerImplC` | `0x69002C10` | 0 | 1 | `RefCount, IConnectionPointContainer, IUnknown, IConnectionPoint` |
| `CConversationWndWrapper` | `0x690022A4` | 0 | 1 | `CWindowWrapper, RefCount, IMessengerWindow, IDispatch` |
| `CLockSink` | `0x69002D48` | 0 | 20 | `?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CSink, IDispatch` |
| `CMSNBLInstance` | `0x69002474` | 0 | 8 | `RefCount, IMSNMsgrLock, IUnknown, IConnectionPointContainer` |
| `CMSNConversationWndWrapper` | `0x690025DC` | 0 | 1 | `CMSNWindowWrapper, RefCount, IMSNMessengerWindow, IDispatch` |
| `CMSNMessengerAppInstance` | `0x69002734` | 0 | 51 | `RefCount, IMSNMsgrLock, IUnknown, IMSNMessengerApp2` |
| `CMSNMessengerInst` | `0x69002B08` | 0 | 1 | `CMSNMessengerUAInstance, RefCount, IDispatch, IUnknown` |
| `CMSNMessengerPrivateInst` | `0x69002968` | 0 | 1 | `CMSNMessengerUAInstance, RefCount, IDispatch, IUnknown` |
| `CMSNMessengerUAInstance` | `0x690027FC` | 0 | 1 | `RefCount, IDispatch, IUnknown, IConnectionPointContainer` |
| `CMSNWindowWrapper` | `0x69002514` | 0 | 26 | `RefCount, IMSNMessengerWindow, IDispatch, IUnknown` |
| `CMSNWrapMap` | `0x69002490` | 0 | 1 | `RefCount, COBLIST` |
| `CMessengerHotmailImplC` | `0x69002D0C` | 0 | 35 | `RefCount, CBaseDispatch, CObjectSite, IObjectWithSite` |
| `CMessengerInst` | `0x69001A0C` | 0 | 1 | `CMessengerUAInstance, RefCount, IDispatch, IUnknown` |
| `CMessengerPrivateInst` | `0x69001888` | 0 | 1 | `CMessengerUAInstance, RefCount, IDispatch, IUnknown` |
| `CMessengerSink` | `0x69002DBC` | 0 | 19 | `CLockSink, ?$CComObjectRootEx@VCComSingleThreadModel@ATL@@@ATL, CComObjectRootBase@ATL, CSink` |
| `CMessengerUAInstance` | `0x6900170C` | 0 | 1 | `RefCount, IDispatch, IUnknown, IConnectionPointContainer` |
| `CMsgsHotTypeInfo` | `0x69002C90` | 0 | 1 | `CTypeInfo` |
| `COBLIST` | `0x69002140` | 0 | 11 | `—` |
| `CObjectSite` | `0x69002C7C` | 0 | 6 | `—` |
| `CRegObject@ATL` | `0x69001FC4` | 0 | 5 | `IRegistrarBase, IUnknown` |
| `CSink` | `0x69002D20` | 0 | 30 | `IDispatch, IUnknown` |
| `CTypeInfo` | `0x69002C88` | 0 | 3 | `—` |
| `CWindowWrapper` | `0x690021DC` | 0 | 26 | `RefCount, IMessengerWindow, IDispatch, IUnknown` |
| `CWrapMap` | `0x69002168` | 0 | 1 | `RefCount, COBLIST` |
| `RefCount` | `0x6900400C` | 0 | 5 | `—` |
| `type_info` | `0x69002FD8` | 0 | 1 | `—` |
