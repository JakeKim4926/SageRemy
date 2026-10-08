qt_add_library(sage_infra STATIC
    infra/auth/SagePasswordHashDefine.h
    infra/auth/SagePbkdf2PasswordHasher.cpp
    infra/auth/SagePbkdf2PasswordHasher.h
    infra/db/SageDbConfig.cpp
    infra/db/SageDbConfig.h
    infra/db/SageDbConnection.cpp
    infra/db/SageDbConnection.h
    infra/db/SageDbDefine.h
    infra/db/SageSchemaInitializer.cpp
    infra/db/SageSchemaInitializer.h
    infra/db/SageUserRepository.cpp
    infra/db/SageUserRepository.h
    infra/mall/SageDemoMallSalesSource.cpp
    infra/mall/SageDemoMallSalesSource.h
    infra/mall/SageMallDefine.h
    infra/mall/SageMallSettingsRepository.cpp
    infra/mall/SageMallSettingsRepository.h
)

target_include_directories(sage_infra
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(sage_infra
    PUBLIC
        Qt::Core
        sage_core
        sage_define
    PRIVATE
        Qt::Network
        Qt::Sql
)
