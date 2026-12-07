# Список покупок

Сквозной проект по основам кроссплатформенного программирования. Вариант 7.

Приложение помогает составить список по отделам магазина и посчитать расходы. У каждой позиции есть количество и цена. Отметьте покупку, чтобы увидеть, сколько денег ещё понадобится. Поиск и фильтры не меняют общий бюджет.

![Список покупок в Windows 11](docs/screenshots/windows.png)

## Быстрый старт

Откройте CMakeLists.txt в Qt Creator и выберите комплект Qt 6.5 или новее с компилятором C++17. Для сборки из терминала с настроенным Qt выполните

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix dist
```

В Windows запустите `dist\bin\ShoppingList.exe`, в Linux — `./dist/bin/ShoppingList`. Добавьте аргумент `--demo`, чтобы открыть четыре примера во временной базе. Без этого аргумента приложение сохраняет покупки между запусками.

## Документация

- [Задание и сущности](docs/topic.md)
- [Руководство пользователя](docs/user-guide.md)
- [Руководство разработчика](docs/developer-guide.md)
- [Диаграммы модулей и импорта](docs/diagrams.md)
- [Тесты и результаты](docs/tests.md)
- [Запуск и демонстрация на Windows и Linux](docs/demo.md)
- [История версий](CHANGELOG.md)

Основная сборка использует CMake. Файл ShoppingList.pro оставлен для сборки приложения через qmake. Пример для импорта находится в [sample.json](sample.json).
