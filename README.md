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
7. **Собираться через CMake** на двух ОС: Ubuntu 22.04 (Qt 6.4.2, GCC) и Windows 10 (Qt 6.12.1, MinGW 15.1.0).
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
- **Автосохранение.** Таймер каждые 60 секунд сохраняет данные в активный бэкенд; дополнительно данные пишутся при закрытии окна.
- **Меню и горячие клавиши.** Полноценное меню (Файл/Правка/Вид/Справка) с дублированием основных действий. Горячие клавиши (Ctrl+S, Ctrl+N, Ctrl+D, Ctrl+L, Ctrl+U, Ctrl+,, Ctrl+Q) реализованы через `QAction::setShortcut` с контекстом `Qt::ApplicationShortcut`, что гарантирует срабатывание независимо от фокуса.
- **Статус-бар.** Отображает текущую дату, итоговую калорийность со статусом нормы (недобор/норма/перебор) и время последнего сохранения.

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
| `QMenuBar` / `QAction` | Меню Файл/Правка/Вид/Справка с горячими клавишами |
| `QStatusBar` | Статус-бар с датой, калорийностью и временем сохранения |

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
*   **Export/Import** — пользовательский экспорт/импорт всей истории в JSON или XML через `QFileDialog` + `ExportImport` (не путать с внутренним бэкендом `DiaryStorage`) |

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
| **Меню и горячие клавиши** | `QMenuBar` + `QAction::setShortcut` с `Qt::ApplicationShortcut` (Ctrl+S/N/D/L/U/,/Q) | ЛР2–ЛР4 |
| **Статус-бар** | `QStatusBar::addPermanentWidget` с тремя `QLabel` (дата, калорийность, статус сохранения) | ЛР2 |
| **Model-View** | `DishModel` (`QAbstractListModel`) + `QListView` + кастомные роли `NameRole`/`CaloriesRole` | ЛР5 |
| **QPainter / paintEvent** | Кастомная отрисовка строки блюда в `DishDelegate::paint()` | ЛР5, ЛР6 |
| **События мыши** | Двойной клик для редактирования (`setEditTriggers(DoubleClicked)`), клики по кнопкам | ЛР6 |
| **Анимации** | `QPropertyAnimation` (раскрытие панели настроек), `QVariantAnimation` (плавный пересчёт калорийности), `QGraphicsOpacityEffect` (fade-in при смене даты), pulse кнопки «Сохранить» | ЛР7–ЛР8 |
| **Файлы (JSON)** | `DiaryStorage` — резервный бэкенд + формат справочника блюд | ЛР9–ЛР10 |
| **Экспорт/импорт** | `ExportImport` — запись/чтение в произвольный файл через `QJsonDocument` и `QXmlStreamWriter`/`QXmlStreamReader`; пункты меню «Файл → Экспорт/Импорт JSON/XML» | ЛР9–ЛР10 |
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

Код **не содержит** платформенно-зависимых ветвлений (`#ifdef _WIN32`), POSIX/WinAPI-вызовов и жёстких путей — одна и та же кодовая база собирается на обеих ОС без правок. Разные версии Qt (6.4.2 и 6.12.1) подтверждают обратную совместимость API в рамках мажорной ветки 6.x.

**Скриншот 8: Успешная сборка (Compile Output без ошибок)**  
![Сборка](images/img8.png)  
Вкладка Compile Output: все три цели собраны, предупреждений нет.

## Юнит-тесты

Юнит-тесты реализованы через фреймворк QTest в отдельной цели сборки `QtNutritionDiaryTests`. Создано шесть тестовых классов, покрывающих бизнес-логику и оба хранилища:

- **`TestDishModel`** — добавление, удаление и очистка блюд, подсчёт калорий, эмитирование сигналов `rowsInserted`/`dataChanged`, валидация ввода (пустое имя, отрицательные калории).
- **`TestMeal`** — создание приёма пищи, добавление блюд, сигнал `totalChanged`, JSON roundtrip.
- **`TestNutritionDiary`** — наличие трёх приёмов пищи по умолчанию, нормы калорий, статусы `BelowNorm`/`InRange`/`AboveNorm`.
- **`TestDiaryManager`** — создание дневников по датам, список дат с записями, имя пользователя.
- **`TestDiaryStorage`** — сохранение и загрузка через JSON (roundtrip).
- **`TestDiaryDatabase`** — сохранение и загрузка через SQLite (roundtrip, идемпотентность, миграция из JSON).

