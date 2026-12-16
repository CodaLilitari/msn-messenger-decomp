cmake_minimum_required(VERSION 3.18)
project(msn_messenger_decomp VERSION 5.0.0540 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Portable MSNP8 Notification Server + Switchboard protocol library
add_library(msn_msnp8 STATIC
    src/net/msnp8_parser.cpp
)
target_include_directories(msn_msnp8 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(WIN32)
    # 100% decompiled dgstub (msmsgs.exe -> CreateProcessA("msnmsgr.exe", ...))
    add_executable(msmsgs WIN32
        src/dgstub/msmsgs.cpp
        src/dgstub/msmsgs.rc
    )

    # Modernized MSN Messenger 5.0 client shell (msnmsgr.exe)
    add_executable(msnmsgr WIN32
        src/client/main.cpp
        src/client/msnmsgr.rc
    )
    target_include_directories(msnmsgr PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(msnmsgr PRIVATE msn_msnp8 ws2_32 comctl32 advapi32 user32 gdi32 shell32 ole32)
else()
    enable_testing()
    add_executable(test_msnp8
        tests/test_msnp8.cpp
    )
    target_include_directories(test_msnp8 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_msnp8 PRIVATE msn_msnp8)
    add_test(NAME test_msnp8 COMMAND test_msnp8)
endif()
