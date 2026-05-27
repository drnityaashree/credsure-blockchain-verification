# CredSure - Blockchain Certificate Verification System

CredSure is a mostly pure C++ forensic certificate verification platform. It stores original certificate metadata on an immutable blockchain-style ledger, hashes certificate content with SHA-256, signs issuer records, detects modified fields, and writes audit evidence for every verification attempt.

## Professional Project Structure

```text
CredSure/
  backend/                  C++ forensic and blockchain engine
    include/credsure/       Public C++ headers grouped by domain
    src/credsure/           C++ implementations grouped by domain
  frontend/                 HTML/CSS/JS dashboard and verification pages
  scripts/                  Minimal Python bridge scripts for PDF/QR tasks
  storage/                  Runtime certificate, QR, signature, and ledger data
    certificates/generated/ Generated professional CredSure certificate PDFs
  audit/                    Verification audit trail and forensic evidence logs
  forensic/                 Generated forensic comparison reports
  logs/                     System and security logs
  docs/                     Architecture and engineering documentation
  tests/                    Future C++ unit/integration tests
  config/                   Environment and runtime configuration
  assets/                   Shared static assets
```

## Current Backend Modules

- `core`: blockchain and block mining.
- `models`: certificate data model.
- `security`: SHA-256 hashing and signature simulation.
- `detection`: tamper localization and risk scoring.
- `verification`: complete verification decision engine.
- `utils`: audit logging, file handling, and configuration helpers.
- `application`: upload workflow orchestration through C++ use cases.
- `storage`: persistent certificate ledger.
- `qr`: trusted QR payload generation.
- `forensic`: report generation.

## Build

Using the included MinGW build script:

```powershell
cd backend
.\build.bat
.\build\CredSure_Engine.exe demo
```

Or using CMake if installed:

```powershell
cmake -S backend -B backend/build
cmake --build backend/build
backend/build/Debug/CredSure_Engine.exe
```

On MinGW-style generators, the executable may be:

```powershell
backend/build/CredSure_Engine.exe
```

## Important Design Note

This project intentionally keeps the security, blockchain, forensic comparison, and verification logic in C++. Python should only be used for tasks where it is practical and unavoidable, such as PDF text extraction and webcam QR scanning.

Certificate PDF rendering is handled by `scripts/certificate_pdf_generator.py` using PyMuPDF and `qrcode`, because PDF layout/rendering is a presentation concern. The blockchain, hashes, signatures, QR payloads, and forensic decisions remain in C++.

## CLI Examples

```powershell
backend\build\CredSure_Engine.exe issue TEST-2026-001 Asha BNMIT BE CSE 2026-05-13 9.70
backend\build\CredSure_Engine.exe verify TEST-2026-001 Asha BNMIT BE CSE 2026-05-13 9.70
backend\build\CredSure_Engine.exe verify TEST-2026-001 Asha BNMIT BE CSE 2026-05-13 9.99
```

The last command simulates marks-card tampering. The system reports the original and modified GPA, hash failure, signature failure, risk score, audit entry, and forensic report path.

## Real-World Browser Workflow

Start the server:

```powershell
python server.py
```

Open:

```text
http://localhost:8080/frontend/index.html
```

Pages:

- `frontend/index.html`: landing page
- `frontend/university.html`: university uploads original certificate PDF for issuance
- `frontend/verify.html`: employer uploads submitted certificate PDF for verification
- `frontend/result.html`: verified/tampered result card
- `frontend/audit.html`: fraud analytics, ledger, and audit trail

Upload APIs:

- `POST /api/issue_pdf`: extracts PDF fields and issues a verified blockchain certificate
- `POST /api/verify_pdf`: extracts uploaded PDF fields and compares against the blockchain record
- `GET /api/issuers`: lists trusted issuer identities

The public product workflow is upload-based. Manual field APIs and CLI commands are retained only for developer smoke testing.

Trusted issuers currently simulated in C++:

- `BNMIT`
- `NPTEL`
- `COURSERA`
- `UDEMY`
- `EDX`

Students cannot register certificates on the blockchain. Issuance fails if the issuer identity is not trusted.

The realistic forgery scenario is supported:

1. Original certificate says `Student Name: Ananya Sharma`.
2. Issuer uploads it in the University Portal.
3. Attacker edits the PDF name to `Rahul Verma` but keeps the same certificate ID / QR payload.
4. Employer uploads the edited PDF in the Verification Portal.
5. CredSure reports `TAMPERED` and shows:
   - original: `Ananya Sharma`
   - uploaded: `Rahul Verma`
   - hash mismatch
   - signature failure
   - forensic report path
