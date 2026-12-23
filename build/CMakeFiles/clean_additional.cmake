# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles/lou_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/lou_autogen.dir/ParseCache.txt"
  "CMakeFiles/lou_tests_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/lou_tests_autogen.dir/ParseCache.txt"
  "lou_autogen"
  "lou_tests_autogen"
  )
endif()
