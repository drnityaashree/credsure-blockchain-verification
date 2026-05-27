# CredSure Implementation Guide

## Project Goal

CredSure is an upload-first certificate forgery detection system. Universities upload original PDFs. Employers upload submitted PDFs. The system extracts certificate data, checks the blockchain record, validates the QR payload, compares field-level values, and generates forensic evidence.

Manual verification is not the real workflow. Manual JSON/CLI commands exist only for developer smoke testing.

## Folder Purpose

- `backend/include/credsure`: C++ class declarations grouped by domain.
- `backend/src/credsure`: C++ class implementations.
- `frontend`: browser pages for university, employer, result, and audit workflows.
- `scripts`: small Python bridge code for PDF text extraction and QR image generation/scanning.
- `storage/blockchain`: local immutable-style certificate ledger.
- `storage/certificates/originals`: original PDFs uploaded by universities.
- `storage/certificates/generated`: professional CredSure certificate PDFs generated after trusted issuance.
- `storage/certificates/submitted`: reserved for verifier-submitted PDFs.
- `storage/certificates/signed`: generated CredSure signed certificate PDFs.
- `storage/qr_codes`: QR payload text files and generated QR images.
- `forensic/reports`: generated forensic verification reports.
- `audit`: append-only audit log.
- `docs`: architecture and learning documentation.
- `tests`: future automated tests.
- `config`, `assets`, `logs`: runtime support folders.

## Backend File Purpose

- `issuer/TrustedIssuer`: registry of trusted universities and online platforms. This is what prevents students from registering fake “original” certificates.
- `application/CredSureApp`: high-level C++ use-case layer. Issues and verifies certificates by coordinating all modules.
- `core/Block`: one mined blockchain block.
- `core/Blockchain`: ledger controller, mining simulation, chain validation, certificate lookup.
- `models/Certificate`: certificate data model, serialization, canonical payload.
- `security/HashEngine`: pure C++ SHA-256.
- `security/SignatureEngine`: educational deterministic signature interface.
- `detection/TamperEngine`: compares original vs uploaded fields and creates field differences.
- `verification/VerificationEngine`: combines blockchain, hash, signature, and tamper checks.
- `storage/CertificateRepository`: stores issued certificate records in the ledger file.
- `qr/QRPayload`: creates trusted CredSure QR payload strings.
- `scripts/certificate_pdf_generator.py`: renders original demo-safe certificate PDFs with visual QR codes.
- `forensic/ReportWriter`: writes human-readable forensic reports.
- `utils/AuditLogger`: writes audit records for issuance and verification.
- `utils/FileManager`, `utils/Config`: utility helpers.
- `main.cpp`: C++ CLI used by the Python server bridge.

## Upload Issuance Workflow

1. Trusted issuer uploads original PDF in `frontend/university.html`.
2. `server.py` receives `/api/issue_pdf`.
3. `scripts/pdf_processor.py` extracts:
   - certificate ID
   - student name
   - university
   - degree
   - branch
   - issue date
   - GPA / marks
   - QR payload text if present
4. Server resolves the issuer to a trusted identity such as `BNMIT`, `NPTEL`, `COURSERA`, `UDEMY`, or `EDX`.
5. Server calls C++:
   `CredSure_Engine issue <issuerID> ...`
6. C++ refuses the operation if the issuer is not trusted.
7. C++ generates:
   - certificate SHA-256
   - field-level hashes
   - digital signature simulation
   - mined blockchain block
   - audit entry
   - QR payload
8. Server stores:
   - original PDF
   - generated certificate PDF
   - generated signed PDF
   - QR PNG
   - QR payload text

## Certificate PDF Generation

CredSure now generates certificate PDFs automatically after a trusted issuer registers a certificate.

The renderer is `scripts/certificate_pdf_generator.py`. It uses PyMuPDF for PDF drawing and `qrcode` for QR image generation. This helper exists only for rendering. C++ remains responsible for issuer validation, blockchain storage, SHA-256, signatures, QR payload creation, and tamper detection.

Generated PDFs are saved to:

```text
storage/certificates/generated/<CERT_ID>.pdf
```

A compatibility copy is saved to:

```text
storage/certificates/signed/<CERT_ID>_signed.pdf
```

Supported original template styles:

- online course certificate
- university degree certificate
- internship certificate
- marks / grade certificate

These are original CredSure demo layouts. They do not copy Coursera, Udemy, edX, NPTEL, BNMIT, or any other branded certificate.

## Upload Verification Workflow

1. Employer uploads candidate PDF in `frontend/verify.html`.
2. `server.py` receives `/api/verify_pdf`.
3. Python extracts uploaded fields and QR payload.
4. Server calls C++:
   `CredSure_Engine verify ... [qrPayload]`
5. C++:
   - finds original blockchain record
   - recomputes uploaded certificate hash
   - validates signature
   - validates QR payload hash against uploaded content
   - compares fields one by one
   - creates verification ID
   - records detection timestamp
   - writes forensic report
6. Frontend result page shows:
   - verified or tampered
   - blockchain status
   - signature status
   - QR payload status
   - risk score
   - original vs uploaded values
   - report path

## Core Fraud Scenario

Original:

- Student Name: `Ananya Sharma`
- Certificate ID: `PDF-2026-ANANYA`

Tampered upload:

- Student Name: `Rahul Verma`
- Same certificate ID
- Same QR payload

CredSure detects:

- `Student Name` changed
- original value `Ananya Sharma`
- uploaded value `Rahul Verma`
- document hash mismatch
- signature failure
- QR payload mismatch
- timestamp
- verification ID
- forensic report path

## Trusted Issuer Model

Only trusted issuers can create blockchain source-of-truth records. Current simulated trusted issuers:

- `BNMIT` - university
- `NPTEL` - online learning platform
- `COURSERA` - online learning platform
- `UDEMY` - online learning platform
- `EDX` - online learning platform

Students are verifiers/submitted-certificate owners only. They cannot register an original certificate unless they possess a trusted issuer identity.

Developer command:

```powershell
backend\build\CredSure_Engine.exe issuers
```

## Important Learning Note

The frontend does not decide trust. The Python server does not decide trust. They only transport files and extracted text. The C++ backend performs the forensic decision logic.
