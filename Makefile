compile:
	cmake --build build

conan:
	conan remote update conancenter --url="https://center2.conan.io"

generate:
	cmake -B build -DCMAKE_BUILD_TYPE=Release

run:
	build/sdl3-png

