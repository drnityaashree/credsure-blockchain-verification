cmake_minimum_required(VERSION 3.16)
project(CredSure_Backend VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(credsure_core
    src/credsure/application/CredSureApp.cpp
    src/credsure/core/Block.cpp
    src/credsure/core/Blockchain.cpp
    src/credsure/forensic/ReportWriter.cpp
    src/credsure/issuer/TrustedIssuer.cpp
    src/credsure/models/Certificate.cpp
    src/credsure/qr/QRPayload.cpp
    src/credsure/security/HashEngine.cpp
    src/credsure/storage/CertificateRepository.cpp
    src/credsure/security/SignatureEngine.cpp
    src/credsure/detection/TamperEngine.cpp
    src/credsure/verification/VerificationEngine.cpp
    src/credsure/utils/AuditLogger.cpp
    src/credsure/utils/Config.cpp
    src/credsure/utils/FileManager.cpp
)

target_include_directories(credsure_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(credsure_core PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -pedantic>
)

add_executable(CredSure_Engine src/credsure/main.cpp)
target_link_libraries(CredSure_Engine PRIVATE credsure_core)

message(STATUS "CredSure Backend Build System Initialized")
