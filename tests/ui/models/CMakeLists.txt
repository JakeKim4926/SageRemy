qt_add_executable(SageMallSalesTableModelTest SageMallSalesTableModelTest.cpp ../SageTestDashboardSales.h
    ../SageTestToolTip.h)
target_include_directories(SageMallSalesTableModelTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(SageMallSalesTableModelTest PRIVATE sage_ui Qt::Test)
add_test(NAME SageMallSalesTableModelTest COMMAND SageMallSalesTableModelTest)
