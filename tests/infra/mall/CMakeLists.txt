qt_add_executable(SageDemoMallSalesSourceTest SageDemoMallSalesSourceTest.cpp)
target_link_libraries(SageDemoMallSalesSourceTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageDemoMallSalesSourceTest COMMAND SageDemoMallSalesSourceTest)

qt_add_executable(SageMallSettingsRepositoryTest SageMallSettingsRepositoryTest.cpp)
qt_add_resources(SageMallSettingsRepositoryTest "sage_test_settings"
    PREFIX "/settings"
    BASE ${SAGE_SETTINGS_RESOURCE_DIR}
    FILES ${SAGE_SETTINGS_RESOURCES}
)
target_link_libraries(SageMallSettingsRepositoryTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageMallSettingsRepositoryTest COMMAND SageMallSettingsRepositoryTest)
