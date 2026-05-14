# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\MeuProjeto_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\MeuProjeto_autogen.dir\\ParseCache.txt"
  "MeuProjeto_autogen"
  )
endif()
