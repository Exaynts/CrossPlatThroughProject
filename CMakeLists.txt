cmake_minimum_required(VERSION 3.16)
project(QtNutritionDiary VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Test Network)
qt_standard_project_setup()

# Ядро приложения (данные + хранилища) — собирается ОДИН раз.
# Все Q_OBJECT-заголовки перечислены как источники → moc генерируется
# ровно по одному разу на класс, без встраивания в чужие TU.
add_library(NutritionDiaryCore STATIC
    core/diarymanager.cpp   core/diarymanager.h
    core/meal.cpp           core/meal.h
    core/nutritiondiary.cpp core/nutritiondiary.h
    core/dishmodel.cpp      core/dishmodel.h
    core/logger.h           core/logger.cpp

    data/diarystorage.cpp   data/diarystorage.h
    data/diarydatabase.cpp  data/diarydatabase.h
    data/exportimport.h     data/exportimport.cpp

    network/networkmanager.cpp   network/networkmanager.h
    network/networkdiscovery.cpp network/networkdiscovery.h
)
target_include_directories(NutritionDiaryCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/data
    ${CMAKE_CURRENT_SOURCE_DIR}/network
)
target_link_libraries(NutritionDiaryCore PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Sql Qt6::Network)

# Основное приложение
qt_add_executable(QtNutritionDiary
    main.cpp
    calculator.cpp
    calculator.h

    ui/mainwindow.cpp
    ui/mainwindow.h
    ui/widgets/mealwidget.cpp
    ui/widgets/mealwidget.h
    ui/widgets/normwidget.cpp
    ui/widgets/normwidget.h
    ui/widgets/filecontrolwidget.cpp
    ui/widgets/filecontrolwidget.h
    ui/widgets/diarysummarywidget.cpp
    ui/widgets/diarysummarywidget.h
    ui/widgets/mealscontainerwidget.cpp
    ui/widgets/mealscontainerwidget.h
    ui/widgets/dateselectorwidget.cpp
    ui/widgets/dateselectorwidget.h
    ui/widgets/dishdelegate.cpp
    ui/widgets/dishdelegate.h
)
target_include_directories(QtNutritionDiary PRIVATE ui ui/widgets)
target_link_libraries(QtNutritionDiary PRIVATE NutritionDiaryCore)

include(GNUInstallDirs)
install(TARGETS QtNutritionDiary
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

enable_testing()
add_subdirectory(tests)
