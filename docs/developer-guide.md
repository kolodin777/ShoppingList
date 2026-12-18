# Руководство разработчика

## Сборка

Нужны CMake 3.21+, компилятор C++17 и Qt 6.5+ с Widgets, Sql, Network и Concurrent. Для SQLite нужен плагин QSQLITE, для значков — поддержка SVG. На Windows используйте MinGW из того же комплекта, что и Qt. Запускайте команды из корня проекта.

### Windows 11

Пути ниже соответствуют проверенному комплекту. При другой установке измените каталог Qt и версии инструментов.

```powershell
$qt = 'C:\Qt\6.12.1\mingw_64'
$env:Path = "$qt\bin;C:\Qt\Tools\mingw1510_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;$env:Path"
cmake -S . -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$qt"
cmake --build build-win --parallel 3
ctest --test-dir build-win --output-on-failure
cmake --install build-win --prefix dist/windows
.\dist\windows\bin\ShoppingList.exe --demo
```

CMake вызывает развёртывание Qt. Для переноса копируйте всю папку dist/windows. Тесты запускайте из дерева сборки, пока каталог Qt доступен в PATH.

### Ubuntu 26.04

```bash
sudo apt install build-essential cmake qt6-base-dev qt6-qpa-plugins libqt6sql6-sqlite libqt6svg6
cmake -S . -B build/linux -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux --parallel 3
ctest --test-dir build/linux --output-on-failure
cmake --install build/linux --prefix dist/linux
./dist/linux/bin/ShoppingList --demo
```

Для запуска прямо из каталога сборки выполните `./build/linux/ShoppingList --demo`. Установка в dist нужна только для подготовки дистрибутива. Вспомогательные файлы Qt находятся внутри CMakeFiles. Для qmake в Qt Creator используйте отдельную папку сборки.

В Linux сборка использует системную Qt. Для окна требуется графическая сессия, например WSLg. Для CTest у графических проверок задана платформа offscreen.

## Где менять код

| Модуль | Назначение |
|---|---|
| [main.cpp](../src/main.cpp) | Создание QApplication и запуск runWindow. |
| [windows](../src/windows) | Главное окно, кнопки, диалог editItem, обработка клавиш, состояние фильтров. |
| [models](../src/models) | Item, модель Items на базе QSqlTableModel и фильтр Filter. |
| [widgets](../src/widgets) | Summary рисует прогресс, Budget показывает три суммы через QPainter. |
| [storage](../src/storage) | Создание и миграция SQLite, запросы с параметрами, JSON, объединение строк. |
| [network](../src/network) | Поиск локальных ID через файлы блокировки и отправка UDP. Приём подключён в runWindow. |
| [api](../src/api) | Запрос курса через QNetworkAccessManager. Из ответа daily_json.js берутся Date и отношение Value к Nominal для USD. |
| [resources](../resources) | Стили QSS, SVG и встроенный стартовый JSON через resources.qrc. |
| [core](../src/core) | В constants.h заданы ограничения, таймауты и коэффициент перевода в мелкие денежные единицы. В calculator.cpp находятся операции консольного калькулятора. |

## Как обновляются итоги

В `runWindow` функция `reload` за один проход по модели `Items` рассчитывает показатели всего списка и каждой категории. В `QMap<QString, Totals>` для каждой категории хранятся число позиций, число купленных позиций, общая и оплаченная суммы.

При выборе категории `apply` передаёт готовые показатели виджетам `Summary` и `Budget`. Поле `Budget::m_listTotal` сохраняет общий итог для сравнения. Поиск и флажок «Скрыть купленные» меняют видимые строки через `Filter`. При смене валюты суммы пересчитываются. Если выбранная категория исчезла, приложение возвращается к общим показателям.

## Хранение данных

Каталог определяется через QStandardPaths::AppLocalDataLocation. Для ShoppingLab/ShoppingList это обычно `%LOCALAPPDATA%\ShoppingLab\ShoppingList` или `~/.local/share/ShoppingLab/ShoppingList`. Основной и второй списки используют main.db и second.db. Параметры каждого окна хранятся в соответствующем INI, журнал — в log.txt.

В таблице items ключ id назначает SQLite. Поля name и category содержат текст, quantity — целое количество, bought — 0 или 1, price — целое число копеек. Представление shopping_summary добавляет amount. Изменения пишутся в items. Перед изменением выбранной строки индекс фильтра преобразуется в индекс исходной модели.

В JSON передаётся массив объектов без локального id. Например

```json
[{"name":"Хлеб","category":"Выпечка","quantity":2,"priceKopecks":5490,"bought":false}]
```

Загрузка файла до 16 000 000 байт выполняется в QtConcurrent с отдельным соединением SQLite. QPromise сообщает прогресс, QFutureWatcher обновляет интерфейс. При ошибке транзакция откатывается. После успешной записи модель перечитывает базу. Для отдельного UDP-сообщения ограничение приложения составляет 60 000 байт. Приём по сети включается явно, пользователь подтверждает добавление.

## Соглашения по коду

Классы именуются в PascalCase, методы и функции — в lowerCamelCase. У полей классов используется префикс `m_`, например `m_listTotal`. У структур с данными, включая `Item`, поля без префикса. Индексы столбцов определены в `Items::Column` в порядке полей представления `shopping_summary`.

[Как проверить память в Linux](tests.md#проверка-памяти-в-linux).

## Изменение проекта

При добавлении поля обновите Item, схему и миграцию в dbmanager.cpp, представление shopping_summary, чтение модели, форму и JSON. Добавьте пример в sample.json и проверьте совместимость со старой базой. Новые исходники зарегистрируйте в CMakeLists.txt и ShoppingList.pro.

[Диаграммы](diagrams.md) · [Проверки](tests.md) · [Показ приложения](demo.md)
