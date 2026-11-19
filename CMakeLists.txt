cmake_minimum_required(VERSION 3.22)

project(SageRemy VERSION 1.1.0 LANGUAGES CXX)

set(SAGE_ORGANIZATION_NAME "Sage")
set(SAGE_APPLICATION_NAME "SageRemy")
set(SAGE_COMPANY_NAME "Sage")
set(SAGE_PRODUCT_NAME "SageRemy")
set(SAGE_COPYRIGHT "Copyright © 2026 Sage")
set(SAGE_BUNDLE_IDENTIFIER "com.sage.sageremy")
set(SAGE_QPA_PLATFORM_ARGUMENTS "" CACHE STRING "Qt platform plugin arguments used when QT_QPA_PLATFORM is not set")

enable_testing()

add_subdirectory(SageRemy)
