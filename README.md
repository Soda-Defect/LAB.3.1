# LAB.3.1

cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="D:/Qt/6.11.0/mingw_64" -DCMAKE_CXX_COMPILER="D:/Qt/Tools/mingw1310_64/bin/g++.exe"
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/LABS/Qt/6.11.0/mingw_64" -DCMAKE_CXX_COMPILER="C:/LABS/Qt/Tools/mingw1310_64/bin/g++.exe"

cmake --build build --target BinaryTreeQt --parallel 4

## Модульные тесты

При первой конфигурации CMake загружает GoogleTest 1.17.0 через Git.
Сборка цели `BinaryTreeQt` также собирает `tree_tests`. Для запуска из приложения
оба исполняемых файла должны находиться в одной папке. Открой вкладку **Тесты**
и нажми **Запустить все модульные тесты**.

### Сборка и запуск без Qt

```sh
cmake -S . -B build-tests -DBUILD_GUI=OFF
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

Для нового теста добавь блок `TEST(...)` в подходящий файл в папке `tests`.
Поле `RecordProperty("description", "Русское название")` задаёт название в отчёте
и в приложении. CTest обнаружит тест после сборки. Новый файл с тестами добавь
в список исходников цели `tree_tests` в CMake.