Тесты используют временные файлы в `QDir::tempPath()` для изоляции и автоматической очистки. Каждый тестовый класс наследуется от `QObject` и использует макрос `Q_OBJECT`.

### Запуск тестов

```bash
cd build
ctest --output-on-failure
# или напрямую:
./tests/QtNutritionDiaryTests
```

Результат:

```
Totals: 5 passed, 0 failed, 0 skipped, 0 blacklisted
```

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

Был настроен gitHub Actions, позволяющий проводить автоматическую сборку проекта при коммите:
![Build Status](https://github.com/Exaynts/CrossPlatThroughProject/actions/workflows/build.yml/badge.svg)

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
cd build/Desktop-Release
mkdir -p ../../dist/linux/{platforms,sqldrivers,tls}
cp QtNutritionDiary ../../dist/linux/

# Копирование зависимостей через ldd
cd ../../dist/linux
ldd ../../build/Desktop-Release/QtNutritionDiary | grep "=> /" | awk '{print $3}' | xargs -I{} cp -L {} .

# Платформенный плагин (критично для запуска)
cp /usr/lib/x86_64-linux-gnu/qt6/plugins/platforms/libqxcb.so platforms/

# Драйвер SQLite (критично для БД)
cp /usr/lib/x86_64-linux-gnu/qt6/plugins/sqldrivers/libqsqlite.so sqldrivers/

# TLS-плагины (для HTTPS)
cp /usr/lib/x86_64-linux-gnu/qt6/plugins/tls/libqopensslbackend.so tls/
cp /usr/lib/x86_64-linux-gnu/qt6/plugins/tls/libqcertonlybackend.so tls/

# libssl.so.3 — зависимость TLS-бэкенда
cp /usr/lib/x86_64-linux-gnu/libssl.so.3 .

# Упаковка
cd ../..
tar -czf QtNutritionDiary-linux-x64.tar.gz dist/linux/
```

### Windows

```powershell
cd build\Desktop_Qt_6_12_1_MinGW_64_bit-Release
mkdir ..\..\dist\windows
copy QtNutritionDiary.exe ..\..\dist\windows\
C:\Qt\6.12.1\mingw_64\bin\windeployqt.exe ..\..\dist\windows\QtNutritionDiary.exe
cd ..\..\dist
Compress-Archive -Path windows -DestinationPath QtNutritionDiary-windows-x64.zip
```

`windeployqt` автоматически копирует `Qt6Core.dll`, `Qt6Gui.dll`, `Qt6Widgets.dll`, `Qt6Sql.dll`, `Qt6Network.dll`, платформенный плагин `platforms/qwindows.dll`, драйвер БД `sqldrivers/qsqlite.dll` и TLS-бэкенд `tls/qschannelbackend.dll`.

### Проверка

Приложение запускается из `dist/` двойным кликом в проводнике/файловом менеджере — без Qt в системе. Пути к БД и JSON задаются через `QStandardPaths::AppDataLocation`, поэтому запись идёт в разрешённую папку пользователя на обеих ОС (на Windows это `AppData\Roaming\...`, а не `System32`).

**Скриншот 10: Содержимое dist/windows**

![dist windows](images/img10.png)

**Скриншот 11: Содержимое dist/linux**

![dist linux](images/img11.png)

## Разбор трудностей и их решений

В ходе разработки и интеграции модулей возник ряд технических трудностей, анализ и устранение которых позволили глубже понять механизмы работы Qt, C++ и CMake.

### Most vexing parse в сетевом модуле

При реализации HTTP-клиента в классе `NetworkManager` была написана строка `QNetworkRequest request(QUrl(url));`. Компилятор интерпретировал её не как создание объекта, а как объявление функции `request`, возвращающей `QNetworkRequest` и принимающей параметр типа `QUrl` с именем `url`. Это классическая ловушка грамматики C++. Все последующие вызовы `request.setHeader()` и `m_networkManager->get(request)` падали. Проблема решена через uniform initialization: сначала создаётся `const QUrl qurl(url);`, затем `QNetworkRequest request(qurl);`.

### Висячий указатель в анимациях

При реализации плавного изменения калорийности анимация `QVariantAnimation` создавалась на каждый вызов `onDailyTotalChanged()` с флагом `DeleteWhenStopped`. После завершения анимация самоудалялась, но указатель `m_totalAnimation` в поле класса оставался висячим. При следующем изменении калорийности проверка `m_totalAnimation->state()` обращалась к освобождённой памяти, что приводило к сегфолту. Проблема решена переиспользованием одного объекта анимации: она создаётся лениво при первом вызове и останавливается через `stop()` перед перезапуском.

### Неполный тип `QJsonObject` в юнит-тестах

Заголовки `meal.h` и `nutritiondiary.h` использовали `QJsonObject` в сигнатурах методов `toJson()` и `fromJson()`, но не включали заголовок `<QJsonObject>`. В сборке основного приложения это маскировалось порядком инклюдов, но в изолированном тестовом TU тип оставался лишь forward-декларированным. Проблема решена по принципу **include what you use**: добавлены `#include <QJsonObject>` в сами заголовки.

### Дублирование мета-объектного кода в тестах

При первом запуске сборки тестов возникали ошибки `redefinition of staticMetaObject`. Причина: заголовки тестовых классов с макросом `Q_OBJECT` не были перечислены как источники цели в `qt_add_executable`, и AUTOMOC встраивал мета-код каждого класса в каждый translation unit. Проблема решена вынесением ядра в статическую библиотеку `NutritionDiaryCore` и явной регистрацией всех `test_*.h` в `qt_add_executable`.

### Ограничение NOT NULL в SQLite при пустом имени пользователя

При первом сохранении в SQLite возникала ошибка `NOT NULL constraint failed: profile.user_name`. Причина: поле `QString m_userName` инициализировано конструктором по умолчанию, создающим null-строку (`isNull() == true`), а `QSqlQuery::bindValue` транслирует её в SQL NULL. Проблема решена двойной защитой: нормализацией `isNull()` в C++ и использованием `COALESCE(:name, '')` на уровне SQL.

### Кроссплатформенные пути к файлам данных

Изначально пути задавались через `QDir::currentPath()`, что работало при запуске из Qt Creator, но при запуске из проводника Windows приводило к попытке записи в `C:\Windows\System32`. Проблема решена переходом на `QStandardPaths::AppDataLocation`.

### Конфликт шорткатов (ambiguity)

После добавления меню и горячих клавиш через `QAction::setShortcut` и отдельный `QShortcut` для каждого действия, клавиатурные комбинации перестали работать. Причина: Qt при наличии двух шорткатов на один ключ в одном контексте считает их неоднозначными и эмитит `QShortcut::activatedAmbiguously()` вместо `QAction::triggered()`. Проблема решена удалением дублирующих `QShortcut` и установкой `setShortcutContext(Qt::ApplicationShortcut)` для всех `QAction`.

## Соответствие контрольным точкам семестра

Разработка сквозного проекта велась поэтапно в соответствии с контрольными точками дисциплины:

| КТ | Дата | Что закрыто в проекте |
|---|---|---|
| **КТ-1.1** | 16.10.2026 | Инициализация проекта, выбор CMake, структура `core/data/ui`, базовое окно `MainWindow` |
| **КТ-2.x** | 23.10.2026 | Архитектура Model-View: `DishModel` (`QAbstractListModel`), кастомные роли `NameRole`/`CaloriesRole` |
| **КТ-3.x** | 06.11.2026 | Кастомные виджеты: `DateSelectorWidget`, `MealsContainerWidget`, `MealWidget`, `NormWidget`, `DiarySummaryWidget`, `DishDelegate` |
| **КТ-4.x** | 08.11.2026 | Работа с файлами: `DiaryStorage` (JSON), формат справочника блюд |
| **КТ-5.x** | 20.11.2026 | Интеграция SQLite (`DiaryDatabase`, нормализованная схема, миграция), анимации UI |
| **КТ-6.4** | 08.12.2026 | Сеть (HTTP + UDP), юнит-тесты (QTest, 6 классов) |
| **КТ-6.5** | 18.12.2026 | Финальная защита: кроссплатформенность, deploy, документация, релиз v1.0, меню, статус-бар, горячие клавиши |

### Сопутствующие библиотеки
*   **SQLite 3** — движок базы данных. Используется через встроенный плагин Qt `qsqlite`; отдельная установка SQLite на машину пользователя **не требуется**.
*   **OpenSSL** — требуется только если загрузка справочника блюд происходит по протоколу **HTTPS**. На Linux обычно устанавливается через пакетный менеджер (`libssl-dev`), на Windows поставляется вместе с установщиком Qt (компонент *OpenSSL*). Для HTTP-запросов OpenSSL не нужен.

### Операционные системы
Приложение кроссплатформенное и не содержит платформенно-зависимого кода (`#ifdef`). Поддерживаются:
*   **Linux** (Ubuntu 22.04 и выше, Debian).
*   **Windows** (10, 11; x86_64).

## Руководство пользователя и разработчика

Полная документация проекта:

- 📖 **[Руководство пользователя](docs/user-guide.md)** — установка, основные сценарии использования, горячие клавиши, устранение неполадок.
- 🛠️ **[Руководство разработчика](docs/developer-guide.md)** — архитектура, структура проекта, как расширять функциональность, стиль кода.
- 📋 **[История версий](CHANGELOG.md)** — список изменений по версиям.

## Скачать дистрибутив v1.0

Готовые дистрибутивы для запуска без установки Qt:

- 🐧 **[Linux x64](https://github.com/Exaynts/CrossPlatThroughProject/releases/download/v1.0/QtNutritionDiary-linux-x64.tar.gz)** — Ubuntu 22.04+, Debian
- 🪟 **[Windows x64](https://github.com/Exaynts/CrossPlatThroughProject/releases/download/v1.0/QtNutritionDiary-windows-x64.zip)** — Windows 10/11

## Заключение

В результате выполнения сквозного проекта было разработано полностью функциональное кроссплатформенное приложение QtNutritionDiary, интегрирующее весь стек технологий, изученных в рамках дисциплины «Кроссплатформенное программирование». Приложение успешно собирается и работает на двух операционных системах, Ubuntu 22.04 с Qt 6.4.2 и Windows 10 с Qt 6.12.1, что подтверждает корректность выбранной архитектуры и отсутствие платформенно-зависимого кода.

В ходе работы были освоены ключевые аспекты разработки на Qt и C++: архитектура Model-View с кастомными делегатами, пользовательское рисование через QPainter, событийная модель Qt, анимации через QPropertyAnimation и QVariantAnimation, работа с файлами и базами данных SQLite, сетевое взаимодействие по протоколам HTTP и UDP, сборка через CMake со статической библиотекой для переиспользования кода, юнит-тестирование через QTest и создание дистрибутивов через утилиты deploy.

Наиболее ценным опытом стало понимание тонкостей, не очевидных из документации: most vexing parse в C++, поведение DeleteWhenStopped при хранении указателя в поле класса, необходимость include what you use для заголовков с QJsonObject, особенности работы AUTOMOC при переиспользовании исходников между целями сборки, транслирование null-QString в SQL NULL и различия между QDir::currentPath и QStandardPaths::AppDataLocation на разных платформах.

Проект демонстрирует готовность к использованию: дистрибутивы в папках dist/linux и dist/windows запускаются на машинах без установленного Qt, данные сохраняются в SQLite с резервной копией в JSON, сетевые функции работают корректно, юнит-тесты проходят успешно на обеих платформах. Документация включает README.md, руководство пользователя, руководство разработчика и историю версий, что соответствует стандартам оформления открытых проектов.

---

## Ссылка на репозиторий

Исходный код, документация и релиз v1.0 доступны в публичном Git-репозитории:

🔗 **[CrossPlatThroughProject на GitHub](https://github.com/Exaynts/CrossPlatThroughProject)**

**Релиз v1.0:** [github.com/Exaynts/CrossPlatThroughProject/releases/tag/v1.0](https://github.com/Exaynts/CrossPlatThroughProject/releases/tag/v1.0)
