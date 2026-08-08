set -e

rm -rf build bin
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel "$(nproc)"
mkdir -p bin
cp build/cpu2led bin/
echo "Build complete. Executables are located in the 'bin' directory."