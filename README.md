# Лабораторная работа №18. Сквозной проект: QtNutritionDiary
**Дисциплина:** Кроссплатформенное программирование
**Студент:** Козлов Е.А.
**Группа:** ПИЖ-б-о-24
**Преподаватель:** Соколов М.Р.
**Дата:** 18.12.2026
**Версия:** v1.0

## Цель работы
Продемонстрировать полностью работающее кроссплатформенное приложение, разработанное в течение семестра как сквозной проект. Показать интеграцию всех изученных технологий (GUI, Model-View, QPainter, события, анимации, многопоточность, файлы, SQLite, сеть, JSON/XML, CMake, deploy), защитить архитектурные решения и подтвердить, что приложение работает на Windows и Linux. Подготовить релиз v1.0 в Git-репозитории и завершить все контрольные точки семестра (КТ-1.1 — КТ-6.5).

## Условия задачи
Разработать кроссплатформенное GUI-приложение **QtNutritionDiary** — дневник питания с учётом калорий, норм и приёмов пищи. Приложение должно:

1. **Хранить данные** в двух бэкендах: SQLite (основной) и JSON (резервный), с возможностью миграции между ними.
2. **Реализовать Model-View** архитектуру для списка блюд через `QAbstractListModel` + `QListView` + кастомный `DishDelegate`.
3. **Поддерживать CRUD-операции**: добавление/удаление приёмов пищи и блюд, редактирование по двойному клику, очистка дня.
4. **Сравнивать суточный калораж** с индивидуальными нормами (min/max) и отображать статус (`BelowNorm` / `InRange` / `AboveNorm`).
5. **Реализовать сетевые функции**:
   - HTTP-загрузку справочника популярных блюд с калорийностью (`QNetworkAccessManager`);
   - UDP-обнаружение устройств в локальной сети (`QUdpSocket`, broadcast).
6. **Анимировать интерфейс**: плавное раскрытие панели настроек, анимация изменения калорийности, fade-in при смене даты, pulse-эффект кнопки сохранения.
7. **Собираться через CMake** на двух ОС: Ubuntu 22.04 (Qt 6.4.2, GCC) и Windows 10 (Qt 6.12.1, MinGW 11.2.0).
8. **Иметь дистрибутив** в папках `dist/linux/` и `dist/windows/`, собранный через `linuxdeployqt` / `windeployqt`.
9. **Покрываться юнит-тестами** (QTest) — не менее 6 тестовых классов, проверяющих бизнес-логику и оба хранилища.
10. **Сопровождаться документацией**: `README.md`, `docs/user-guide.md`, `docs/developer-guide.md`, `CHANGELOG.md`.
11. **Иметь релиз v1.0** в Git-репозитории с тегом и историей не менее 20 осмысленных коммитов.

## Краткое описание приложения
**QtNutritionDiary** — кроссплатформенное приложение для ведения дневника питания. Пользователь создаёт приёмы пищи (завтрак, обед, ужин, перекус), добавляет в них блюда с указанием калорийности, а приложение автоматически суммирует суточный калораж и сравнивает его с заданными нормами.

**Ключевые функции:**
- **Учёт по датам.** Календарь-селектор позволяет просматривать и редактировать записи за любой день. Дни с записями подсвечиваются.
- **Model-View для блюд.** Список блюд внутри приёма пищи реализован через `QAbstractListModel` + `QListView` + кастомный делегат. Редактирование — по двойному клику, отрисовка — с разделением названия и калорийности.
- **Два бэкенда хранения.** По умолчанию данные пишутся в SQLite (`diary_history.db`). JSON-файл (`diary_history.json`) сохраняется как резервная копия и используется для миграции при первом запуске с БД.
- **Сетевые возможности.** Кнопка «Загрузить справочник» тянет JSON со списком популярных блюд и их калорийностью через HTTP. Кнопка «Найти устройства» отправляет UDP-broadcast в локальную сеть для обнаружения других экземпляров приложения.
- **Анимации.** Панель настроек раскрывается плавно, итоговая калорийность анимируется от старого значения к новому, при переключении даты контент появляется через fade-in, кнопка «Сохранить» пульсирует при успешной записи.
- **Автосохранение.** Таймер каждые 60 секунд сохраняет данные в активный бэкенд; additionally данные пишутся при закрытии окна.

