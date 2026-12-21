SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
CXX ?= g++
W ?= 2560
AUDIO ?= input/music.mp3
export AUDIO
.PHONY: check smoke fx render silent
check:
	python3 tests/check.py

fx:
	python3 tools/font.py
	python3 graphics.py

build/film-%: film.cpp raster.hpp brush.h motion.hpp
	mkdir -p build
	$(CXX) -std=c++17 -O3 -fopenmp-simd -ffast-math -mavx2 -mfma -DWIDTH=$* film.cpp -o $@

smoke: check fx build/film-1280
	build/film-1280 5049 5139 | ffmpeg -v error -f rawvideo -pix_fmt yuv420p -s 1280x720 -r 30 -i pipe:0 -an -c:v libx264 -preset veryfast -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 -y build/smoke.mp4
	python3 tools/inspect_movie.py build/smoke.mp4 --smoke

render: check fx build/film-$(W)
	bash render.sh $(W) sound

silent: check fx build/film-$(W)
	bash render.sh $(W) silent

.PHONY: board
board: check fx build/film-1280
	python3 tools/board.py
