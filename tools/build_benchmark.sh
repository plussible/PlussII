#!/bin/zsh
# Compile and link one benchmark program against the libraries already built in build_cpp_env.
#   tools/build_benchmark.sh <source.cpp> <output executable>
# It takes the compiler flags and include paths of a PlussAI classic example from build_cpp_env/compile_commands.json and
# python3 must be the cpp_env one (its prefix supplies the Arrow, curl, zip and sqlite libraries). It links every library (the same link line as that example). Run `make pluss` (or any full build) in build_cpp_env first.
set -e
root=${0:A:h:h}
src=${1:A}; out=${2:A}
cd $root/build_cpp_env
cmd=$(python3 -c "
import json
for e in json.load(open('compile_commands.json')):
    if e['file'].endswith('classic_estimators_estimatorbase_learn_example_1.cpp'): print(e['command'])
")
cmd=${cmd%% -o *}
eval "$cmd -o $out.o -c $src"
L=$(python3 -c 'import sys; print(sys.prefix)')/lib
c++ -O3 -arch arm64 -isysroot /Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk -Wl,-search_paths_first $out.o -o $out -Wl,-rpath,$L libpluss.a PlussMic/libPlussMic.a $L/libparquet.1200.0.0.dylib $L/libarrow.1200.0.0.dylib $L/libcurl.dylib PlussPl/libPlussPl.a libpluss.a PlussQit/libplussqit_codeh.a PlussQit/libplussqit_codem.a -framework Accelerate -framework MetalPerformanceShaders -framework Foundation -framework MetalPerformanceShadersGraph PlussQit/libplussqit_coden.a /opt/homebrew/lib/libunistring.dylib PlussTils/libPlussTilsCore.a PlussTils/view/libPlussTilsView.a $L/libzip.dylib -framework Cocoa -framework UniformTypeIdentifiers -framework WebKit -framework QuartzCore -framework CoreText -framework CoreFoundation -framework CoreGraphics -framework CoreVideo -framework Metal PlussTils/src/PlussBI/libPlussBI.a $L/libsqlite3.dylib
rm -f $out.o
