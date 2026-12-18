# Руководство разработчика QtNutritionDiary

## Обзор архитектуры

**QtNutritionDiary** — кроссплатформенное приложение на Qt 6 / C++17, собранное через CMake. Архитектура следует принципам **разделения ответственности** и **Model-View**.

### Ключевые принципы

1. **Картина на экране — функция от данных.** Виджеты не хранят состояние; они отображают данные из моделей и обновляются по сигналам.
2. **Абстракция хранилища.** `DiaryStorage` (JSON) и `DiaryDatabase` (SQLite) имеют идентичный API — переключение бэкенда требует одной правки.
3. **Кроссплатформенность без `#ifdef`.** Код не содержит платформенно-зависимых ветвлений; пути задаются через `QStandardPaths`.
4. **Единая кодовая база для Linux и Windows.** Проект собирается на обеих ОС без изменений.

---

## Структура проекта

```
CrossPlatThroughProject/
├── CMakeLists.txt              # корневой CMake
├── main.cpp                    # точка входа
├── core/                       # бизнес-логика (агрегаты, модели)
│   ├── diarymanager.h/.cpp     #   корневой агрегат
│   ├── nutritiondiary.h/.cpp   #   дневник на дату
│   ├── meal.h/.cpp             #   приём пищи
│   └── dishmodel.h/.cpp        #   QAbstractListModel блюд
├── data/                       # хранилища
│   ├── diarystorage.h/.cpp     #   JSON-бэкенд
│   ├── diarydatabase.h/.cpp    #   SQLite-бэкенд
│   └── dishes_catalog.json     #   тестовый справочник
├── network/                    # сетевой модуль
│   ├── networkmanager.h/.cpp   #   HTTP (QNetworkAccessManager)
│   └── networkdiscovery.h/.cpp #   UDP (QUdpSocket)
├── ui/                         # интерфейс
│   ├── mainwindow.h/.cpp       #   главное окно
│   └── widgets/                #   кастомные виджеты
├── tests/                      # юнит-тесты (QTest)
├── docs/                       # документация
├── dist/                       # дистрибутивы
└── images/                     # скриншоты для README
```

### Цели сборки (CMake)

1. **`NutritionDiaryCore`** (STATIC-библиотека) — ядро: `core/` + `data/` + `network/`. Линкуется и в приложение, и в тесты.
2. **`QtNutritionDiary`** (исполняемый файл) — UI: `ui/` + `main.cpp`.
3. **`QtNutritionDiaryTests`** (исполняемый файл) — тесты: `tests/`.

---

## Архитектурные решения

### 1. Модель данных

```
DiaryManager (агрегат)
└── QMap<QDate, NutritionDiary*>
      └── NutritionDiary (на дату)
            ├── minNorm, maxNorm : double
            └── QList<Meal*>
                  └── Meal
                        ├── name : QString
                        └── DishModel → QList<Dish>
                              └── Dish { name, calories }
```

**Почему так:**
- `DiaryManager` — корневой агрегат, владеет всеми дневниками.
- `NutritionDiary` — агрегат на одну дату, владеет приёмами пищи.
- `Meal` — агрегат, владеет моделью блюд.
- `DishModel` — `QAbstractListModel` для `QListView` + `DishDelegate`.

### 2. Хранилища

Оба бэкенда (`DiaryStorage`, `DiaryDatabase`) имеют идентичный API:

```cpp
static bool save(const DiaryManager &manager, const QString &filePath = QString());
static bool load(DiaryManager &manager, const QString &filePath = QString());
```

Переключение в `mainwindow.cpp`:

```cpp
#define USE_SQLITE 1

#if USE_SQLITE
    DiaryDatabase::load(*m_diaryManager);
#else
    DiaryStorage::load(*m_diaryManager);
#endif
```

**SQLite-схема:**

```sql
profile(id, user_name)
diary_day(id, date UNIQUE, min_norm, max_norm)
meal(id, day_id → diary_day ON DELETE CASCADE, name, sort_order)
dish(id, meal_id → meal ON DELETE CASCADE, name, calories)
```

**Миграция JSON → SQLite:**

```cpp
DiaryDatabase::migrateFromJsonIfEmpty(*m_diaryManager);
```

Если БД пуста, а JSON существует — данные переносятся автоматически.

### 3. Сетевой модуль

**HTTP (`NetworkManager`):**

```cpp
void loadDishesCatalog(const QString &url);
// Сигналы: catalogLoaded(QList<DishInfo>), loadError(QString)
```

Использует `QNetworkAccessManager::get()` + `QJsonDocument` для парсинга.

**UDP (`NetworkDiscovery`):**

```cpp
void discoverDevices();
// Сигнал: deviceFound(QString deviceId, QHostAddress address)
```

Отправляет broadcast на порт 45454, слушает ответы.

### 4. Анимации

Используются `QPropertyAnimation` и `QVariantAnimation`:

- **Панель настроек:** анимация `maximumHeight` (300 мс, `InOutCubic`).
- **Калорийность:** анимация числа от старого к новому (400 мс, `OutCubic`).
- **Смена даты:** fade-in через `QGraphicsOpacityEffect` (300 мс).
- **Кнопка сохранения:** pulse через `geometry` (200 мс).

**Важно:** анимации переиспользуются (создаются один раз, `stop()` перед перезапуском), а не создаются на каждый вызов — это предотвращает use-after-free.

---

## Как расширять функциональность

### Добавить новое поле в Dish

1. **`core/dishmodel.h`:** добавьте поле в `struct Dish`:
   ```cpp
   struct Dish {
       QString name;
       double calories;
       QString category;  // ← новое поле
   };
   ```

