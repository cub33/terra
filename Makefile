.PHONY: build run clean build-fast
build:
	g++ main.cpp -o main -O3 --std=c++17 -march=native -lSDL2 -lGL -lGLEW -Wall -ffast-math
build-fast:
	g++ main.cpp -o main -O0 --std=c++17 -lSDL2 -lGL -lGLEW -Wall
run:
	./main
clean:
	rm ./main