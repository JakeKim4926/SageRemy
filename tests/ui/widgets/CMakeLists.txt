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

qt_add_executable(SageSalesKpiStripTest SageSalesKpiStripTest.cpp ../SageTestDashboardSales.h ../SageTestToolTip.h)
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

qt_add_executable(SageSalesTrendChartTest SageSalesTrendChartTest.cpp ../SageTestDashboardSales.h)
qt_add_resources(SageSalesTrendChartTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_include_directories(SageSalesTrendChartTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(SageSalesTrendChartTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageSalesTrendChartTest COMMAND SageSalesTrendChartTest)
set_tests_properties(SageSalesTrendChartTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageSalesTrendCardTest SageSalesTrendCardTest.cpp ../SageTestDashboardSales.h)
qt_add_resources(SageSalesTrendCardTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_include_directories(SageSalesTrendCardTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(SageSalesTrendCardTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageSalesTrendCardTest COMMAND SageSalesTrendCardTest)
set_tests_properties(SageSalesTrendCardTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageTableViewTest SageTableViewTest.cpp)
target_link_libraries(SageTableViewTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageTableViewTest COMMAND SageTableViewTest)
set_tests_properties(SageTableViewTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageComboItemDelegateTest SageComboItemDelegateTest.cpp)
qt_add_resources(SageComboItemDelegateTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_link_libraries(SageComboItemDelegateTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageComboItemDelegateTest COMMAND SageComboItemDelegateTest)
set_tests_properties(SageComboItemDelegateTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageSalesPeriodBarTest SageSalesPeriodBarTest.cpp ../SageTestToolTip.h ../../SageTestTimeZone.h)
qt_add_resources(SageSalesPeriodBarTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_include_directories(SageSalesPeriodBarTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/.. ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_link_libraries(SageSalesPeriodBarTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageSalesPeriodBarTest COMMAND SageSalesPeriodBarTest)
set_tests_properties(SageSalesPeriodBarTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageFilterPillBarTest SageFilterPillBarTest.cpp)
qt_add_resources(SageFilterPillBarTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_link_libraries(SageFilterPillBarTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageFilterPillBarTest COMMAND SageFilterPillBarTest)
set_tests_properties(SageFilterPillBarTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageMallSalesTableDelegateTest SageMallSalesTableDelegateTest.cpp ../SageTestDashboardSales.h ../SageTestToolTip.h)
qt_add_resources(SageMallSalesTableDelegateTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_include_directories(SageMallSalesTableDelegateTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(SageMallSalesTableDelegateTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageMallSalesTableDelegateTest COMMAND SageMallSalesTableDelegateTest)
set_tests_properties(SageMallSalesTableDelegateTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageElidedLabelTest SageElidedLabelTest.cpp ../SageTestToolTip.h)
qt_add_resources(SageElidedLabelTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_include_directories(SageElidedLabelTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(SageElidedLabelTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageElidedLabelTest COMMAND SageElidedLabelTest)
set_tests_properties(SageElidedLabelTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageSalesBasisPopupTest SageSalesBasisPopupTest.cpp)
qt_add_resources(SageSalesBasisPopupTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_link_libraries(SageSalesBasisPopupTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageSalesBasisPopupTest COMMAND SageSalesBasisPopupTest)
set_tests_properties(SageSalesBasisPopupTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageWrappedTextTest SageWrappedTextTest.cpp)
qt_add_resources(SageWrappedTextTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_link_libraries(SageWrappedTextTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageWrappedTextTest COMMAND SageWrappedTextTest)
set_tests_properties(SageWrappedTextTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageRawTextViewTest SageRawTextViewTest.cpp)
qt_add_resources(SageRawTextViewTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_link_libraries(SageRawTextViewTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageRawTextViewTest COMMAND SageRawTextViewTest)
set_tests_properties(SageRawTextViewTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageMallErrorListTest SageMallErrorListTest.cpp)
qt_add_resources(SageMallErrorListTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_link_libraries(SageMallErrorListTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageMallErrorListTest COMMAND SageMallErrorListTest)
set_tests_properties(SageMallErrorListTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