2. **`core/dishmodel.h`:** добавьте роль:
   ```cpp
   enum DishRoles {
       NameRole = Qt::UserRole + 1,
       CaloriesRole,
       CategoryRole  // ← новая роль
   };
   ```

3. **`core/dishmodel.cpp`:** обновите `data()`, `setData()`, `addDish()`.

4. **`core/meal.cpp`:** обновите `toJson()` / `fromJson()`.

5. **`data/diarydatabase.cpp`:** добавьте колонку в таблицу `dish`, обновите `save()` / `load()`.

6. **`ui/widgets/dishdelegate.cpp`:** обновите `paint()`, `createEditor()`, `setEditorData()`, `setModelData()`.

7. **`tests/test_dishmodel.cpp`:** добавьте тесты на новое поле.

### Добавить новый бэкенд (например, облачный)

1. Создайте `data/cloudstorage.h` / `.cpp` с тем же API:
   ```cpp
   class CloudStorage {
   public:
       static bool save(const DiaryManager &manager, const QString &url);
       static bool load(DiaryManager &manager, const QString &url);
   };
   ```

2. В `mainwindow.cpp` добавьте ветку:
   ```cpp
   #define USE_CLOUD 1
   
   #if USE_CLOUD
       CloudStorage::load(*m_diaryManager, "https://...");
   #elif USE_SQLITE
       DiaryDatabase::load(*m_diaryManager);
   #else
       DiaryStorage::load(*m_diaryManager);
   #endif
   ```

3. Добавьте файл в `CMakeLists.txt` → `NutritionDiaryCore`.

### Добавить новый виджет

1. Создайте `ui/widgets/mywidget.h` / `.cpp`.
2. Унаследуйтесь от `QWidget` или нужного базового класса.
3. Добавьте в `CMakeLists.txt` → `QtNutritionDiary`.
4. Используйте в `mainwindow.cpp`.

---

## Сборка

### Требования

- CMake ≥ 3.16
- Qt 6 (протестировано на 6.4.2 Linux, 6.12.1 Windows)
- Компоненты: `Core`, `Gui`, `Widgets`, `Sql`, `Network`, `Test`

### Linux

```bash
cmake -B build -S .
cmake --build build
./build/QtNutritionDiary
```

### Windows

```powershell
cmake -B build -S . -G "Ninja"
cmake --build build --config Release
.\build\QtNutritionDiary.exe
```

### Тесты

```bash
cd build
ctest --output-on-failure
# или
./tests/QtNutritionDiaryTests
```

---

## Тестирование

### Структура тестов

```
tests/
├── CMakeLists.txt
├── main.cpp                    # точка входа QTest
├── test_dishmodel.cpp          # тесты модели блюд
├── test_meal.cpp               # тесты приёма пищи
├── test_nutritiondiary.cpp     # тесты дневника
├── test_diarymanager.cpp       # тесты менеджера
├── test_diarystorage.cpp       # тесты JSON-хранилища
└── test_diarydatabase.cpp      # тесты SQLite-хранилища
```

### Как добавить тест

1. Создайте `tests/test_myclass.h` / `.cpp`:
   ```cpp
   #ifndef TEST_MYCLASS_H
   #define TEST_MYCLASS_H
   
   #include <QObject>
   
   class TestMyClass : public QObject
   {
       Q_OBJECT
   private slots:
       void testSomething();
   };
   
   #endif
   ```

2. Реализуйте тест:
   ```cpp
   #include "test_myclass.h"
   #include "myclass.h"
   #include <QTest>
   
   void TestMyClass::testSomething()
   {
       MyClass obj;
       QCOMPARE(obj.method(), expectedValue);
   }
   ```

3. Добавьте в `tests/CMakeLists.txt`:
   ```cmake
   qt_add_executable(QtNutritionDiaryTests
       ...
       test_myclass.cpp
       test_myclass.h
   )
   ```

4. Добавьте вызов в `tests/main.cpp`:
   ```cpp
   run(new TestMyClass);
   ```

---

## Deploy

### Linux

```bash
cd build
linuxdeployqt QtNutritionDiary -appimage
```

### Windows

```powershell
cd build\Release
windeployqt QtNutritionDiary.exe
```

Результат в `dist/linux/` и `dist/windows/`.

---

## Стиль кода

- **Имена классов:** `PascalCase` (`DiaryManager`, `DishModel`).
- **Имена методов:** `camelCase` (`addDish()`, `totalCalories()`).
- **Имена полей:** `m_` + `camelCase` (`m_diaryManager`, `m_currentDiary`).
- **Константы:** `k` + `PascalCase` (`kPort`, `kConnName`).
- **Макросы:** `UPPER_CASE` (`USE_SQLITE`).

---

## Известные проблемы и ограничения

1. **UDP не работает через интернет** — только в локальной сети.
2. **HTTP-загрузка требует SSL для `https://`** — убедитесь, что OpenSSL установлен.
3. **Автосохранение каждые 60 секунд** — интервал жёстко задан, не настраивается через UI.
4. **Нет синхронизации между устройствами** — UDP только обнаруживает, но не передаёт данные.

---

## Вклад в проект

1. Форкните репозиторий.
2. Создайте ветку: `git checkout -b feature/my-feature`.
3. Внесите изменения, добавьте тесты.
4. Запустите тесты: `ctest --output-on-failure`.
5. Закоммитьте: `git commit -m "Add my feature"`.
6. Откройте Pull Request.

---

## Лицензия

MIT License. См. файл `LICENSE` в корне репозитория.
