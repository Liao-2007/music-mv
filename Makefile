SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
CXX ?= g++
PYTHON ?= python3
CXXFLAGS := -std=c++17 -O3 -fopenmp-simd -ffast-math -march=native -mprefer-vector-width=256
AUDIO ?= input/music.mp3
export AUDIO
MOVIE := build/movie
VIDEO := build/visual-4k.mp4
MASTER := build/FaRuXue-4K.mp4
SMALL := build/FaRuXue-720p.mp4
RAW := -f rawvideo -pixel_format yuv420p -video_size 3840x2160 -framerate 30 -i pipe:0
.PHONY: help check compile fx plates smoke gallery covers analysis track video master preview verify quality package
.DELETE_ON_ERROR:

help:
	@echo 'make check | smoke | covers | gallery | video | master | preview | quality | package'
	@echo 'See README.md for prerequisites. Audio is local only (AUDIO=input/music.mp3).'

build:
	mkdir -p build

check:
	$(PYTHON) tools/check.py

compile: $(MOVIE) build/poster
$(MOVIE): src/movie.cpp src/layer.inc | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/poster: src/poster.cpp src/movie.cpp src/layer.inc | build
	$(CXX) $(CXXFLAGS) $< -o $@

fx: fx/.stamp
fx/.stamp: tools/design.py tools/cover.py tools/drawing.py tools/layer.py tools/assets.py | build
	$(PYTHON) tools/design.py
	$(PYTHON) tools/layer.py
	$(PYTHON) tools/cover.py
	touch $@

plates: check
	$(PYTHON) tools/upscale.py

# A small end-to-end test that uses only one of the 20 image pairs.
smoke: check $(MOVIE) fx
	$(PYTHON) tools/upscale.py art/ink.png
	$(MOVIE) 336 337 | ffmpeg -v error $(RAW) -vf 'scale=in_color_matrix=bt709,format=rgb24' -frames:v 1 -y build/title.png
	bash tools/encode.sh 330 345 build/test.mp4
	test "$$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 build/test.mp4)" = 15

covers: build/poster fx
	$(PYTHON) tools/upscale.py art/snow.png
	for n in snow0 snow1; do build/poster "$$n" | ffmpeg -v error $(RAW) -vf 'scale=in_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=rgb24' -frames:v 1 -compression_level 3 -y "build/$$n.png"; done

gallery: $(MOVIE) fx plates
	mkdir -p build/stills
	$(MOVIE) -1 2>build/stills.txt | ffmpeg -v error $(RAW) -vf 'scale=880:495:in_color_matrix=bt709:flags=area' -q:v 2 -y build/stills/%02d.jpg

track: | build
	test -r "$$AUDIO" || { echo 'Supply a local audio track via AUDIO=...'; exit 1; }
	ffmpeg -nostdin -v error -i "$$AUDIO" -map 0:a:0 -vn -ac 1 -ar 16000 -f f32le -y build/track.raw

analysis: track
	$(PYTHON) tools/music.py

video: $(VIDEO)
$(VIDEO): $(MOVIE) cuts fx/.stamp $(wildcard art/*.png) tools/encode.sh tools/upscale.py | plates
	bash tools/encode.sh 0 8978 $@

master: track $(VIDEO)
	bash tools/finish.sh master
	$(PYTHON) tools/verify.py $(MASTER) 3840

preview: master
	bash tools/finish.sh preview
	$(PYTHON) tools/verify.py $(SMALL) 1280

verify: track
	$(PYTHON) tools/verify.py $(MASTER) 3840

quality: $(MOVIE) fx plates
	$(PYTHON) tools/quality.py $(MASTER) | tee build/psnr.txt

package:
	$(PYTHON) delivery/pack.py $(MASTER) dist