Приложение не требует установки Qt на машине пользователя: дистрибутив в `dist/` содержит все необходимые библиотеки и запускается «из коробки» на Windows и Linux.

## Сущности проекта

### Таблица основных классов

| Класс | Роль |
|---|---|
| `MainWindow` | Главное окно; связывает UI, бизнес-логику и сетевые модули |
| `DiaryManager` | Корневой агрегат; хранит `QMap<QDate, NutritionDiary*>` и имя пользователя |
| `NutritionDiary` | Дневник на одну дату: нормы калорий (min/max), список приёмов пищи, статус нормы |
| `Meal` | Приём пищи (завтрак/обед/ужин); агрегирует `DishModel`, эмитит `totalChanged` |
| `DishModel` | `QAbstractListModel` списка блюд; роли `NameRole`, `CaloriesRole` |
| `Dish` | POD-структура данных блюда (`name`, `calories`) |
| `DiaryStorage` | Бэкенд хранения JSON (`diary_history.json`) |
| `DiaryDatabase` | Бэкенд хранения SQLite (`diary_history.db`); миграция из JSON |
| `NetworkManager` | HTTP-клиент для загрузки справочника блюд (`QNetworkAccessManager`) |
| `NetworkDiscovery` | UDP-обнаружение устройств в LAN (`QUdpSocket`, broadcast) |
| `DateSelectorWidget` | Кастомный виджет-календарь с подсветкой дней, в которых есть записи |
| `MealsContainerWidget` | Динамический контейнер виджетов приёмов пищи |
| `MealWidget` | Виджет одного приёма пищи: ввод блюда, список, кнопки управления |
| `NormWidget` | Виджет ввода норм калорий (min/max) |
| `DiarySummaryWidget` | Панель итогов: общая калорийность + индикатор статуса нормы |
| `DishDelegate` | Кастомный `QStyledItemDelegate`: отрисовка строки блюда + inline-редактор |

### Схема архитектуры
**Скриншот 0: Схема архитектуры**
![Схема архитектуры](images/img0.png)

### Принципы архитектуры
- **Разделение ответственности.** `MainWindow` не знает о форматах хранения — он работает только с `DiaryManager`. Хранилища (`DiaryStorage` / `DiaryDatabase`) имеют идентичный API, поэтому переключение между JSON и SQLite — это одна правка в `mainwindow.cpp`.
- **Картина на экране — функция от данных.** Все виджеты перерисовываются по сигналам моделей (`dataChanged`, `rowsInserted`, `dailyTotalChanged`), а не по прямым вызовам.
- **Кроссплатформенность без `#ifdef`.** Код не содержит платформенно-зависимых ветвлений; пути к файлам задаются через `QStandardPaths::AppDataLocation`.

## CRUD-операции и кастомные компоненты

### CRUD над данными

Все операции выполняются **через модель**, а не через представление — представление обновляется само по сигналам `QAbstractItemModel`.

