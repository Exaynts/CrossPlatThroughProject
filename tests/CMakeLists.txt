find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(QtNutritionDiaryTests
    main.cpp
    test_dishmodel.cpp       test_dishmodel.h
    test_meal.cpp            test_meal.h
    test_nutritiondiary.cpp  test_nutritiondiary.h
    test_diarymanager.cpp    test_diarymanager.h
    test_diarystorage.cpp    test_diarystorage.h
    test_diarydatabase.cpp   test_diarydatabase.h
)

# Никаких core/*.cpp здесь! Ядро берём из статической библиотеки.
target_link_libraries(QtNutritionDiaryTests PRIVATE
    NutritionDiaryCore
    Qt6::Test
)

add_test(NAME QtNutritionDiaryTests COMMAND QtNutritionDiaryTests)
