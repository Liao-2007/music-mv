SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
.PHONY: check smoke analysis
AUDIO ?= input/music.mp3
export AUDIO
check:
	python3 tools/boards.py --check
	python3 tools/verify.py
	python3 -m unittest discover -s tests
smoke: check
	mkdir -p build
	g++ -std=c++17 -O3 -ffast-math -mavx2 -mfma -fopenmp-simd -DWIDTH=1280 film.cpp -o build/film720
	python3 graphics.py
	build/film720 3936 3984 | ffmpeg -v error -f rawvideo -pixel_format yuv420p -video_size 1280x720 -framerate 24 -i pipe:0 -an -c:v libx264 -threads 2 -pix_fmt yuv420p -colorspace bt709 -y build/test.mp4
	test "$$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 build/test.mp4)" = 48
analysis:
	mkdir -p build
	ffmpeg -v error -i "$$AUDIO" -vn -ac 1 -ar 16000 -f f32le -y build/track.raw
	cd build && python3 ../tools/beat.py