| Операция | Как реализована | Цепочка вызовов |
|---|---|---|
| **Create** | Добавление блюда в приём пищи | `MealWidget::onAddDish` → `Meal::addDish` → `DishModel::addDish` (`beginInsertRows`/`endInsertRows`) |
| **Create** | Добавление приёма пищи | `MealsContainerWidget::onAddMealClicked` → `NutritionDiary::addMeal` → сигнал `mealAdded` → создание `MealWidget` |
| **Read** | Просмотр дневника за дату | `DateSelectorWidget::dateChanged` → `MainWindow::onDateChanged` → `MealsContainerWidget::setDiary` |
| **Read** | Подсчёт калорийности | `DishModel::totalCalories` → `Meal::totalCalories` → `NutritionDiary::dailyTotal` → `DiarySummaryWidget::updateTotal` |
| **Update** | Редактирование блюда по двойному клику | `DishDelegate::setModelData` → `DishModel::setData` (роли `NameRole`/`CaloriesRole`) → `dataChanged` |
| **Update** | Изменение норм калорий | `NormWidget::minNormChanged` → `NutritionDiary::setMinNorm` → сигнал `normStatusChanged` |
| **Delete** | Удаление блюда | `MealWidget::onRemoveDish` → `Meal::removeDish` → `DishModel::removeDish` (`beginRemoveRows`) |
| **Delete** | Удаление приёма пищи | `MealWidget::onDeleteMealClicked` → `MealsContainerWidget::onDeleteMealRequested` → `NutritionDiary::removeMeal` |
| **Delete** | Очистка дня / приёма пищи | `MainWindow::onDeleteClicked` → `NutritionDiary::resetDay` / `MealWidget::onClearDishes` → `Meal::clear` |

### Кастомные компоненты

*   **`DishDelegate`** — кастомный `QStyledItemDelegate`. В `paint()` рисует строку блюда: название слева, калорийность справа (жирный/обычный шрифт, учёт состояния выделения через `save()`/`restore()`). В `createEditor()` строит составной редактор (`QLineEdit` + `QDoubleSpinBox`), `setEditorData()`/`setModelData()` связывают редактор с моделью.
*   **`DateSelectorWidget`** — календарь с подсветкой дат, в которых есть записи (`setHighlightedDates`).
*   **`MealsContainerWidget`** — динамический контейнер: создаёт/удаляет `MealWidget` в ответ на сигналы `mealAdded`/`mealRemoved`.
*   **`NormWidget`** — парный ввод мин/макс нормы калорий.
*   **`DiarySummaryWidget`** — панель итогов с индикатором статуса нормы (недобор / норма / перебор).

### Скриншоты

**Скриншот 1: Кастомная отрисовка блюд делегатом**
![Кастомный делегат](images/img1.png)
Видно, как `DishDelegate::paint()` рисует название блюда слева и его калорийность справа жирным/обычным шрифтом; выделение строки меняет цвет текста через `QPalette::HighlightedText`.

**Скриншот 2: Inline-редактирование блюда по двойному клику**
![Редактирование блюда](images/img2.png)
После двойного клика на строке появляется составной редактор (`QLineEdit` + `QDoubleSpinBox`), созданный в `createEditor()`. Изменение записывается в модель через `setModelData()`, а не в виджет.

**Скриншот 3: Подсветка дней с записями в календаре**
![Календарь с подсветкой](images/img3.png)
`DateSelectorWidget` подсвечивает даты, для которых `DiaryManager::datesWithRecords()` вернул непустой список — доказательство связи UI с агрегатом данных.

## Использованные технологии

Проект интегрирует весь стек, изученный за семестр (КТ-1.1 — КТ-6.4):

