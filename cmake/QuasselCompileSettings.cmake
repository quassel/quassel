# This file contains compile flags and general build configuration for Quassel
#
# (C) 2014-2026 by the Quassel Project <devel@quassel-irc.org>
#
# Redistribution and use is allowed according to the terms of the BSD license.
# For details see the accompanying COPYING-CMAKE-SCRIPTS file.

include(QuasselMacros)

# Helper function to check for linker flag support
include(CheckCXXCompilerFlag)
function(check_and_set_linker_flag flag name outvar)
    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_FLAGS "${flag}")
    check_cxx_compiler_flag("" LINKER_SUPPORTS_${name})
    if (LINKER_SUPPORTS_${name})
        set(${outvar} "${${outvar}} ${flag}" PARENT_SCOPE)
    endif()
    cmake_pop_check_state()
endfunction()

# General compile settings
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)           # We like to be standard conform

set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# For GCC and Clang, enable a whole bunch of warnings
if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -fdiagnostics-color=always
        -fexceptions
        -fno-common
        -Wall
        -Wextra
        -Wcast-align
        -Wformat-security
        -Wnon-virtual-dtor
        -Woverloaded-virtual
        -Wpedantic
        -Wundef
        -Wvla
        -Werror=return-type
        "$<$<BOOL:${FATAL_WARNINGS}>:-Werror>"
        # GCC 14+/15 can report false-positive array-bounds warnings in Qt-heavy
        # metatype/model code, especially around QVariant extraction.
        -Wno-error=array-bounds
        -Wno-error=deprecated-declarations  # Don't break on Qt upgrades
        -Wno-unknown-pragmas
        "$<$<NOT:$<CONFIG:Debug>>:-U_FORTIFY_SOURCE;-D_FORTIFY_SOURCE=2>"
    )

    # ssp is currently very broken on MinGW
    if(NOT MINGW)
        add_compile_options(-fstack-protector-strong)
    endif()

    # Check for and set linker flags
    check_and_set_linker_flag("-Wl,-z,relro"            RELRO            LINKER_FLAGS)
    check_and_set_linker_flag("-Wl,-z,now"              NOW              LINKER_FLAGS)
    check_and_set_linker_flag("-Wl,--as-needed"         AS_NEEDED        LINKER_FLAGS)
    check_and_set_linker_flag("-Wl,--enable-new-dtags"  ENABLE_NEW_DTAGS LINKER_FLAGS)
    check_and_set_linker_flag("-Wl,--no-undefined"      NO_UNDEFINED     LINKER_FLAGS)

    set(CMAKE_EXE_LINKER_FLAGS    "${LINKER_FLAGS} ${CMAKE_EXE_LINKER_FLAGS}")
    set(CMAKE_MODULE_LINKER_FLAGS "${LINKER_FLAGS} ${CMAKE_MODULE_LINKER_FLAGS}")
    set(CMAKE_SHARED_LINKER_FLAGS "${LINKER_FLAGS} ${CMAKE_SHARED_LINKER_FLAGS}")

