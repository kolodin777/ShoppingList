# Как устроен список покупок

## Архитектура приложения

```mermaid
flowchart TB
    subgraph UI["Интерфейс"]
        W["Главное окно · runWindow"]
        E["Форма товара · editItem"]
        V["Таблица · QTableView"]
        P["Диаграмма и расходы · Summary, Budget"]
        S["Окно отправки · sendList"]
        W --> E
        W --> S
    end
    subgraph Logic["Бизнес-логика"]
        I["Item · количество, цена и сумма"]
        M["Items и Filter · выборка и фильтрация"]
        C["Пересчёт валюты · converted"]
        J["Проверка JSON и объединение товаров"]
        M --> I
        M --> C
    end
    subgraph Storage["Хранение"]
        DB["dbmanager · запросы и транзакции"]
        SQL[("SQLite · items, shopping_summary")]
        F["Файлы JSON"]
        CFG["Настройки · QSettings"]
        DB --> SQL
    end
    subgraph Network["Сеть"]
        UDP["UDP · отправка, запрос и приём списка"]
        API["rateclient · курс USD по HTTPS"]
    end
    E -->|данные товара| W
    W -->|добавить, изменить, удалить| DB
    SQL -->|строки| M
    M -->|после фильтрации| V
    M -->|весь список или категория| P
    W <--> CFG
    W -->|экспорт| F
    F -->|импорт| J
    J --> DB
    S --> UDP
    UDP -->|после подтверждения| J
    API -->|курс| W
    W -->|выбранный курс| C
```

Схема показывает распределение задач. Главное окно связывает модули и обрабатывает события сети. Проверка импорта и объединение одинаковых товаров выполняются в модуле хранения внутри транзакции. Для файла и входящего списка используется один обработчик импорта.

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

По исходной модели рассчитываются общие итоги и показатели каждой категории. Выбор категории меняет диаграмму и суммы. Поиск и «Скрыть купленные» меняют только видимые строки.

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
        QString m_text
        QString m_group
        bool m_pending
    }
    QSqlTableModel <|-- Items
    QSortFilterProxyModel <|-- Filter
    Items ..> Item : читает строку
    Filter --> Items : фильтрует
```

Категория — поле товара. Независимые списки размещены в разных файлах SQLite.
