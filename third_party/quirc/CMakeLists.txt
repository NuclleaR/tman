add_library(quirc STATIC decode.c identify.c quirc.c version_db.c)
target_include_directories(quirc SYSTEM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
