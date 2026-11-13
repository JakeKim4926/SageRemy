qt_add_library(sage_core STATIC
    core/auth/ISagePasswordHasher.h
    core/auth/ISageUserRepository.h
    core/auth/SageAuthSession.cpp
    core/auth/SageAuthSession.h
    core/auth/SageUserDto.h
    core/auth/SageUserService.cpp
    core/auth/SageUserService.h
    core/dashboard/ISageMallConnectionChecker.h
    core/dashboard/ISageMallSalesSource.h
    core/dashboard/ISageMallSettingsRepository.h
    core/dashboard/SageDashboardDefine.h
    core/dashboard/SageMallSalesBoard.cpp
    core/dashboard/SageMallSalesBoard.h
    core/dashboard/SageMallSalesDto.h
    core/dashboard/SageMallSalesStatusDto.h
    core/dashboard/SageSalesBasis.h
    core/dashboard/SageSalesBinDto.h
    core/dashboard/SageSalesFormatter.cpp
    core/dashboard/SageSalesFormatter.h
    core/dashboard/SageSalesPeriodRange.cpp
    core/dashboard/SageSalesPeriodRange.h
    core/dashboard/SageSalesRequest.h
    core/dashboard/SageSalesSummary.cpp
    core/dashboard/SageSalesSummary.h
)

target_include_directories(sage_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(sage_core
    PUBLIC
        Qt::Core
        sage_define
)
