qt_add_executable(SageSidebarPanelTest SageSidebarPanelTest.cpp)
qt_add_resources(SageSidebarPanelTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_link_libraries(SageSidebarPanelTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageSidebarPanelTest COMMAND SageSidebarPanelTest)
set_tests_properties(SageSidebarPanelTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageHeaderPanelTest SageHeaderPanelTest.cpp)
qt_add_resources(SageHeaderPanelTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_link_libraries(SageHeaderPanelTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageHeaderPanelTest COMMAND SageHeaderPanelTest)
set_tests_properties(SageHeaderPanelTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageMallSalesTablePanelTest SageMallSalesTablePanelTest.cpp ../SageTestDashboardSales.h
    ../SageTestTablePixels.h)
qt_add_resources(SageMallSalesTablePanelTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_include_directories(SageMallSalesTablePanelTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(SageMallSalesTablePanelTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageMallSalesTablePanelTest COMMAND SageMallSalesTablePanelTest)
set_tests_properties(SageMallSalesTablePanelTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageDashboardPanelTest SageDashboardPanelTest.cpp ../SageTestDashboardSources.h
    ../SageTestDashboardSales.h ../SageTestToolTip.h ../SageTestModalDriver.h)
qt_add_resources(SageDashboardPanelTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_include_directories(SageDashboardPanelTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(SageDashboardPanelTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageDashboardPanelTest COMMAND SageDashboardPanelTest)
set_tests_properties(SageDashboardPanelTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageOrderPlacePanelTest SageOrderPlacePanelTest.cpp)
qt_add_resources(SageOrderPlacePanelTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_link_libraries(SageOrderPlacePanelTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageOrderPlacePanelTest COMMAND SageOrderPlacePanelTest)
set_tests_properties(SageOrderPlacePanelTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

qt_add_executable(SageStatusBarPanelTest SageStatusBarPanelTest.cpp ../SageTestDashboardSources.h)
qt_add_resources(SageStatusBarPanelTest "sage_test_fonts"
    PREFIX "/fonts"
    BASE ${SAGE_FONT_RESOURCE_DIR}
    FILES ${SAGE_FONT_RESOURCES}
)
target_include_directories(SageStatusBarPanelTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(SageStatusBarPanelTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageStatusBarPanelTest COMMAND SageStatusBarPanelTest)
set_tests_properties(SageStatusBarPanelTest PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
