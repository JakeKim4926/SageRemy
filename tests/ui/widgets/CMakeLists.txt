qt_add_executable(SageStatusCardTest SageStatusCardTest.cpp)
qt_add_resources(SageStatusCardTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_link_libraries(SageStatusCardTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageStatusCardTest COMMAND SageStatusCardTest)
set_tests_properties(SageStatusCardTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageBadgeTest SageBadgeTest.cpp)
qt_add_resources(SageBadgeTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_link_libraries(SageBadgeTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageBadgeTest COMMAND SageBadgeTest)
set_tests_properties(SageBadgeTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageSalesKpiStripTest SageSalesKpiStripTest.cpp ../SageTestDashboardSales.h)
qt_add_resources(SageSalesKpiStripTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_include_directories(SageSalesKpiStripTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(SageSalesKpiStripTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageSalesKpiStripTest COMMAND SageSalesKpiStripTest)
set_tests_properties(SageSalesKpiStripTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageMallCompareCardTest SageMallCompareCardTest.cpp ../SageTestDashboardSales.h)
qt_add_resources(SageMallCompareCardTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_include_directories(SageMallCompareCardTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(SageMallCompareCardTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageMallCompareCardTest COMMAND SageMallCompareCardTest)
set_tests_properties(SageMallCompareCardTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageTableViewTest SageTableViewTest.cpp)
target_link_libraries(SageTableViewTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageTableViewTest COMMAND SageTableViewTest)
set_tests_properties(SageTableViewTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
