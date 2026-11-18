qt_add_executable(SageDashboardDefineTest SageDashboardDefineTest.cpp ../../SageTestTimeZone.h)
target_include_directories(SageDashboardDefineTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_link_libraries(SageDashboardDefineTest PRIVATE sage_core Qt::Test)
add_test(NAME SageDashboardDefineTest COMMAND SageDashboardDefineTest)

qt_add_executable(SageSalesFormatterTest SageSalesFormatterTest.cpp ../../SageTestTimeZone.h)
target_include_directories(SageSalesFormatterTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_link_libraries(SageSalesFormatterTest PRIVATE sage_core Qt::Test)
add_test(NAME SageSalesFormatterTest COMMAND SageSalesFormatterTest)

qt_add_executable(SageSalesPeriodRangeTest SageSalesPeriodRangeTest.cpp)
target_link_libraries(SageSalesPeriodRangeTest PRIVATE sage_core Qt::Test)
add_test(NAME SageSalesPeriodRangeTest COMMAND SageSalesPeriodRangeTest)

qt_add_executable(SageSalesSummaryTest SageSalesSummaryTest.cpp)
target_link_libraries(SageSalesSummaryTest PRIVATE sage_core Qt::Test)
add_test(NAME SageSalesSummaryTest COMMAND SageSalesSummaryTest)

qt_add_executable(SageMallSalesBoardTest SageMallSalesBoardTest.cpp)
target_link_libraries(SageMallSalesBoardTest PRIVATE sage_core Qt::Test)
add_test(NAME SageMallSalesBoardTest COMMAND SageMallSalesBoardTest)
