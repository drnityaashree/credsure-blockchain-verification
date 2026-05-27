@echo off
REM Build script for the professional CredSure C++ backend.
cd /d "%~dp0"
echo Compiling CredSure Engine...

if not exist "build" mkdir build

g++ -std=c++14 -I include ^
  src/credsure/main.cpp ^
  src/credsure/application/CredSureApp.cpp ^
  src/credsure/core/Block.cpp ^
  src/credsure/core/Blockchain.cpp ^
  src/credsure/forensic/ReportWriter.cpp ^
  src/credsure/issuer/TrustedIssuer.cpp ^
  src/credsure/models/Certificate.cpp ^
  src/credsure/qr/QRPayload.cpp ^
  src/credsure/security/HashEngine.cpp ^
  src/credsure/security/SignatureEngine.cpp ^
  src/credsure/storage/CertificateRepository.cpp ^
  src/credsure/detection/TamperEngine.cpp ^
  src/credsure/verification/VerificationEngine.cpp ^
  src/credsure/utils/AuditLogger.cpp ^
  src/credsure/utils/Config.cpp ^
  src/credsure/utils/FileManager.cpp ^
  -o build/CredSure_Engine.exe

if exist "build\CredSure_Engine.exe" (
    echo BUILD SUCCESSFUL: build\CredSure_Engine.exe
) else (
    echo BUILD FAILED
    exit /b 1
)
