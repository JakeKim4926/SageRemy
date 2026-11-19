qt_add_executable(SageDashboardControllerTest SageDashboardControllerTest.cpp ../SageTestDashboardSources.h
    ../SageTestDashboardSales.h ../../SageTestTimeZone.h)
target_include_directories(SageDashboardControllerTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/.. ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_link_libraries(SageDashboardControllerTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageDashboardControllerTest COMMAND SageDashboardControllerTest)
set_tests_properties(SageDashboardControllerTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
