.PHONY: build run clean build-all
build:
	g++ main.cpp -o ./build/linux/main -O3 --std=c++17 -march=native -lSDL2 -lGL -lGLEW -Wall -ffast-math
build-all:
	g++ main.cpp -o ./build/linux/main -O3 --std=c++17 -lSDL2 -lGL -lGLEW -Wall
	x86_64-w64-mingw32-g++ main.cpp -o ./build/win/main.exe -O3 -std=c++17 -Wall -static-libgcc -static-libstdc++ -Iwin/SDL2-2.32.10/x86_64-w64-mingw32/include -Iwin/SDL2-2.32.10/x86_64-w64-mingw32/include/SDL2 -Iwin/glew-2.3.1/include -Lwin/SDL2-2.32.10/x86_64-w64-mingw32/lib -Lwin/glew-2.3.1/lib/Release/x64 -lmingw32 -lSDL2main -lSDL2 -lglew32 -lopengl32
	cp win/SDL2-2.32.10/x86_64-w64-mingw32/bin/SDL2.dll ./build/win
	cp win/glew-2.3.1/bin/Release/x64/glew32.dll ./build/win
	cp win/libwinpthread-1.dll ./build/win/
	cp ./shader.glsl ./build/linux
	cp ./shader.glsl ./build/win
	zip ./build/win/main.zip ./build/win/*.dll ./build/win/main.exe 
run:
	./build/linux/main
clean:
	rm -rf ./build/linux/*
	rm -rf .build/win/*