# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "CMakeFiles\\InventoryPOS_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\InventoryPOS_autogen.dir\\ParseCache.txt"
  "InventoryPOS_autogen"
  )
endif()
