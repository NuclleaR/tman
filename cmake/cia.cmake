# Packs an executable target into <target>.cia with bannertool and makerom.
# The steps and flags follow FBI's buildtools (make_base).

find_program(BANNERTOOL_EXE bannertool REQUIRED)
find_program(MAKEROM_EXE makerom REQUIRED)

function(tman_create_cia target)
	set(meta "${CMAKE_CURRENT_SOURCE_DIR}/meta")
	set(banner "${CMAKE_CURRENT_BINARY_DIR}/${target}.bnr")
	set(icon "${CMAKE_CURRENT_BINARY_DIR}/${target}.icn")
	set(cia "${CMAKE_CURRENT_BINARY_DIR}/${target}.cia")

	# Title version: 6 bits major, 6 bits minor, 4 bits patch.
	# The system refuses to update the running app to a lower one. An unchanged makerom 0.19.0 loses the minor part,
	# so 0.2.0 is written as 0.0.0. tools/build-cia-tools.sh builds a corrected one.
	math(EXPR title_version
		"(${PROJECT_VERSION_MAJOR} << 10) | (${PROJECT_VERSION_MINOR} << 4) | ${PROJECT_VERSION_PATCH}")

	add_custom_command(
		OUTPUT "${banner}"
		COMMAND "${BANNERTOOL_EXE}" makebanner -i "${meta}/banner.png" -a "${meta}/banner.wav" -o "${banner}"
		DEPENDS "${meta}/banner.png" "${meta}/banner.wav"
		VERBATIM
	)

	add_custom_command(
		OUTPUT "${icon}"
		COMMAND "${BANNERTOOL_EXE}" makesmdh -s "tman" -l "tman - Title manager" -p "tman contributors"
			-i "${meta}/icon.png" --flags visible,ratingrequired,recordusage
			--cero 153 --esrb 153 --usk 153 --pegigen 153 --pegiptr 153 --pegibbfc 153 --cob 153 --grb 153 --cgsrr 153
			-o "${icon}"
		DEPENDS "${meta}/icon.png"
		VERBATIM
	)

	add_custom_command(
		OUTPUT "${cia}"
		COMMAND "${MAKEROM_EXE}" -f cia -o "${cia}" -elf "$<TARGET_FILE:${target}>"
			-rsf "${meta}/tman.rsf" -target t -exefslogo -icon "${icon}" -banner "${banner}"
			-ver ${title_version}
		DEPENDS ${target} "${meta}/tman.rsf" "${icon}" "${banner}"
		COMMENT "Building CIA ${target}.cia"
		VERBATIM
	)

	add_custom_target(${target}_cia ALL DEPENDS "${cia}")
endfunction()