| Технология | Где применена в QtNutritionDiary | Откуда (лабораторная) |
|---|---|---|
| **GUI, QWidget** | Все виджеты; адаптивная вёрстка через `QVBoxLayout`/`QHBoxLayout`/`QFormLayout` | ЛР1–ЛР4 |
| **Model-View** | `DishModel` (`QAbstractListModel`) + `QListView` + кастомные роли `NameRole`/`CaloriesRole` | ЛР5 |
| **QPainter / paintEvent** | Кастомная отрисовка строки блюда в `DishDelegate::paint()` | ЛР5, ЛР6 |
| **События мыши** | Двойной клик для редактирования (`setEditTriggers(DoubleClicked)`), клики по кнопкам | ЛР6 |
| **Анимации** | `QPropertyAnimation` (раскрытие панели настроек), `QVariantAnimation` (плавный пересчёт калорийности), `QGraphicsOpacityEffect` (fade-in при смене даты), pulse кнопки «Сохранить» | ЛР7–ЛР8 |
| **Файлы (JSON)** | `DiaryStorage` — резервный бэкенд + формат справочника блюд | ЛР9–ЛР10 |
| **SQLite** | `DiaryDatabase` — основной бэкенд, нормализованная схема (4 таблицы, FK, `ON DELETE CASCADE`), миграция из JSON | ЛР11 |
| **Сеть HTTP** | `NetworkManager` (`QNetworkAccessManager`) — загрузка справочника блюд | ЛР12–ЛР13 |
| **Сеть UDP** | `NetworkDiscovery` (`QUdpSocket`) — broadcast-обнаружение устройств в LAN | ЛР14 |
| **CMake** | Единая сборка на Linux и Windows; `NutritionDiaryCore` (STATIC) + приложение + тесты | ЛР15–ЛР16 |
| **Юнит-тесты (QTest)** | Папка `tests/`, 6 тестовых классов, roundtrip-проверки хранилищ | ЛР17 |
| **Deploy** | `windeployqt` / `linuxdeployqt` → `dist/` | ЛР18 |

### Скриншоты

**Скриншот 4: Анимация раскрытия панели настроек**
![Анимация настроек](images/img4.png)
Промежуточное состояние `QPropertyAnimation` на свойстве `maximumHeight` — панель плавно разворачивается, а не появляется мгновенно.

**Скриншот 5: Загрузка справочника блюд по HTTP**
![HTTP-загрузка справочника](images/img5.png)
Результат работы `NetworkManager::loadDishesCatalog()` — список блюд, полученных через `QNetworkAccessManager::get()` и распарсенных из JSON.

**Скриншот 6: UDP-обнаружение устройств в локальной сети**
![UDP-обнаружение](images/img6.png)
Отклик `NetworkDiscovery` на broadcast-запрос: найдено устройство с его IP-адресом (порт 45454).

## Структура проекта

```
CrossPlatThroughProject/
├── CMakeLists.txt              # корневой CMake: NutritionDiaryCore + приложение + тесты
├── main.cpp                    # точка входа
├── calculator.cpp / .h         # утилитарный модуль (наследие ранних ЛР)
├── core/                       # бизнес-логика (без UI)
│   ├── diarymanager.h/.cpp     #   агрегат: QMap<QDate, NutritionDiary*>
│   ├── nutritiondiary.h/.cpp   #   дневник на дату, нормы, статус
│   ├── meal.h/.cpp             #   приём пищи, агрегатор DishModel
│   └── dishmodel.h/.cpp        #   QAbstractListModel блюд
├── data/                       # хранилища (два бэкенда с одним API)
│   ├── diarystorage.h/.cpp     #   JSON (резервный)
│   ├── diarydatabase.h/.cpp    #   SQLite (основной) + миграция
│   └── dishes_catalog.json     #   тестовый справочник блюд
├── network/                    # сетевой модуль
│   ├── networkmanager.h/.cpp   #   HTTP (QNetworkAccessManager)
│   └── networkdiscovery.h/.cpp #   UDP (QUdpSocket)
├── ui/                         # интерфейс
│   ├── mainwindow.h/.cpp       #   главное окно, анимации, связывание модулей
│   └── widgets/
│       ├── mealwidget.h/.cpp
│       ├── normwidget.h/.cpp
│       ├── diarysummarywidget.h/.cpp
│       ├── mealscontainerwidget.h/.cpp
│       ├── dateselectorwidget.h/.cpp
│       └── dishdelegate.h/.cpp
├── tests/                      # юнит-тесты (QTest)
│   ├── CMakeLists.txt
│   ├── main.cpp
│   └── test_*.h/.cpp           #   6 тестовых классов
├── docs/
│   ├── user-guide.md           # руководство пользователя
│   ├── developer-guide.md      # руководство разработчика
│   └── screenshots/            # скриншоты Linux/Windows
├── dist/
│   ├── linux/                  # дистрибутив для Linux
│   └── windows/                # дистрибутив для Windows
├── images/                     # скриншоты для README
├── CHANGELOG.md
├── .gitignore
└── README.md
```

