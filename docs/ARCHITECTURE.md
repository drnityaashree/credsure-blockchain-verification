# CredSure Architecture

## 1. Why This Architecture Exists

CredSure is not a normal CRUD application. The core value is forensic trust: when a certificate is edited after issuance, the system must prove what changed and why the uploaded file cannot be trusted.

The architecture separates the project into domains so each part has one job:

- `backend/include/credsure`: C++ interfaces. These explain what each module promises.
- `backend/src/credsure`: C++ implementations. These contain the actual logic.
- `storage`: runtime data such as certificates, QR payloads, signatures, and blockchain files.
- `audit`: evidence trail for verification attempts.
- `forensic`: generated reports that explain tampering.
- `frontend`: browser dashboard only. It should not contain trust logic.
- `scripts`: small Python helpers only for PDF extraction and QR scanning.

## 2. Backend Domains

### `models`

`Certificate` represents one certificate record.

Important fields:

- `certID`: unique certificate ID.
- `studentName`, `universityName`, `degreeType`, `major`, `issueDate`, `gpa`: human-readable certificate fields.
- `pdfHash`: SHA-256 hash of the original document or canonical extracted content.
- `signature`: issuer signature over the hash.
- `publicKey`: issuer verification key.

The `toString()` function creates a canonical string used by hash and blockchain modules.

### `core`

`Block` stores a batch of certificates plus blockchain metadata:

- `index`: position in the chain.
- `timestamp`: creation time.
- `previousHash`: hash pointer to the previous block.
- `nonce`: proof-of-work number.
- `hash`: final block hash.

`Blockchain` manages the ledger:

- creates the genesis block,
- mines new blocks,
- validates hash links,
- finds a certificate by ID.

### `security`

`HashEngine` implements SHA-256 in C++.

`SignatureEngine` currently provides a deterministic signature simulation. For a production version, this module should be upgraded to RSA/ECDSA using OpenSSL or another reviewed cryptography library. The interface is already shaped so the rest of the project does not need to change when that upgrade happens.

### `detection`

`TamperEngine` compares uploaded certificate fields against the original blockchain record.

It returns:

- final authenticity flag,
- risk score,
- tampered field names,
- original vs uploaded values,
- timestamp,
- human-readable summary.

This is the module that answers: "Where did tampering happen?"

### `verification`

`VerificationEngine` combines multiple checks:

- blockchain integrity,
- certificate ID lookup,
- PDF hash match,
- signature validation,
- forensic field comparison.

It produces one final verification result for the API/frontend.

### `application`

`CredSureApp` is the use-case layer. It connects the domain modules into real workflows:

- issue certificate,
- hash certificate,
- sign certificate,
- mine blockchain record,
- persist certificate record,
- generate QR payload,
- verify uploaded certificate,
- write forensic report,
- write audit event.

This layer prevents `main.cpp`, the frontend, or future API code from directly controlling low-level modules.

### `storage`

`CertificateRepository` stores issued certificate records in `storage/blockchain/certificates.ledger`.

For this student/startup prototype, it uses a simple escaped text ledger. In a production deployment, the same interface could later be backed by SQLite, PostgreSQL, IPFS, or a real blockchain node.

### `qr`

`QRPayload` creates a text payload containing:

- certificate ID,
- original certificate hash,
- issuer signature.

The Python QR script can turn this payload into an actual QR image.

### `forensic`

`ReportWriter` writes a human-readable forensic report into `forensic/reports`.

Reports include the decision, timestamp, risk score, verification checks, and original vs uploaded values for every detected modified field.

### `utils`

`AuditLogger` writes verification events to `audit/master_audit.log`.

`FileManager` wraps filesystem operations.

`Config` centralizes runtime settings.

## 3. Data Flow

### Certificate Issuance

1. University uploads original certificate.
2. PDF extraction creates canonical certificate fields.
3. C++ `HashEngine` creates SHA-256 hash.
4. C++ `SignatureEngine` signs the hash.
5. C++ `Blockchain` stores the certificate record in a mined block.
6. QR payload is generated from certificate ID and blockchain reference.
7. Original and signed outputs are stored in `storage`.
8. `AuditLogger` records the issuance event.

### Certificate Verification

1. Employer uploads a certificate PDF.
2. Python extracts certificate fields and QR payload text from the PDF.
3. `VerificationEngine` asks `Blockchain` for the original record.
4. `TamperEngine` compares field by field.
5. Hash and signature are checked.
6. `AuditLogger` writes the event.
7. `ReportWriter` generates a forensic report.
8. Frontend displays authentic/tampered decision and forensic differences.

The verifier does not manually type certificate values. Manual JSON endpoints exist only as developer fallback tools.

## 4. Beginner Engineering Lesson

Professional projects avoid placing all code in one file because every module should have a clear responsibility.

In CredSure:

- blockchain code does not know about HTML,
- frontend code does not decide trust,
- tamper detection does not write files,
- audit logging does not mine blocks,
- PDF/QR Python scripts are bridges, not the core system.

That separation makes the project easier to test, explain, extend, and defend in a hackathon or interview.
