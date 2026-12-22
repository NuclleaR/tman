# Core of ftpd 3.2.2, changed for tman. See THIRD_PARTY.md.
# The platform functions are in src/ftp/ftpd_platform.cpp.
find_package(ZLIB REQUIRED)

add_library(ftpd STATIC
	source/fs.cpp
	source/ftpConfig.cpp
	source/ftpServer.cpp
	source/ftpSession.cpp
	source/ioBuffer.cpp
	source/log.cpp
	source/sockAddr.cpp
	source/socket.cpp
	source/posix/collate.c
	source/posix/collcmp.c
	source/posix/glob.c
)
target_compile_features(ftpd PUBLIC cxx_std_20)
target_compile_options(ftpd PRIVATE -Wall -Wextra)
# The headers depend on these too.
target_compile_definitions(ftpd PUBLIC CLASSIC NO_IPV6)
target_include_directories(ftpd SYSTEM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/../gsl/include")
target_link_libraries(ftpd PUBLIC ZLIB::ZLIB)