Ключевое архитектурное решение — вынесение бизнес-логики и хранилищ в **`NutritionDiaryCore` (STATIC-библиотеку)**. Её линкуют и приложение, и тесты, поэтому MOC генерирует мета-код каждого класса ровно один раз, а тесты проверяют реальный код, а не его копию.

### Скриншот

**Скриншот 7: Дерево проекта в Qt Creator**
![Дерево проекта](images/img7.png)
Видно разделение на `core/`, `data/`, `network/`, `ui/`, `tests/` и три цели сборки: `NutritionDiaryCore`, `QtNutritionDiary`, `QtNutritionDiaryTests`.

## Сборка и запуск

### Требования
*   CMake ≥ 3.16
*   Qt 6 (протестировано на **Qt 6.4.2 / GCC** в Ubuntu 22.04 и **Qt 6.12.1 / MinGW 15.1.0** в Windows 10)
*   Компоненты Qt: `Core`, `Gui`, `Widgets`, `Sql`, `Network`, `Test`

### Сборка на Linux (Ubuntu)

```bash
git clone https://github.com/Exaynts/CrossPlatThroughProject.git
cd CrossPlatThroughProject
cmake -B build -S .
cmake --build build
./build/QtNutritionDiary
```

### Сборка на Windows 10 (PowerShell)

```powershell
git clone https://github.com/Exaynts/CrossPlatThroughProject.git
cd CrossPlatThroughProject
cmake -B build -S . -G "Ninja"
cmake --build build --config Release
.\build\QtNutritionDiary.exe
```

### Запуск юнит-тестов

```bash
cd build
ctest --output-on-failure
# или напрямую:
./tests/QtNutritionDiaryTests
```

Код **не содержит** платформенно-зависимых ветвлений (`#ifdef _WIN32`), POSIX/WinAPI-вызовов и жёстких путей — одна и та же кодовая база собирается на обеих ОС без правок. Разные версии Qt (6.4.2 и 6.12.1) подтверждают обратную совместимость API в рамках мажорной ветки 6.x.

### Скриншоты

**Скриншот 8: Успешная сборка (Compile Output без ошибок)**
![Сборка](images/img8.png)
Вкладка Compile Output: все три цели собраны, предупреждений нет.

**Скриншот 9: Результат прогона юнит-тестов**
![Юнит-тесты](images/img9.png)
Вывод `QtNutritionDiaryTests`: `Totals: N passed, 0 failed, 0 skipped` по всем тестовым классам.

## Deploy — дистрибутив

Цель — получить самодостаточную папку, которая запускается на машине **без установленного Qt**.

### Linux

```bash
cd build
linuxdeployqt QtNutritionDiary -appimage
# либо вручную скопировать зависимости:
ldd QtNutritionDiary | grep "=> /" | awk '{print $3}' | xargs -I{} cp {} ../dist/linux/
```

Результат в `dist/linux/`: исполняемый файл + `.so`-библиотеки Qt + плагины `platforms/`, `sqldrivers/`.

### Windows

```powershell
cd build
mkdir ..\dist\windows
copy QtNutritionDiary.exe ..\dist\windows\
windeployqt ..\dist\windows\QtNutritionDiary.exe
```

`windeployqt` автоматически копирует `Qt6Core.dll`, `Qt6Gui.dll`, `Qt6Widgets.dll`, `Qt6Sql.dll`, `Qt6Network.dll`, платформенный плагин `platforms/qwindows.dll` и драйвер БД `sqldrivers/qsqlite.dll`.

## Зависимости и системные требования

Для сборки и запуска приложения требуются следующие компоненты.

