# LAB.3.1

cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="D:/Qt/6.11.0/mingw_64" -DCMAKE_CXX_COMPILER="D:/Qt/Tools/mingw1310_64/bin/g++.exe"
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/LABS/Qt/6.11.0/mingw_64" -DCMAKE_CXX_COMPILER="C:/LABS/Qt/Tools/mingw1310_64/bin/g++.exe"

cmake --build build --target BinaryTreeQt --parallel 4
