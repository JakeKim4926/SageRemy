qt_add_executable(SageDemoMallSalesSourceTest SageDemoMallSalesSourceTest.cpp SageTestMallFile.h)
target_link_libraries(SageDemoMallSalesSourceTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageDemoMallSalesSourceTest COMMAND SageDemoMallSalesSourceTest)

qt_add_executable(SageMallSettingsRepositoryTest SageMallSettingsRepositoryTest.cpp SageTestMallFile.h
    ../../SageTestTimeZone.h
)
target_include_directories(SageMallSettingsRepositoryTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../..)
qt_add_resources(SageMallSettingsRepositoryTest "sage_test_settings"
    PREFIX "/settings"
    BASE ${SAGE_SETTINGS_RESOURCE_DIR}
    FILES ${SAGE_SETTINGS_RESOURCES}
)
target_link_libraries(SageMallSettingsRepositoryTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageMallSettingsRepositoryTest COMMAND SageMallSettingsRepositoryTest)

qt_add_executable(SageBcryptTest SageBcryptTest.cpp)
target_link_libraries(SageBcryptTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageBcryptTest COMMAND SageBcryptTest)

qt_add_executable(SageMallHttpTest SageMallHttpTest.cpp SageTestMallServer.h)
target_link_libraries(SageMallHttpTest PRIVATE sage_infra Qt::Network Qt::Test)
add_test(NAME SageMallHttpTest COMMAND SageMallHttpTest)

qt_add_executable(SageMallRequestLimiterTest SageMallRequestLimiterTest.cpp)
target_link_libraries(SageMallRequestLimiterTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageMallRequestLimiterTest COMMAND SageMallRequestLimiterTest)

qt_add_executable(SageCafe24ConnectionCheckerTest SageCafe24ConnectionCheckerTest.cpp SageTestMallServer.h)
target_link_libraries(SageCafe24ConnectionCheckerTest PRIVATE sage_infra Qt::Network Qt::Test)
add_test(NAME SageCafe24ConnectionCheckerTest COMMAND SageCafe24ConnectionCheckerTest)

qt_add_executable(SageCafe24AccessTokenSourceTest
    SageCafe24AccessTokenSourceTest.cpp
    SageTestMallServer.h
    SageTestMallSales.h
    SageTestMallFile.h
)
target_link_libraries(SageCafe24AccessTokenSourceTest PRIVATE sage_infra Qt::Network Qt::Test)
add_test(NAME SageCafe24AccessTokenSourceTest COMMAND SageCafe24AccessTokenSourceTest)

qt_add_executable(SageCoupangConnectionCheckerTest SageCoupangConnectionCheckerTest.cpp SageTestMallServer.h)
target_link_libraries(SageCoupangConnectionCheckerTest PRIVATE sage_infra Qt::Network Qt::Test)
add_test(NAME SageCoupangConnectionCheckerTest COMMAND SageCoupangConnectionCheckerTest)

qt_add_executable(SageNaverConnectionCheckerTest SageNaverConnectionCheckerTest.cpp SageTestMallServer.h)
target_link_libraries(SageNaverConnectionCheckerTest PRIVATE sage_infra Qt::Network Qt::Test)
add_test(NAME SageNaverConnectionCheckerTest COMMAND SageNaverConnectionCheckerTest)

qt_add_executable(SageMallDataCheckLogTest SageMallDataCheckLogTest.cpp SageTestMallFile.h)
target_link_libraries(SageMallDataCheckLogTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageMallDataCheckLogTest COMMAND SageMallDataCheckLogTest)

qt_add_executable(SageMallProbeReportTest SageMallProbeReportTest.cpp)
target_link_libraries(SageMallProbeReportTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageMallProbeReportTest COMMAND SageMallProbeReportTest)

qt_add_executable(SageNaverApiProbeTest SageNaverApiProbeTest.cpp SageTestMallProbe.h)
target_link_libraries(SageNaverApiProbeTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageNaverApiProbeTest COMMAND SageNaverApiProbeTest)

qt_add_executable(SageCoupangApiProbeTest SageCoupangApiProbeTest.cpp SageTestMallProbe.h)
target_link_libraries(SageCoupangApiProbeTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageCoupangApiProbeTest COMMAND SageCoupangApiProbeTest)

qt_add_executable(SageCafe24ApiProbeTest SageCafe24ApiProbeTest.cpp SageTestMallProbe.h)
target_link_libraries(SageCafe24ApiProbeTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageCafe24ApiProbeTest COMMAND SageCafe24ApiProbeTest)

qt_add_executable(SageStoredMallSalesSourceTest
    SageStoredMallSalesSourceTest.cpp
    SageTestMallSales.h
    SageTestMallFile.h
    ../../SageTestTimeZone.h
)
target_include_directories(SageStoredMallSalesSourceTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_link_libraries(SageStoredMallSalesSourceTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageStoredMallSalesSourceTest COMMAND SageStoredMallSalesSourceTest)

qt_add_executable(SageNaverMallSalesSourceTest
    SageNaverMallSalesSourceTest.cpp
    SageTestMallServer.h
    SageTestMallSales.h
)
target_link_libraries(SageNaverMallSalesSourceTest PRIVATE sage_infra Qt::Network Qt::Test)
add_test(NAME SageNaverMallSalesSourceTest COMMAND SageNaverMallSalesSourceTest)

qt_add_executable(SageMallSalesSourceRouterTest
    SageMallSalesSourceRouterTest.cpp
    SageTestMallSales.h
    SageTestMallFile.h
)
target_link_libraries(SageMallSalesSourceRouterTest PRIVATE sage_infra Qt::Test)
add_test(NAME SageMallSalesSourceRouterTest COMMAND SageMallSalesSourceRouterTest)

qt_add_executable(SageCoupangMallSalesSourceTest
    SageCoupangMallSalesSourceTest.cpp
    SageTestMallServer.h
    SageTestMallSales.h
)
target_link_libraries(SageCoupangMallSalesSourceTest PRIVATE sage_infra Qt::Network Qt::Test)
add_test(NAME SageCoupangMallSalesSourceTest COMMAND SageCoupangMallSalesSourceTest)

qt_add_executable(SageCafe24MallSalesSourceTest
    SageCafe24MallSalesSourceTest.cpp
    SageTestMallServer.h
    SageTestMallSales.h
)
target_link_libraries(SageCafe24MallSalesSourceTest PRIVATE sage_infra Qt::Network Qt::Test)
add_test(NAME SageCafe24MallSalesSourceTest COMMAND SageCafe24MallSalesSourceTest)
