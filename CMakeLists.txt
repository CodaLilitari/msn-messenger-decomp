cmake_minimum_required(VERSION 3.18)
project(msn_messenger_decomp VERSION 5.0.0540 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(MSN_CORE_SOURCES
    src/net/msnp8_parser.cpp
    src/net/md5.cpp
    src/net/passport_twn.cpp
    src/net/msnftp.cpp
    src/net/mns_session.cpp
    src/core/bl_object.cpp
    src/core/emoticons.cpp
)
if(WIN32)
    list(APPEND MSN_CORE_SOURCES src/net/win32_passport_http.cpp)
endif()

add_library(msn_msnp8 STATIC ${MSN_CORE_SOURCES})
target_include_directories(msn_msnp8 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src/net
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
)
if(WIN32)
    target_link_libraries(msn_msnp8 PUBLIC ws2_32 winhttp)
endif()

if(WIN32)
    set(MSN_WIN32_LINK_FLAGS "")
    if(MINGW)
        # Produce 100% standalone Win32 binaries (zero external libgcc/libstdc++/winpthread DLLs)
        set(MSN_WIN32_LINK_FLAGS "-static-libgcc" "-static-libstdc++" "-Wl,-Bstatic" "-lwinpthread" "-Wl,-Bdynamic")
    endif()

    # 100% decompiled dgstub (msmsgs.exe -> CreateProcessA("msnmsgr.exe", ...))
    add_executable(msmsgs WIN32
        src/dgstub/msmsgs.cpp
        src/dgstub/msmsgs.rc
    )
    target_link_options(msmsgs PRIVATE ${MSN_WIN32_LINK_FLAGS})

    # Decompiled msgsc.dll (COM Automation wrapper DLL, 2/2 exact export parity)
    add_library(msgsc SHARED
        src/msgsc/msgsc.cpp
        src/msgsc/msgsc.def
        src/msgsc/msgsc.rc
    )
    set_target_properties(msgsc PROPERTIES PREFIX "")
    target_include_directories(msgsc PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(msgsc PRIVATE ole32 uuid)
    if(MINGW)
        target_link_options(msgsc PRIVATE "-Wl,--enable-stdcall-fixup" ${MSN_WIN32_LINK_FLAGS})
    endif()

    # Modernized MSN Messenger 5.0 client (msnmsgr.exe)
    add_executable(msnmsgr WIN32
        src/client/main.cpp
        src/client/msnmsgr.rc
    )
    target_include_directories(msnmsgr PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(msnmsgr PRIVATE msn_msnp8 ws2_32 winhttp comctl32 advapi32 user32 gdi32 shell32 ole32)
    target_link_options(msnmsgr PRIVATE ${MSN_WIN32_LINK_FLAGS})
else()
    enable_testing()
    find_package(Threads REQUIRED)

    # Portable MSNP8 CLI client for Escargot / LAN servers
    add_executable(msn5_cli src/cli/msn5_cli.cpp)
    target_link_libraries(msn5_cli PRIVATE msn_msnp8)

    add_executable(test_msnp8 tests/test_msnp8.cpp)
    target_link_libraries(test_msnp8 PRIVATE msn_msnp8 Threads::Threads)
    add_test(NAME test_msnp8 COMMAND test_msnp8)
endif()
