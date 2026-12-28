# Generates a C++ header containing translator credits from po/translators.json.
#
# Expected -D variables:
#   INPUT  - Path to translators.json (optional; generates an empty table if missing)
#   OUTPUT - Path to the generated C++ header file

if (NOT OUTPUT)
    message(FATAL_ERROR "GenerateTranslators.cmake: OUTPUT must be set")
endif()

function(_escape_cxx_string input out_var)
    string(REPLACE "\\" "\\\\" escaped "${input}")
    string(REPLACE "\"" "\\\"" escaped "${escaped}")
    string(REPLACE "\n" "\\n" escaped "${escaped}")
    string(REPLACE "\r" "\\r" escaped "${escaped}")
    set(${out_var} "${escaped}" PARENT_SCOPE)
endfunction()

set(entries_lines "")
set(entry_count 0)

if (INPUT AND EXISTS "${INPUT}")
    file(READ "${INPUT}" json_content)

    # Validate top-level JSON and extract "languages" object
    string(JSON languages_type TYPE "${json_content}" "languages")
    if (NOT languages_type STREQUAL "OBJECT")
        message(FATAL_ERROR "GenerateTranslators.cmake: '${INPUT}' is missing a \"languages\" object")
    endif()

    string(JSON lang_count LENGTH "${json_content}" "languages")
    if (lang_count GREATER 0)
        math(EXPR last_lang "${lang_count} - 1")
        foreach(lang_idx RANGE 0 ${last_lang})
            string(JSON locale MEMBER "${json_content}" "languages" ${lang_idx})
            string(JSON people_count LENGTH "${json_content}" "languages" "${locale}")
            if (people_count GREATER 0)
                _escape_cxx_string("${locale}" esc_locale)
                math(EXPR last_person "${people_count} - 1")
                foreach(person_idx RANGE 0 ${last_person})
                    string(JSON name ERROR_VARIABLE name_err GET "${json_content}" "languages" "${locale}" ${person_idx} "name")
                    if (name_err)
                        set(name "")
                    endif()
                    string(JSON nick ERROR_VARIABLE nick_err GET "${json_content}" "languages" "${locale}" ${person_idx} "nick")
                    if (nick_err)
                        set(nick "")
                    endif()
                    if (NOT name STREQUAL "" OR NOT nick STREQUAL "")
                        _escape_cxx_string("${name}" esc_name)
                        _escape_cxx_string("${nick}" esc_nick)
                        string(APPEND entries_lines "    {\"${esc_locale}\", \"${esc_name}\", \"${esc_nick}\"},\n")
                        math(EXPR entry_count "${entry_count} + 1")
                    endif()
                endforeach()
            endif()
        endforeach()
    endif()
endif()

if (entry_count GREATER 0)
    set(array_init "{\n${entries_lines}}")
else()
    set(array_init "")
endif()

set(header_content
"// Auto-generated from po/translators.json by GenerateTranslators.cmake -- do not edit.
#pragma once

#include <array>

namespace QuasselTranslators {

struct Entry
{
    const char* locale;
    const char* name;
    const char* nick;
};

inline constexpr std::array<Entry, ${entry_count}> kEntries{${array_init}};

}  // namespace QuasselTranslators
")

# Avoid touching OUTPUT if contents are unchanged so rebuilds stay minimal
set(write_output TRUE)
if (EXISTS "${OUTPUT}")
    file(READ "${OUTPUT}" existing_content)
    if (existing_content STREQUAL header_content)
        set(write_output FALSE)
    endif()
endif()

if (write_output)
    file(WRITE "${OUTPUT}" "${header_content}")
endif()
