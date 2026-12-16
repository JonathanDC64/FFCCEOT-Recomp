# Runs the program with RECOMPLAUNCHER_DATA and no --data-dir (as RecompLauncher does when Easy Setup is skipped), with a
# save in the system's usual place (XDG_DATA_HOME, a scratch folder): the launcher's folder is used, and nothing is copied
# into it from the usual place or changed there.
set(work "${CMAKE_CURRENT_BINARY_DIR}/launcher_data")
file(REMOVE_RECURSE "${work}")
set(old "${work}/xdg/FFCCEOT-Recomp/EchoesOfTime")
file(WRITE "${old}/saves/cfie.sav" "save")
file(WRITE "${old}/settings.ini" "scale = 4\n")
execute_process(
  COMMAND ${CMAKE_COMMAND} -E env "XDG_DATA_HOME=${work}/xdg" "RECOMPLAUNCHER_DATA=${work}/recompdata"
          FFCC_NO_CRASH_DIALOG=1 "${FFCC}" --help
  RESULT_VARIABLE result
  ERROR_VARIABLE err
  OUTPUT_VARIABLE out
  TIMEOUT 60)
if(NOT result EQUAL 2)  # (--help ends with 2)
  message(FATAL_ERROR "ffcc --help ended with ${result}\n${err}${out}")
endif()
if(NOT IS_DIRECTORY "${work}/recompdata")
  message(FATAL_ERROR "RECOMPLAUNCHER_DATA was not used: ${work}/recompdata was not made")
endif()
file(GLOB_RECURSE copied "${work}/recompdata/*")
if(copied)
  message(FATAL_ERROR "something was put in the launcher's folder: ${copied}")
endif()
file(READ "${old}/saves/cfie.sav" save)
file(READ "${old}/settings.ini" settings)
file(GLOB_RECURSE left "${old}/*")
list(LENGTH left count)
if(NOT save STREQUAL "save" OR NOT settings STREQUAL "scale = 4\n" OR NOT count EQUAL 2)
  message(FATAL_ERROR "the data in the usual place was changed: ${left}")
endif()