elseif(MSVC)
    # Target Windows 10
    add_definitions(-D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -D_WIN32_IE=0x0A00)

    # Various settings for the Windows API
    add_definitions(-DWIN32_LEAN_AND_MEAN -DUNICODE -D_UNICODE -D_USE_MATH_DEFINES -DNOMINMAX)

    # Detect 64-bit x86_64 MSVC target for architecture-specific hardening flags
    set(_msvc_is_x64 FALSE)
    if (CMAKE_SIZEOF_VOID_P EQUAL 8 AND NOT CMAKE_SYSTEM_PROCESSOR MATCHES "ARM|arm|aarch")
        set(_msvc_is_x64 TRUE)
    endif()

    # Compile options
    add_compile_options(
        /EHsc
        /GS
        /utf-8
        "$<$<BOOL:${FATAL_WARNINGS}>:/WX>"
        "$<$<NOT:$<CONFIG:Debug>>:/guard:cf>"
    )
    if (_msvc_is_x64)
        add_compile_options("$<$<NOT:$<CONFIG:Debug>>:/guard:ehcont>")
    endif()

    if (CCACHE_PROGRAM AND NOT POLICY CMP0141)
        # Fallback for CMake < 3.25: switch /Zi to /Z7 so MSVC builds are cacheable
        foreach(_cfg IN ITEMS DEBUG RELWITHDEBINFO)
            string(REGEX REPLACE "/Z[iI]" "/Z7" CMAKE_CXX_FLAGS_${_cfg} "${CMAKE_CXX_FLAGS_${_cfg}}")
            string(REGEX REPLACE "/Z[iI]" "/Z7" CMAKE_C_FLAGS_${_cfg} "${CMAKE_C_FLAGS_${_cfg}}")
        endforeach()
    endif()

    # Increase warning level on MSVC
    # CMake puts /W3 in CMAKE_CXX_FLAGS which will be appended later, so we need to replace
    string(REPLACE "/W3" "/W4" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

    # Silence warnings that are hard or impossible to avoid
    #   C4127: conditional expression is constant [in qvector.h as of Qt 5.15.2]
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /wd4127")
    #   C4456: declaration of 'identifier' hides previous local declaration [caused by foreach macro, among others]
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /wd4456")
    #   C4458: declaration of 'identifier' hides class member [caused by MOC for Peer::_id]
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /wd4458")
    #   C4996: deprecation warnings [unavoidable due to wide range of supported Qt versions]
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /wd4996")
    #   C5240: 'nodiscard': attribute is ignored in this syntactic position [in qcolor.h as of Qt 5.15.2]
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /wd5240")

    # Link against the correct version of the C runtime
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "/NODEFAULTLIB:libcmt /DEFAULTLIB:msvcrt ${CMAKE_EXE_LINKER_FLAGS_RELEASE}")
    set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "/NODEFAULTLIB:libcmt /DEFAULTLIB:msvcrt ${CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO}")
    set(CMAKE_EXE_LINKER_FLAGS_MINSIZEREL "/NODEFAULTLIB:libcmt /DEFAULTLIB:msvcrt ${CMAKE_EXE_LINKER_FLAGS_MINSIZEREL}")
    set(CMAKE_EXE_LINKER_FLAGS_DEBUG "/NODEFAULTLIB:libcmtd /DEFAULTLIB:msvcrtd ${CMAKE_EXE_LINKER_FLAGS_DEBUG}")

    # Binary hardening linker flags (ASLR, DEP, CFG, and x64 EH continuation)
    add_link_options(
        /DYNAMICBASE
        /NXCOMPAT
        "$<$<NOT:$<CONFIG:Debug>>:/GUARD:CF>"
        "$<$<NOT:$<CONFIG:Debug>>:/INCREMENTAL:NO>"
    )
    if (CMAKE_SIZEOF_VOID_P EQUAL 8)
        add_link_options(/HIGHENTROPYVA)
    endif()
    if (_msvc_is_x64)
        add_link_options("$<$<NOT:$<CONFIG:Debug>>:/GUARD:EHCONT>")
        # Mark shared/module libraries as CET Shadow Stack compatible (quasselcore
        # also opts in; GUI executables using QtWebEngine opt out to avoid
        # Chromium/V8 or injected-DLL CET incompatibilities).
        foreach(_cfg IN ITEMS RELEASE RELWITHDEBINFO MINSIZEREL)
            set(CMAKE_SHARED_LINKER_FLAGS_${_cfg} "/CETCOMPAT ${CMAKE_SHARED_LINKER_FLAGS_${_cfg}}")
            set(CMAKE_MODULE_LINKER_FLAGS_${_cfg} "/CETCOMPAT ${CMAKE_MODULE_LINKER_FLAGS_${_cfg}}")
        endforeach()
    endif()

    # CMake defaults RelWithDebInfo to /INCREMENTAL, which conflicts with /GUARD:CF (LNK4075)
    foreach(_type IN ITEMS EXE SHARED MODULE)
        string(REGEX REPLACE "/INCREMENTAL(:YES)?([ \t]|$)" "/INCREMENTAL:NO\\2"
            CMAKE_${_type}_LINKER_FLAGS_RELWITHDEBINFO
            "${CMAKE_${_type}_LINKER_FLAGS_RELWITHDEBINFO}")
    endforeach()

else()
    # For other compilers, we rely on default settings (unless someone provides a good set of options; patches welcome!)
    message(WARNING "${CMAKE_CXX_COMPILER_ID} is not a supported C++ compiler.")
endif()

# Mac build stuff
if (APPLE)
  if(CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "arm64")
    set(CMAKE_OSX_ARCHITECTURES "arm64")
    message(STATUS "Building for Apple Silicon Mac")
  else()
    set(CMAKE_OSX_ARCHITECTURES "x86_64")
    message(STATUS "Building for Intel Mac")
  endif()
    add_compile_options(
        -mmacosx-version-min=12.0
        -stdlib=libc++
    )
    add_definitions(-DQT_MAC_USE_COCOA -D_DARWIN_C_SOURCE)
endif()

# Optionally, produce clazy warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    option(ENABLE_CLAZY "Enable Clazy warnings" OFF)

    if(ENABLE_CLAZY)
        set(CMAKE_CXX_COMPILE_OBJECT "${CMAKE_CXX_COMPILE_OBJECT} -Xclang -load -Xclang ClangLazy${CMAKE_SHARED_LIBRARY_SUFFIX} -Xclang -add-plugin -Xclang clang-lazy")
    endif()
endif()

# Append CMAKE_CXX_FLAGS, so our flags can be overwritten externally.
process_cmake_cxx_flags()
