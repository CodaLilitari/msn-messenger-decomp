cmake_minimum_required(VERSION 3.18)
project(msn_messenger_decomp VERSION 5.0.0540 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(MSN_CORE_SOURCES
    src/net/msnp8_parser.cpp
    src/net/md5.cpp
    src/net/msnp_chl.cpp
    src/net/msn_object.cpp
    src/net/msnslp_p2p.cpp
    src/net/msnp_modern.cpp
    src/net/passport_twn.cpp
    src/net/passport_http.cpp
    src/net/msnftp.cpp
    src/net/tcp_stream.cpp
    src/net/mns_session.cpp
    src/net/message_text.cpp
    src/net/live_client.cpp
    src/core/bl_object.cpp
    src/core/emoticons.cpp
)

add_library(msn_msnp8 STATIC ${MSN_CORE_SOURCES})
target_include_directories(msn_msnp8 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src/net
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
)
find_package(Threads REQUIRED)
target_link_libraries(msn_msnp8 PUBLIC Threads::Threads)
if(WIN32)
    target_link_libraries(msn_msnp8 PUBLIC ws2_32 winhttp)
endif()

if(WIN32)
    set(MSN_WIN32_LINK_FLAGS "")
    if(MINGW)
        # Produce 100% standalone Win32 binaries (zero external libgcc/libstdc++/winpthread DLLs)
        set(MSN_WIN32_LINK_FLAGS "-static-libgcc" "-static-libstdc++" "-Wl,-Bstatic" "-lwinpthread" "-Wl,-Bdynamic")
    endif()

    # The launcher msmsgs.exe, which starts msnmsgr.exe
    add_executable(msmsgs WIN32
        src/dgstub/msmsgs.cpp
        src/dgstub/msmsgs.rc
    )
    target_link_options(msmsgs PRIVATE ${MSN_WIN32_LINK_FLAGS})

    # msgsc.dll: both exports and the nine class IDs. The automation objects are not rebuilt.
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

    # MSN Messenger 5.0
    add_executable(msnmsgr WIN32
        src/client/main.cpp
        src/client/msnmsgr.rc
    )
    target_include_directories(msnmsgr PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(msnmsgr PRIVATE msn_msnp8 ws2_32 winhttp comctl32 comdlg32 advapi32 user32 gdi32 shell32 ole32 gdiplus)
    target_link_options(msnmsgr PRIVATE ${MSN_WIN32_LINK_FLAGS})

    # Placeholders with the export tables of four later libraries
    foreach(dll_spec
        "psmsong;src/psmsong/psmsong.cpp;src/psmsong/psmsong.def"
        "msgrapp;src/msgrapp/msgrapp.cpp;src/msgrapp/msgrapp.def"
        "transp;src/transp/transp.cpp;src/transp/transp.def"
        "presim;src/presim/presim.cpp;src/presim/presim.def"
    )
        list(GET dll_spec 0 _tname)
        list(GET dll_spec 1 _tsrc)
        list(GET dll_spec 2 _tdef)
        add_library(${_tname} SHARED ${_tsrc} ${_tdef})
        set_target_properties(${_tname} PROPERTIES PREFIX "")
        target_link_libraries(${_tname} PRIVATE msn_msnp8 ole32 uuid)
        if(MINGW)
            target_link_options(${_tname} PRIVATE "-Wl,--enable-stdcall-fixup" ${MSN_WIN32_LINK_FLAGS})
        endif()
    endforeach()

    # The later desktops, one source for four releases
    foreach(era_spec
        "msn62;62"
        "msn75;75"
        "wlm85;85"
        "wlm2009;2009"
    )
        list(GET era_spec 0 _ename)
        list(GET era_spec 1 _ecode)
        add_executable(${_ename} WIN32 src/client/multi_era_ui.cpp)
        target_compile_definitions(${_ename} PRIVATE MSN_TARGET_ERA=${_ecode})
        target_link_libraries(${_ename} PRIVATE msn_msnp8 ws2_32 winhttp comctl32 comdlg32 advapi32 user32 gdi32 shell32 ole32 gdiplus)
        target_link_options(${_ename} PRIVATE ${MSN_WIN32_LINK_FLAGS})
    endforeach()
else()
    enable_testing()

    # Portable MSNP8 CLI client for Escargot / LAN servers
    add_executable(msn5_cli src/cli/msn5_cli.cpp)
    target_link_libraries(msn5_cli PRIVATE msn_msnp8)

    add_executable(test_msnp8 tests/test_msnp8.cpp)
    target_link_libraries(test_msnp8 PRIVATE msn_msnp8)
    add_test(NAME test_msnp8 COMMAND test_msnp8)

    add_executable(test_msnp_eras tests/test_msnp_eras.cpp)
    target_link_libraries(test_msnp_eras PRIVATE msn_msnp8)
    add_test(NAME test_msnp_eras COMMAND test_msnp_eras)

    # Needs a server. tools/check_live_server.sh starts a private one and runs this.
    add_executable(test_live_server tests/test_live_server.cpp)
    target_link_libraries(test_live_server PRIVATE msn_msnp8)

    # Arbitrary bytes for everything that reads network data. See tests/fuzz_msn.cpp.
    option(OPENMSN_FUZZ "Build the libFuzzer target (Clang only)" OFF)
    if(OPENMSN_FUZZ)
        # The other programs link the same library, so they need the checkers too.
        target_compile_options(msn_msnp8 PRIVATE -fsanitize=fuzzer-no-link,address,undefined)
        target_link_options(msn_msnp8 PUBLIC -fsanitize=fuzzer-no-link,address,undefined)
        add_executable(fuzz_msn tests/fuzz_msn.cpp)
        target_link_libraries(fuzz_msn PRIVATE msn_msnp8)
        target_compile_options(fuzz_msn PRIVATE -fsanitize=fuzzer,address,undefined)
        target_link_options(fuzz_msn PRIVATE -fsanitize=fuzzer,address,undefined)
    endif()
endif()

# Optional interactive regression fixture. No original media required.
if(WIN32)
    add_executable(test_notifications EXCLUDE_FROM_ALL tests/test_notifications.cpp)
    add_dependencies(test_notifications msnmsgr msn62 msn75 wlm85 wlm2009)
    target_link_libraries(test_notifications PRIVATE user32)
    if(MINGW)
        target_link_options(test_notifications PRIVATE -static)
    endif()

    add_executable(test_sign_in EXCLUDE_FROM_ALL tests/test_sign_in.cpp)
    add_dependencies(test_sign_in msnmsgr msn62 msn75 wlm85 wlm2009)
    target_link_libraries(test_sign_in PRIVATE user32)
    if(MINGW)
        target_link_options(test_sign_in PRIVATE -static)
    endif()

    add_executable(test_art_setup EXCLUDE_FROM_ALL tests/test_art_setup.cpp)
    target_include_directories(test_art_setup PRIVATE src/client)
    target_link_libraries(test_art_setup PRIVATE user32 comdlg32 advapi32)
    if(MINGW)
        # This per-user dialog fixture needs no installer privileges.
        target_sources(test_art_setup PRIVATE tests/test_art_setup.rc)
        target_include_directories(test_art_setup PRIVATE tests)
        target_link_options(test_art_setup PRIVATE -static)
    endif()

    # Two and three desktops on a private server. tools/check_desktop.sh builds the server and runs this.
    add_executable(live_desktop EXCLUDE_FROM_ALL tools/live_desktop.cpp)
    add_dependencies(live_desktop msnmsgr)
    target_link_libraries(live_desktop PRIVATE msn_msnp8 user32 comctl32 advapi32 crypt32)
    if(MINGW)
        target_link_options(live_desktop PRIVATE -static)
    endif()

    # The host tests of the library, as Windows programs
    foreach(name test_msnp8 test_msnp_eras test_live_server)
        add_executable(${name} EXCLUDE_FROM_ALL tests/${name}.cpp)
        target_link_libraries(${name} PRIVATE msn_msnp8)
        if(MINGW)
            target_link_options(${name} PRIVATE -static)
        endif()
    endforeach()

    add_custom_target(desktop_tests DEPENDS test_msnp8 test_msnp_eras test_live_server test_notifications test_sign_in test_art_setup live_desktop)
endif()
