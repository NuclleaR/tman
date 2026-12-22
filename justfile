# Without arguments, just runs the first recipe. This one only shows the list.
_default:
    @just --list

# Build build/tman.cia and build/tman.3dsx
build:
    @test -f build/build.ninja || cmake --preset 3ds
    cmake --build build
