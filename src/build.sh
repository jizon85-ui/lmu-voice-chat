#!/bin/bash
# Linux에서 Windows용 exe를 만든다. W=패치한 whisper.cpp v1.9.6 소스, B=mingw로 빌드한 폴더
set -e
cd "$(dirname "$0")"; W=${W:-/tmp/w/whisper.cpp}; B=${B:-/tmp/w/build}; O=${O:-/tmp/w/out}; mkdir -p "$O"
x86_64-w64-mingw32-windres app.rc -O coff -o "$O/app.res"
x86_64-w64-mingw32-g++-posix -std=c++17 -O2 -Wall -Wno-unknown-pragmas -Wno-cast-function-type -municode -mwindows -static -D_WIN32_WINNT=0x0A00 -DNOMINMAX \
  -I"$W/include" -I"$W/ggml/include" main.cpp "$O/app.res" -o "$O/LMUVoiceChat.exe" \
  "$B/src/libwhisper.a" "$B/ggml/src/ggml.a" "$B/ggml/src/ggml-cpu.a" "$B/ggml/src/ggml-base.a" \
  -lwinhttp -lbcrypt -lhid -lwinmm -lcomctl32 -lole32 -lcrypt32 -lsapi -luuid -lgdi32 -lmsimg32 -ladvapi32 -lshell32 -lws2_32 -s
ls -l "$O/LMUVoiceChat.exe"
