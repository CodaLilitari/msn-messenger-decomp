#pragma once

#include <cstdint>

// Reconstructed from msnmsgr.exe 5.0.0540 embedded COM TypeLibs:
//   TypeLib #1 (11,740 B): MessengerPriv (IMessengerPrivate, IMsgrSessionManager, IMsgrSession)
//   TypeLib #2 (24,124 B): MessengerAPI  (IMessenger, IMessenger2, IMessenger3, MISTATUS, MOPT_*)
//   TypeLib #3 ( 2,736 B): MsgrHost      (IMsgrHost, IMsgrPassportClient, IMsgrWebScriptManager)

namespace msn::com {

enum MISTATUS : int32_t {
    MISTATUS_UNKNOWN                           = 0x0000,
    MISTATUS_OFFLINE                           = 0x0001,
    MISTATUS_ONLINE                            = 0x0002,
    MISTATUS_INVISIBLE                         = 0x0006,
    MISTATUS_BUSY                              = 0x000A,
    MISTATUS_BE_RIGHT_BACK                     = 0x000E,
    MISTATUS_IDLE                              = 0x0012,
    MISTATUS_AWAY                              = 0x0022,
    MISTATUS_ON_THE_PHONE                      = 0x0032,
    MISTATUS_OUT_TO_LUNCH                      = 0x0042,
    MISTATUS_LOCAL_FINDING_SERVER              = 0x0100,
    MISTATUS_LOCAL_CONNECTING_TO_SERVER        = 0x0200,
    MISTATUS_LOCAL_SYNCHRONIZING_WITH_SERVER   = 0x0300,
    MISTATUS_LOCAL_DISCONNECTING_FROM_SERVER   = 0x0400,
};

enum MOPT_PAGE : int32_t {
    MOPT_GENERAL_PAGE     = 0,
    MOPT_PRIVACY_PAGE     = 1,
    MOPT_EXCHANGE_PAGE    = 2,
    MOPT_ACCOUNTS_PAGE    = 3,
    MOPT_CONNECTION_PAGE  = 4,
    MOPT_PREFERENCES_PAGE = 5,
    MOPT_SERVICES_PAGE    = 6,
    MOPT_PHONE_PAGE       = 7,
};

enum LOCK_STATUS : int32_t {
    LOCK_NOTINITIALIZED = 0x0001,
    LOCK_INITIALIZED    = 0x0002,
    LOCK_PENDINGRESULT  = 0x0003,
    LOCK_UNLOCKFAILED   = 0x0004,
    LOCK_UNLOCKED       = 0x0005,
    LOCK_DISABLED       = 0x0006,
};

enum SESSION_STATE : int32_t {
    SS_UNKNOWN    = 0,
    SS_READY      = 1,
    SS_INVITATION = 2,
    SS_ACCEPTED   = 3,
    SS_CONNECTED  = 4,
    SS_CANCELLED  = 5,
    SS_DECLINED   = 6,
    SS_TERMINATED = 7,
};

inline const char *mistatus_to_msnp8_code(MISTATUS st) {
    switch (st) {
        case MISTATUS_ONLINE:        return "NLN";
        case MISTATUS_BUSY:          return "BSY";
        case MISTATUS_IDLE:          return "IDL";
        case MISTATUS_BE_RIGHT_BACK: return "BRB";
        case MISTATUS_AWAY:          return "AWY";
        case MISTATUS_ON_THE_PHONE:  return "PHN";
        case MISTATUS_OUT_TO_LUNCH:  return "LUN";
        case MISTATUS_INVISIBLE:     return "HDN";
        default:                     return "FLN";
    }
}

} // namespace msn::com
