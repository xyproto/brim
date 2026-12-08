execute_process(COMMAND git -C "${SRC}" rev-parse --abbrev-ref HEAD
  OUTPUT_VARIABLE branch RESULT_VARIABLE result OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
set(content "")
if(result EQUAL 0)
  execute_process(COMMAND git -C "${SRC}" log -1 --date=short "--pretty=format:%cd ${branch}@%h"
    OUTPUT_VARIABLE hash OUTPUT_STRIP_TRAILING_WHITESPACE)
  execute_process(COMMAND git -C "${SRC}" diff --quiet RESULT_VARIABLE modified)
  if(modified)
    string(APPEND hash "*")
  endif()
  set(content "#define BRIM_GITHASH \"${hash}\"\n")
endif()
file(CONFIGURE OUTPUT "${OUT}" CONTENT "${content}" @ONLY)