### Инструменты сборки
*   **CMake** ≥ 3.16 — генерация файлов сборки.
*   **Ninja** (рекомендуется) или **GNU Make** — непосредственно сборка.
*   **Компилятор C++17**:
    *   Linux: GCC 11+ (пакет `build-essential`).
    *   Windows: MinGW 11.2.0+ (64-bit) или MSVC 2019/2022.

### Фреймворк и модули Qt 6
Приложение требует установки Qt 6 (протестировано на версиях 6.4.2 и 6.12.1) со следующими модулями:
*   `Qt6::Core` — базовые типы, события, JSON.
*   `Qt6::Gui` — графический интерфейс, QPainter.
*   `Qt6::Widgets` — виджеты (QWidget, QMainWindow, QListView).
*   `Qt6::Sql` — работа с базами данных (драйвер SQLite встроен в Qt).
*   `Qt6::Network` — сетевые запросы (HTTP/UDP).
*   `Qt6::Test` — фреймворк для юнит-тестов (только для сборки тестов).

## Deploy — дистрибутив

Цель — получить самодостаточную папку, которая запускается на машине **без установленного Qt**.

### Linux

```bash
cd build
linuxdeployqt QtNutritionDiary -appimage
# либо вручную скопировать зависимости:
ldd QtNutritionDiary | grep "=> /" | awk '{print $3}' | xargs -I{} cp {} ../dist/linux/
```

Результат в `dist/linux/`: исполняемый файл + `.so`-библиотеки Qt + плагины `platforms/`, `sqldrivers/`.

### Windows

```powershell
cd build
mkdir ..\dist\windows
copy QtNutritionDiary.exe ..\dist\windows\
windeployqt ..\dist\windows\QtNutritionDiary.exe
```

`windeployqt` автоматически копирует `Qt6Core.dll`, `Qt6Gui.dll`, `Qt6Widgets.dll`, `Qt6Sql.dll`, `Qt6Network.dll`, платформенный плагин `platforms/qwindows.dll` и драйвер БД `sqldrivers/qsqlite.dll`.

### Проверка

Приложение запускается из `dist/` двойным кликом в проводнике/файловом менеджере — без Qt в системе. Пути к БД и JSON задаются через `QStandardPaths::AppDataLocation`, поэтому запись идёт в разрешённую папку пользователя на обеих ОС (на Windows это `AppData\Roaming\...`, а не `System32`).

### Скриншоты

**Скриншот 10: Содержимое dist/windows**
![dist windows](images/img10.png)
В папке — `.exe`, DLL Qt, подпапки `platforms/` и `sqldrivers/` — всё, что нужно для запуска без Qt.

**Скриншот 11: Содержимое dist/linux**
![dist linux](images/img11.png)
Исполняемый файл и собранные библиотеки/плагины для Linux.

### Сопутствующие библиотеки
*   **SQLite 3** — движок базы данных. Используется через встроенный плагин Qt `qsqlite`; отдельная установка SQLite на машину пользователя **не требуется**.
*   **OpenSSL** — требуется только если загрузка справочника блюд происходит по протоколу **HTTPS**. На Linux обычно устанавливается через пакетный менеджер (`libssl-dev`), на Windows поставляется вместе с установщиком Qt (компонент *OpenSSL*). Для HTTP-запросов OpenSSL не нужен.

### Операционные системы
Приложение кроссплатформенное и не содержит платформенно-зависимого кода (`#ifdef`). Поддерживаются:
*   **Linux** (Ubuntu 22.04 и выше, Debian).
*   **Windows** (10, 11; x86_64).

## Руководство пользователя
Краткое описание (3-5 пунктов) + ссылка на полный документ:
> Полное руководство пользователя: [docs/user-guide.md](docs/user-guide.md)

## Руководство разработчика
Краткое описание архитектуры + ссылка:
> Полное руководство разработчика: [docs/developer-guide.md](docs/developer-guide.md)
