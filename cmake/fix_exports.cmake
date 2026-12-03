# CMake 自动导出符号时，第三方 C 代码中一个名为 "==" 的符号会写入 exports.def，
# 导致链接器报 LNK2001。这里在链接前过滤掉非法行。
if(EXISTS "${DEF_FILE}")
    file(STRINGS "${DEF_FILE}" def_lines)
    set(clean_lines)
    foreach(line IN LISTS def_lines)
        if(line MATCHES "^[ \t]*[?@_A-Za-z$]")
            list(APPEND clean_lines "${line}")
        endif()
    endforeach()
    string(REPLACE ";" "\n" def_content "${clean_lines}")
    file(WRITE "${DEF_FILE}" "${def_content}\n")
endif()
