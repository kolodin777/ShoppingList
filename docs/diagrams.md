# Как устроен список покупок

## От ввода товара до отображения

```mermaid
flowchart TD
    A["Форма товара"] -->|Проверка полей| B["Главное окно"]
    B -->|Запись с параметрами| C["dbmanager.cpp"]
    C --> D[("SQLite · items")]
    D --> E["Представление shopping_summary"]
    E --> F["Модель Items"]
    F --> G["Filter · поиск и категория"]
    G --> H["Таблица QTableView"]
    F --> I["Summary · прогресс"]
    F --> J["Budget · суммы"]
    K["Курс USD · API или ручной ввод"] --> B
    B -->|Валюта| F
```

Итоги строятся по исходной модели. Поэтому после включения «Скрыть купленные» количество строк меняется, а полная стоимость сохраняется.

## Приём списка

```mermaid
sequenceDiagram
    actor U as Пользователь
    participant W as Главное окно
    participant T as Фоновая задача
    participant D as SQLite
    W->>U: Файл или входящий список
    U->>W: Подтвердить добавление
    W->>T: Передать JSON
    T->>D: Начать транзакцию
    loop Каждая позиция
        T->>T: Проверить поля и цену
        T->>D: Записать допустимую позицию
        T-->>W: Обновить прогресс
    end
    alt Все строки и суммы допустимы
        T->>D: Объединить повторы и подтвердить транзакцию
        T-->>W: Перечитать товары и суммы
    else Ошибка строки или превышение количества
        T->>D: Откатить транзакцию
        T-->>W: Показать ошибку
    end
```

## Структура данных

```mermaid
classDiagram
    class Item {
        QString name
        QString category
        int quantity
        bool bought
        int price
        amount() qint64
        json() QJsonObject
    }
    class Items {
        reload() bool
        at(int row) Item
    }
    class Filter {
        QString text
        QString group
        bool pending
    }
    QSqlTableModel <|-- Items
    QSortFilterProxyModel <|-- Filter
    Items ..> Item : читает строку
    Filter --> Items : фильтрует
```

Категория — поле товара. Независимые списки размещены в разных файлах SQLite.
