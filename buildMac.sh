#!/bin/bash
  # first: xcode-select --install && brew install glfw
  set -e
  cd "$(dirname "$0")"
  rm -rf binMac && mkdir binMac

  clang++ -std=c++17 main.cpp -x c glad.c -x c++ imgui*.cpp \
    -Iinclude -Iinclude/imgui -Iinclude/imgui/backends -IimportLocal \
    -I"$(brew --prefix)/include" -L"$(brew --prefix)/lib" \
    -DIMGUI_IMPL_OPENGL_LOADER_CUSTOM \
    -lglfw -framework OpenGL -framework Cocoa -framework IOKit -framework
  CoreVideo \
    -o binMac/app

  cp -R textures shaders sound binMac/