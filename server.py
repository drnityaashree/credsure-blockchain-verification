"""
CredSure Server v2.0 — Production Backend Bridge
=================================================
Bridges HTTP API ↔ C++ CredSure Engine.

Endpoints:
  POST /api/issue_pdf      — Upload original certificate PDF → issue on blockchain
  POST /api/verify_pdf     — Upload certificate PDF → verify against blockchain
  POST /api/issue           — Issue via JSON fields (fallback)
  POST /api/verify_fields   — Verify via JSON fields (fallback)
  GET  /api/verify?id=X     — Look up certificate by ID
  GET  /api/certificates    — List all certificates
  GET  /api/qr?id=X         — Get QR payload for certificate
  GET  /api/analytics       — Get system stats
  GET  /api/activity        — Get recent audit log entries
"""

import json
import http.server
import socketserver
import urllib.parse
import socket
import os
import subprocess
import shutil
import datetime
import traceback
import re
from email import policy
from email.parser import BytesParser
from scripts.pdf_processor import extract_certificate_data
from scripts.certificate_pdf_generator import generate_certificate_pdf

PORT = 8080
ROOT = os.path.dirname(os.path.abspath(__file__))
ENGINE = os.path.join(ROOT, "backend", "build", "CredSure_Engine.exe")
LEDGER = os.path.join(ROOT, "storage", "blockchain", "certificates.ledger")
AUDIT_LOG = os.path.join(ROOT, "audit", "master_audit.log")
API_LOG = os.path.join(ROOT, "logs", "system", "api_debug.log")


# =============================================================================
# Utilities
# =============================================================================

def ensure_runtime_dirs():
    paths = [
        os.path.join(ROOT, "data"),
        os.path.join(ROOT, "data", "uploads"),
        os.path.join(ROOT, "storage", "keys"),
        os.path.join(ROOT, "storage", "blockchain"),
        os.path.join(ROOT, "storage", "certificates", "originals"),
        os.path.join(ROOT, "storage", "certificates", "generated"),
        os.path.join(ROOT, "storage", "certificates", "submitted"),
        os.path.join(ROOT, "storage", "resumes"),
        os.path.join(ROOT, "storage", "certificates", "signed"),
        os.path.join(ROOT, "storage", "qr_codes"),
        os.path.join(ROOT, "audit"),
        os.path.join(ROOT, "forensic", "reports"),
        os.path.join(ROOT, "logs", "system"),
    ]
    for path in paths:
        os.makedirs(path, exist_ok=True)


def log_debug(event, **details):
    ensure_runtime_dirs()
    timestamp = datetime.datetime.now().isoformat(timespec="seconds")
    compact = " ".join(f"{key}={value}" for key, value in details.items() if value is not None)
    line = f"{timestamp} | {event}"
    if compact:
        line += f" | {compact}"
    print(line)
    try:
        with open(API_LOG, "a", encoding="utf-8") as f:
            f.write(line + "\n")
    except OSError:
        pass


def get_local_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("10.255.255.255", 1))
        ip = s.getsockname()[0]
    except Exception:
        ip = "127.0.0.1"
    finally:
        s.close()
    return ip


def send_json(handler, payload, status=200):
    if isinstance(payload, dict) and "success" not in payload:
        payload = {"success": 200 <= status < 400, **payload}
        if not payload["success"] and "error" not in payload:
            payload["error"] = payload.get("details") or "Request failed"
    body = json.dumps(payload).encode("utf-8")
    handler.send_response(status)
    handler.send_header("Content-type", "application/json")
    handler.send_header("Content-Length", str(len(body)))
    handler.send_header("Access-Control-Allow-Origin", "*")
    handler.end_headers()
    handler.wfile.write(body)


def read_json(handler):
    content_length = int(handler.headers.get("content-length", 0))
    if content_length <= 0:
        return {}
    raw = handler.rfile.read(content_length).decode("utf-8")
    return json.loads(raw or "{}")


# =============================================================================
# Ledger I/O  (pipe-delimited, matches Certificate::serialize())
# =============================================================================

def split_escaped(line):
    fields = []
    current = []
    escaping = False
    for ch in line.rstrip("\n"):
        if escaping:
            if ch == "n":
                current.append("\n")
            elif ch == "r":
                current.append("\r")
            else:
                current.append(ch)
            escaping = False
        elif ch == "\\":
            escaping = True
        elif ch == "|":
            fields.append("".join(current))
            current = []
        else:
            current.append(ch)
    fields.append("".join(current))
    return fields


def read_certificates():
    certificates = []
    if not os.path.exists(LEDGER):
        return certificates

    with open(LEDGER, "r", encoding="utf-8", errors="ignore") as f:
        for line in f:
            if not line.strip():
                continue
            fields = split_escaped(line)
            if len(fields) < 10:
                continue
            if len(fields) >= 14:
                certificates.append({
                    "certID": fields[0],
                    "studentName": fields[1],
                    "universityName": fields[2],
                    "issuerID": fields[3],
                    "issuerName": fields[4],
                    "issuerType": fields[5],
                    "degreeType": fields[6],
                    "major": fields[7],
                    "issueDate": fields[8],
                    "gpa": fields[9],
                    "pdfHash": fields[10],
                    "signature": fields[11],
                    "publicKey": fields[12],
                    "fieldHashes": fields[13],
                })
            else:
                certificates.append({
                    "certID": fields[0],
                    "studentName": fields[1],
                    "universityName": fields[2],
                    "issuerID": fields[2],
                    "issuerName": fields[2],
                    "issuerType": "LEGACY",
                    "degreeType": fields[3],
                    "major": fields[4],
                    "issueDate": fields[5],
                    "gpa": fields[6],
                    "pdfHash": fields[7],
                    "signature": fields[8],
                    "publicKey": fields[9],
                    "fieldHashes": fields[10] if len(fields) > 10 else "",
                })
    return certificates


def find_certificate(cert_id):
    for cert in reversed(read_certificates()):
        if cert["certID"] == cert_id:
            return cert
    return None


# =============================================================================
# Engine Output Parsing
# =============================================================================

def parse_engine_verification(output):
    """Parse the structured stdout from CredSure_Engine verify."""
    parsed = {
        "raw": output,
        "authentic": False,
        "decision": "",
        "riskScore": 0,
        "tamperedFields": [],
        "fieldDifferences": [],
        "reportPath": "",
        "verificationId": "",
        "qrPayloadMatched": False,
        "blockchainValid": False,
        "hashMatched": False,
        "signatureValid": False,
        "detectionTime": "",
    }
    for line in output.splitlines():
        line = line.strip()
        if line.startswith("Verification ID:"):
            parsed["verificationId"] = line.split(":", 1)[1].strip()
        elif line.startswith("Decision:"):
            parsed["decision"] = line.split(":", 1)[1].strip()
        elif line.startswith("Authentic:"):
            parsed["authentic"] = line.endswith("YES")
        elif line.startswith("Blockchain Valid:"):
            parsed["blockchainValid"] = line.endswith("YES")
        elif line.startswith("Hash Matched:"):
            parsed["hashMatched"] = line.endswith("YES")
        elif line.startswith("Signature Valid:"):
            parsed["signatureValid"] = line.endswith("YES")
        elif line.startswith("QR Payload Match:"):
            parsed["qrPayloadMatched"] = line.endswith("YES")
        elif line.startswith("Risk Score:"):
            value = line.split(":", 1)[1].strip().replace("%", "")
            try:
                parsed["riskScore"] = float(value)
            except ValueError:
                parsed["riskScore"] = 0
        elif line.startswith("Detection Time:"):
            parsed["detectionTime"] = line.split(":", 1)[1].strip()
        elif line.startswith("Tampered Field:"):
            # Format: "Tampered Field: Student Name | Original: Rahul | Uploaded: Aman"
            rest = line.split(":", 1)[1].strip()
            parts = [p.strip() for p in rest.split("|")]
            diff = {"fieldName": parts[0]}
            for p in parts[1:]:
                if p.startswith("Original:"):
                    diff["originalValue"] = p.split(":", 1)[1].strip()
                elif p.startswith("Uploaded:"):
                    diff["modifiedValue"] = p.split(":", 1)[1].strip()
            parsed["tamperedFields"].append(rest)
            parsed["fieldDifferences"].append(diff)
        elif line.startswith("Report:"):
            parsed["reportPath"] = line.split(":", 1)[1].strip()

    return parsed


def parse_engine_issue(output):
    """Parse the structured stdout from CredSure_Engine issue."""
    parsed = {}
    for line in output.splitlines():
        line = line.strip()
        if line.startswith("Certificate ID:"):
            parsed["certID"] = line.split(":", 1)[1].strip()
        elif line.startswith("Student:"):
            parsed["studentName"] = line.split(":", 1)[1].strip()
        elif line.startswith("Issuer ID:"):
            parsed["issuerID"] = line.split(":", 1)[1].strip()
        elif line.startswith("Issuer Name:"):
            parsed["issuerName"] = line.split(":", 1)[1].strip()
        elif line.startswith("Issuer Type:"):
            parsed["issuerType"] = line.split(":", 1)[1].strip()
        elif line.startswith("University:"):
            parsed["universityName"] = line.split(":", 1)[1].strip()
        elif line.startswith("SHA256:"):
            parsed["pdfHash"] = line.split(":", 1)[1].strip()
        elif line.startswith("Signature:"):
            parsed["signature"] = line.split(":", 1)[1].strip()
        elif line.startswith("Public Key:"):
            parsed["publicKey"] = line.split(":", 1)[1].strip()
        elif line.startswith("Field Hashes:"):
            parsed["fieldHashes"] = line.split(":", 1)[1].strip()
    return parsed


# =============================================================================
# Certificate Field Extraction / Normalization
# =============================================================================

def normalize_extracted_certificate(extracted):
    university = first_present(extracted, "universityName", "university", "issuerName") or "Unknown"
    issuer_id = first_present(extracted, "issuerID", "authorityNode") or infer_issuer_id(university)
    degree = first_present(extracted, "degreeType", "degree", "courseName", "course") or "General Credential"
    return {
        "certID": first_present(extracted, "certID", "uniqueID") or "Unknown",
        "studentName": extracted.get("studentName") or "Unknown",
        "universityName": university,
        "issuerID": issuer_id,
        "degreeType": degree,
        "major": extracted.get("major") or "General",
        "issueDate": first_present(extracted, "issueDate", "year") or "Not Available",
        "gpa": first_present(extracted, "gpa", "cgpa", "grade", "score") or "Not Applicable",
    }


def first_present(source, *keys):
    for key in keys:
        value = source.get(key)
        if value is None:
            continue
        text = str(value).strip()
        if text and text.lower() not in {"unknown", "none", "null", "n/a", "na"}:
            return text
    return ""


def validate_extracted_certificate(cert, workflow="issue"):
    if workflow == "verify":
        required = ["certID"]
    else:
        required = ["certID", "studentName", "universityName", "issuerID", "degreeType"]
    missing = [key for key in required if not cert.get(key) or cert.get(key) == "Unknown"]
    return missing


def infer_issuer_id(name):
    compact = "".join(ch.lower() for ch in str(name) if ch.isalnum())
    mapping = {
        "bnmit": "BNMIT",
        "nptel": "NPTEL",
        "coursera": "COURSERA",
        "udemy": "UDEMY",
        "edx": "EDX",
        "infosys": "INFOSYS",
        "springboard": "SPRINGBOARD",
        "wingspan": "INFOSYS",
        "onwingspan": "INFOSYS",
        "bnminstitute": "BNMIT",
        "bnm": "BNMIT",
    }
    for token, issuer_id in mapping.items():
        if token in compact:
            return issuer_id
    return "Unknown"


# =============================================================================
# PDF Upload Handling
# =============================================================================

def extract_uploaded_pdf(handler, upload_name):
    log_debug("upload.received", workflow=upload_name)
    content_type = handler.headers.get("content-type", "")
    if not content_type.startswith("multipart/form-data") or "boundary=" not in content_type:
        return None, {"error": "Expected multipart/form-data"}

    content_length = int(handler.headers.get("content-length", 0))
    log_debug("upload.read_started", workflow=upload_name, bytes=content_length)
    raw_data = handler.rfile.read(content_length)

    synthetic_message = (
        f"Content-Type: {content_type}\r\nMIME-Version: 1.0\r\n\r\n".encode("utf-8")
        + raw_data
    )
    message = BytesParser(policy=policy.default).parsebytes(synthetic_message)

    pdf_content = None
    form_fields = {}
    filename = "certificate.pdf"
    for part in message.iter_parts():
        disposition = part.get_content_disposition()
        name = part.get_param("name", header="content-disposition")
        if disposition == "form-data" and name in ("certificate", "pdf", "file"):
            payload = part.get_payload(decode=True)
            pdf_content = payload
            filename = part.get_filename() or filename
        elif disposition == "form-data" and name:
            payload = part.get_payload(decode=True) or b""
            form_fields[name] = payload.decode("utf-8", errors="ignore").strip()

    if pdf_content is None:
        return None, {"error": "No certificate PDF provided"}

    upload_dir = os.path.join(ROOT, "data", "uploads")
    os.makedirs(upload_dir, exist_ok=True)
    safe_name = "".join(ch if ch.isalnum() or ch in ".-_" else "_" for ch in filename)
    path = os.path.join(upload_dir, f"{upload_name}_{safe_name}")
    with open(path, "wb") as f:
        f.write(pdf_content)

    log_debug("upload.file_saved", workflow=upload_name, filename=safe_name, path=os.path.relpath(path, ROOT))
    log_debug("extraction.started", workflow=upload_name, path=os.path.relpath(path, ROOT))
    extracted = extract_certificate_data(path)
    if "error" in extracted:
        log_debug("extraction.failed", workflow=upload_name, error=extracted.get("error"))
        return None, {"error": extracted["error"], "extracted": extracted}
    for key in ("issuerID", "authorityNode", "issuerName", "universityName"):
        if form_fields.get(key):
            extracted[key] = form_fields[key]

    certificate = normalize_extracted_certificate(extracted)
    log_debug("extraction.completed", workflow=upload_name, certID=certificate.get("certID"), issuerID=certificate.get("issuerID"))
    return path, {"extracted": extracted, "certificate": certificate}


def extract_uploaded_resume(handler):
    log_debug("resume_upload.received")
    content_type = handler.headers.get("content-type", "")
    if not content_type.startswith("multipart/form-data") or "boundary=" not in content_type:
        return None, {"error": "Expected multipart/form-data"}

    content_length = int(handler.headers.get("content-length", 0))
    raw_data = handler.rfile.read(content_length)
    synthetic_message = (
        f"Content-Type: {content_type}\r\nMIME-Version: 1.0\r\n\r\n".encode("utf-8")
        + raw_data
    )
    message = BytesParser(policy=policy.default).parsebytes(synthetic_message)

    resume_content = None
    filename = "resume.pdf"
    for part in message.iter_parts():
        disposition = part.get_content_disposition()
        name = part.get_param("name", header="content-disposition")
        if disposition == "form-data" and name in ("resume", "pdf", "file"):
            resume_content = part.get_payload(decode=True)
            filename = part.get_filename() or filename
            break

    if resume_content is None:
        return None, {"error": "No resume file provided"}

    safe_name = "".join(ch if ch.isalnum() or ch in ".-_" else "_" for ch in filename)
    resume_dir = os.path.join(ROOT, "storage", "resumes")
    os.makedirs(resume_dir, exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d%H%M%S")
    path = os.path.join(resume_dir, f"{stamp}_{safe_name}")
    with open(path, "wb") as f:
        f.write(resume_content)

    try:
        if safe_name.lower().endswith(".pdf"):
            import PyPDF2
            with open(path, "rb") as f:
                reader = PyPDF2.PdfReader(f)
                text = "\n".join((page.extract_text() or "") for page in reader.pages)
        else:
            text = resume_content.decode("utf-8", errors="ignore")
    except Exception as exc:
        log_debug("resume_upload.extraction_failed", error=str(exc))
        return None, {"error": f"Could not extract resume text: {exc}"}

    if not text.strip():
        return None, {"error": "Resume text could not be extracted"}

    return path, {"filename": safe_name, "text": text}


def normalize_for_match(value):
    return re.sub(r"[^a-z0-9]+", "", str(value or "").lower())


def extract_resume_claims(text):
    compact_text = re.sub(r"\s+", " ", text or " ").strip()
    candidate_name = ""
    name_match = re.search(
        r"(?:^|\n)\s*(?:Name|Candidate Name)\s*[:\-]\s*([A-Za-z][A-Za-z .'-]{2,60})",
        text or "",
        re.IGNORECASE,
    )
    if name_match:
        candidate_name = name_match.group(1).strip()
    else:
        for line in (text or "").splitlines()[:8]:
            clean = line.strip()
            if re.fullmatch(r"[A-Za-z][A-Za-z .'-]{3,60}", clean) and len(clean.split()) <= 4:
                candidate_name = clean
                break

    certificate_ids = []
    for match in re.findall(r"\b[A-Z]{2,}[A-Z0-9]*(?:-[A-Z0-9]+){2,}\b", text or ""):
        if not re.fullmatch(r"\d{4}-\d{2}-\d{2}", match):
            certificate_ids.append(match)

    gpa_claims = re.findall(
        r"(?:CGPA|GPA|Grade|Score)\s*[:\-]?\s*([0-9]{1,2}(?:\.[0-9]{1,2})?|[A-F][+-]?|[0-9]{1,3}%)",
        text or "",
        re.IGNORECASE,
    )

    issuer_mentions = []
    for issuer in ("BNMIT", "NPTEL", "Coursera", "Udemy", "edX", "Infosys", "Springboard"):
        if re.search(rf"\b{re.escape(issuer)}\b", compact_text, re.IGNORECASE):
            issuer_mentions.append(issuer)

    return {
        "candidateName": candidate_name,
        "certificateIDs": list(dict.fromkeys(certificate_ids)),
        "gpaClaims": list(dict.fromkeys(gpa_claims)),
        "issuerMentions": issuer_mentions,
        "textLength": len(text or ""),
    }


def values_match(left, right):
    normalized_left = normalize_for_match(left)
    normalized_right = normalize_for_match(right)
    return bool(normalized_left and normalized_right and (
        normalized_left == normalized_right or
        normalized_left in normalized_right or
        normalized_right in normalized_left
    ))


def cert_id_from_payload(payload):
    match = re.search(r"CERT_ID=([^|&\s]+)", str(payload or ""), re.IGNORECASE)
    return match.group(1).strip() if match else ""


def correlate_certificate_record(uploaded_cert, extracted_qr=""):
    """Find the issued record that best matches an uploaded/tampered certificate."""
    qr_cert_id = cert_id_from_payload(extracted_qr)
    if qr_cert_id:
        record = find_certificate(qr_cert_id)
        if record:
            return record, "qr_payload"

    best_record = None
    best_score = 0
    for record in reversed(read_certificates()):
        score = 0
        if values_match(uploaded_cert.get("issuerID"), record.get("issuerID")):
            score += 50
        if values_match(uploaded_cert.get("universityName"), record.get("universityName")):
            score += 40
        if values_match(uploaded_cert.get("degreeType"), record.get("degreeType")):
            score += 45
        if values_match(uploaded_cert.get("major"), record.get("major")):
            score += 20
        if values_match(uploaded_cert.get("issueDate"), record.get("issueDate")):
            score += 35
        if values_match(uploaded_cert.get("gpa"), record.get("gpa")):
            score += 25
        if values_match(uploaded_cert.get("studentName"), record.get("studentName")):
            score += 10

        if score > best_score:
            best_score = score
            best_record = record

    return (best_record, "field_correlation") if best_record and best_score >= 120 else (None, "")


def align_uploaded_for_verification(uploaded_cert, blockchain_record):
    """Use the matched record ID and normalize equivalent fields before comparison."""
    aligned = dict(uploaded_cert)
    if not blockchain_record:
        return aligned

    aligned["certID"] = blockchain_record.get("certID", aligned.get("certID"))
    for key in ("issuerID", "universityName", "degreeType", "major", "issueDate", "gpa"):
        if values_match(aligned.get(key), blockchain_record.get(key)):
            aligned[key] = blockchain_record.get(key)
    return aligned


def analyze_resume_text(text, filename):
    claims = extract_resume_claims(text)
    ledger = {cert["certID"]: cert for cert in read_certificates()}
    suspicious = []
    credential_checks = []
    risk_score = 18

    if not claims["certificateIDs"]:
        suspicious.append("Resume contains no CredSure certificate IDs for blockchain verification")
        risk_score += 34

    for cert_id in claims["certificateIDs"]:
        record = ledger.get(cert_id)
        if not record:
            suspicious.append(f"Certificate ID {cert_id} was claimed but is not present in the blockchain ledger")
            credential_checks.append({
                "certID": cert_id,
                "status": "UNREGISTERED",
                "risk": "High",
                "issues": ["No blockchain record found"],
            })
            risk_score += 30
            continue

        issues = []
        if claims["candidateName"] and not values_match(claims["candidateName"], record.get("studentName")):
            issues.append(
                f"Candidate name mismatch: resume says {claims['candidateName']}, blockchain says {record.get('studentName')}"
            )
            risk_score += 24

        if claims["gpaClaims"] and record.get("gpa"):
            record_gpa = normalize_for_match(record.get("gpa"))
            claim_values = [normalize_for_match(value) for value in claims["gpaClaims"]]
            if record_gpa and record_gpa not in claim_values:
                issues.append(
                    f"GPA/score mismatch: resume claims {', '.join(claims['gpaClaims'])}, blockchain says {record.get('gpa')}"
                )
                risk_score += 18

        if issues:
            suspicious.extend(issues)

        credential_checks.append({
            "certID": cert_id,
            "status": "SUSPICIOUS" if issues else "VERIFIED",
            "studentName": record.get("studentName"),
            "issuerName": record.get("issuerName") or record.get("universityName"),
            "degreeType": record.get("degreeType"),
            "major": record.get("major"),
            "gpa": record.get("gpa"),
            "issues": issues,
        })

    if claims["issuerMentions"] and not claims["certificateIDs"]:
        suspicious.append(
            "Resume mentions credential issuers but does not include certificate IDs that can be verified"
        )
        risk_score += 10

    risk_score = min(100, max(0, risk_score))
    trust_score = max(0, 100 - risk_score)
    if risk_score >= 75:
        fraud_risk = "High"
    elif risk_score >= 45:
        fraud_risk = "Medium"
    else:
        fraud_risk = "Low"

    verified_count = len([item for item in credential_checks if item["status"] == "VERIFIED"])
    if credential_checks and verified_count == len(credential_checks) and risk_score < 35:
        summary = "Resume credentials matched blockchain evidence"
    elif suspicious:
        summary = "Resume contains credential claims that need review"
    else:
        summary = "Resume has limited verifiable credential evidence"

    timestamp = datetime.datetime.now().isoformat(timespec="seconds")
    audit_line = (
        f"{timestamp}|RESUME_ANALYSIS|{fraud_risk.upper()}|{filename}|"
        f"Trust={trust_score}|Risk={risk_score}|Verified={verified_count}"
    )
    with open(AUDIT_LOG, "a", encoding="utf-8") as f:
        f.write(audit_line + "\n")

    return {
        "summary": summary,
        "trustScore": trust_score,
        "riskScore": risk_score,
        "fraudRisk": fraud_risk,
        "claims": claims,
        "credentialChecks": credential_checks,
        "suspiciousClaims": suspicious,
        "verifiedCredentials": verified_count,
        "analyzedAt": timestamp,
    }


# =============================================================================
# C++ Engine Bridge
# =============================================================================

def run_engine(args):
    log_debug("engine.started", command=" ".join(args))
    if not os.path.exists(ENGINE):
        log_debug("engine.missing", path=ENGINE)
        return {
            "ok": False,
            "stdout": "",
            "stderr": "C++ engine not built. Run backend\\build.bat first.",
        }

    result = subprocess.run(
        [ENGINE] + args,
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    log_debug("engine.completed", command=args[0] if args else "", returncode=result.returncode)
    return {
        "ok": result.returncode == 0,
        "stdout": result.stdout,
        "stderr": result.stderr,
    }


# =============================================================================
# QR Payload
# =============================================================================

def get_qr_payload(cert_id):
    if not cert_id:
        return ""
    path = os.path.join(ROOT, "storage", "qr_codes", f"{cert_id}.qrpayload")
    if not os.path.exists(path):
        return ""
    with open(path, "r", encoding="utf-8", errors="ignore") as f:
        return f.read().strip()


def build_qr_payload(certificate):
    if not certificate:
        return ""
    cert_id = str(certificate.get("certID", "")).strip()
    pdf_hash = str(certificate.get("pdfHash", "")).strip()
    signature = str(certificate.get("signature", "")).strip()
    if not cert_id or not pdf_hash or not signature:
        return ""
    return f"CREDSURE|CERT_ID={cert_id}|HASH={pdf_hash}|SIGNATURE={signature}"


def persist_qr_payload(cert_id, qr_payload):
    if not cert_id or not qr_payload:
        return
    try:
        qr_dir = os.path.join(ROOT, "storage", "qr_codes")
        os.makedirs(qr_dir, exist_ok=True)
        path = os.path.join(qr_dir, f"{cert_id}.qrpayload")
        with open(path, "w", encoding="utf-8") as f:
            f.write(qr_payload + "\n")
    except OSError:
        pass


def generate_qr_image(qr_payload, cert_id):
    """Generate a real QR code PNG image using the Python qrcode library."""
    qr_dir = os.path.join(ROOT, "storage", "qr_codes")
    os.makedirs(qr_dir, exist_ok=True)
    qr_png = os.path.join(qr_dir, f"{cert_id}.png")
    try:
        import qrcode
        qr = qrcode.QRCode(
            version=1,
            error_correction=qrcode.constants.ERROR_CORRECT_H,
            box_size=10,
            border=4,
        )
        qr.add_data(qr_payload)
        qr.make(fit=True)
        img = qr.make_image(fill_color="black", back_color="white")
        img.save(qr_png)
    except ImportError:
        # Fallback to subprocess
        subprocess.run(
            ["python", os.path.join(ROOT, "scripts", "qr_engine.py"), "gen", qr_payload, qr_png],
            cwd=ROOT, capture_output=True, text=True,
        )
    return qr_png


# =============================================================================
# Signed PDF Generation
# =============================================================================

def write_signed_pdf(path, certificate, qr_payload):
    """Generate a polished certificate PDF with an embedded visual QR code."""
    generate_certificate_pdf(
        certificate,
        qr_payload,
        path,
        verification_url=f"http://localhost:{PORT}/frontend/verify.html",
    )


# =============================================================================
# Package Issued Certificate (save originals, signed, QR)
# =============================================================================

def package_issued_certificate(uploaded_path, certificate, qr_payload):
    cert_id = certificate["certID"]
    if not qr_payload:
        qr_payload = build_qr_payload(certificate)
        persist_qr_payload(cert_id, qr_payload)
    os.makedirs(os.path.join(ROOT, "storage", "certificates", "originals"), exist_ok=True)
    os.makedirs(os.path.join(ROOT, "storage", "certificates", "generated"), exist_ok=True)
    os.makedirs(os.path.join(ROOT, "storage", "certificates", "signed"), exist_ok=True)

    original_path = os.path.join(ROOT, "storage", "certificates", "originals", f"{cert_id}.pdf")
    generated_path = os.path.join(ROOT, "storage", "certificates", "generated", f"{cert_id}.pdf")
    signed_path = os.path.join(ROOT, "storage", "certificates", "signed", f"{cert_id}_signed.pdf")

    if uploaded_path and os.path.exists(uploaded_path):
        shutil.copyfile(uploaded_path, original_path)

    write_signed_pdf(generated_path, certificate, qr_payload)
    shutil.copyfile(generated_path, signed_path)
    qr_png = generate_qr_image(qr_payload, cert_id)

    return {
        "originalPdf": os.path.relpath(original_path, ROOT),
        "generatedPdf": os.path.relpath(generated_path, ROOT),
        "signedPdf": os.path.relpath(signed_path, ROOT),
        "qrImage": os.path.relpath(qr_png, ROOT),
    }


# =============================================================================
# Stats
# =============================================================================

def get_stats():
    total_certificates = len(read_certificates())

    fraud_events = 0
    issued_events = 0
    resume_events = 0
    if os.path.exists(AUDIT_LOG):
        with open(AUDIT_LOG, "r", encoding="utf-8", errors="ignore") as f:
            lines = [line for line in f if line.strip()]
        fraud_events = len([line for line in lines if "|TAMPERED|" in line])
        issued_events = len([line for line in lines if "|ISSUED|" in line])
        resume_events = len([line for line in lines if "|RESUME_ANALYSIS|" in line])

    return {
        "total_certificates": total_certificates,
        "fraud_events": fraud_events,
        "issued_events": issued_events,
        "resume_events": resume_events,
        "health_score": 100 if fraud_events == 0 else max(70, 100 - fraud_events),
    }


# =============================================================================
# HTTP Handler
# =============================================================================

class VerifyHandler(http.server.SimpleHTTPRequestHandler):
    def do_OPTIONS(self):
        self.send_response(204)
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET,POST,OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type")
        self.end_headers()

    # =========================================================================
    # POST endpoints
    # =========================================================================
    def do_POST(self):
        try:
            self._handle_POST()
        except Exception as exc:
            log_debug("api.exception", method="POST", path=self.path, error=str(exc))
            log_debug("api.traceback", trace=traceback.format_exc().replace("\n", "\\n"))
            send_json(self, {"error": str(exc)}, status=500)

    def _handle_POST(self):
        parsed_path = urllib.parse.urlparse(self.path)
        log_debug("request.received", method="POST", path=parsed_path.path)

        # -----------------------------------------------------------------
        # 1. ISSUE VIA PDF UPLOAD (primary workflow)
        # -----------------------------------------------------------------
        if parsed_path.path == "/api/issue_pdf":
            uploaded_path, parsed = extract_uploaded_pdf(self, "issue")
            if "error" in parsed:
                log_debug("issue_pdf.failed", stage="upload_or_extract", error=parsed.get("error"))
                send_json(self, parsed, status=400)
                return

            cert = parsed["certificate"]
            log_debug("issue_pdf.validation_started", certID=cert.get("certID"), issuerID=cert.get("issuerID"))
            missing = validate_extracted_certificate(cert, "issue")
            if missing:
                log_debug("issue_pdf.failed", stage="validation", missing=",".join(missing))
                send_json(self, {
                    "error": "Could not extract all required certificate fields",
                    "missing": missing,
                    "extracted": parsed["extracted"],
                }, status=422)
                return

            # Call C++ engine to issue
            log_debug("issue_pdf.blockchain_issue_started", certID=cert["certID"], issuerID=cert["issuerID"])
            result = run_engine([
                "issue",
                cert["issuerID"],
                cert["certID"],
                cert["studentName"],
                cert["universityName"],
                cert["degreeType"],
                cert["major"],
                cert["issueDate"],
                cert["gpa"],
            ])
            if not result["ok"]:
                log_debug("issue_pdf.failed", stage="engine", error=result["stderr"] or "Issue failed")
                send_json(self, {"error": result["stderr"] or "Issue failed", "stdout": result["stdout"]}, status=500)
                return

            # Parse engine output to get hash/signature
            engine_data = parse_engine_issue(result["stdout"])

            # Read the full certificate from the ledger (now with all crypto fields)
            certificate = find_certificate(cert["certID"])
            if not certificate:
                certificate = cert
                certificate.update(engine_data)

            qr_payload = get_qr_payload(cert["certID"]) or build_qr_payload(certificate)
            persist_qr_payload(cert["certID"], qr_payload)

            # Generate QR image and signed PDF
            package = package_issued_certificate(uploaded_path, certificate, qr_payload)
            log_debug("issue_pdf.completed", certID=cert["certID"], generated=package.get("generatedPdf"))

            send_json(self, {
                "message": "Certificate issued on blockchain successfully",
                "output": result["stdout"],
                "certificate": certificate,
                "extracted": parsed["extracted"],
                "qrPayload": qr_payload,
                "package": package,
            })
            return

        # -----------------------------------------------------------------
        # 2. ISSUE VIA JSON (fallback for manual entry)
        # -----------------------------------------------------------------
        if parsed_path.path == "/api/issue":
            try:
                data = read_json(self)
            except json.JSONDecodeError:
                send_json(self, {"error": "Invalid JSON"}, status=400)
                return

            required = ["certID", "studentName", "universityName", "degreeType", "major", "issueDate", "gpa"]
            missing = [key for key in required if not str(data.get(key, "")).strip()]
            issuer_id = data.get("issuerID") or infer_issuer_id(data.get("universityName", ""))
            if issuer_id == "Unknown":
                missing.append("issuerID")
            if missing:
                send_json(self, {"error": "Missing fields", "fields": missing}, status=400)
                return

            result = run_engine([
                "issue",
                issuer_id,
                data["certID"],
                data["studentName"],
                data["universityName"],
                data["degreeType"],
                data["major"],
                data["issueDate"],
                data["gpa"],
            ])
            if not result["ok"]:
                send_json(self, {"error": result["stderr"] or "Issue failed"}, status=500)
                return

            certificate = find_certificate(data["certID"])
            if not certificate:
                certificate = {
                    "certID": data["certID"],
                    "studentName": data["studentName"],
                    "universityName": data["universityName"],
                    "issuerID": issuer_id,
                    "issuerName": data["studentName"], # fallback
                    "issuerType": "UNIVERSITY",
                    "degreeType": data["degreeType"],
                    "major": data["major"],
                    "issueDate": data["issueDate"],
                    "gpa": data["gpa"],
                }
                # update with parsed engine outputs if needed
                engine_data = parse_engine_issue(result["stdout"])
                certificate.update(engine_data)

            qr_payload = get_qr_payload(data["certID"]) or build_qr_payload(certificate)
            persist_qr_payload(data["certID"], qr_payload)

            # Generate QR image and signed PDF automatically
            package = package_issued_certificate(None, certificate, qr_payload)

            send_json(self, {
                "message": "Certificate issued successfully",
                "output": result["stdout"],
                "certificate": certificate,
                "qrPayload": qr_payload,
                "package": package,
            })
            return

        # -----------------------------------------------------------------
        # 3. VERIFY VIA PDF UPLOAD (primary verification workflow)
        # -----------------------------------------------------------------
        if parsed_path.path == "/api/verify_pdf":
            _, parsed = extract_uploaded_pdf(self, "verify")
            if "error" in parsed:
                log_debug("verify_pdf.failed", stage="upload_or_extract", error=parsed.get("error"))
                send_json(self, parsed, status=400)
                return

            cert = parsed["certificate"]
            log_debug("verify_pdf.validation_started", certID=cert.get("certID"))
            missing = validate_extracted_certificate(cert, "verify")
            if missing:
                log_debug("verify_pdf.failed", stage="validation", missing=",".join(missing))
                send_json(self, {
                    "error": "Could not extract all required certificate fields",
                    "missing": missing,
                    "extracted": parsed["extracted"],
                }, status=422)
                return

            # Extract QR payload from the uploaded PDF text
            extracted_qr = parsed["extracted"].get("qrPayload", "")
            blockchain_record = find_certificate(cert["certID"])
            correlation_method = "certificate_id" if blockchain_record else ""
            if not blockchain_record:
                blockchain_record, correlation_method = correlate_certificate_record(cert, extracted_qr)
                if blockchain_record:
                    log_debug(
                        "verify_pdf.correlated_record",
                        extractedCertID=cert.get("certID"),
                        matchedCertID=blockchain_record.get("certID"),
                        method=correlation_method,
                    )
                    cert = align_uploaded_for_verification(cert, blockchain_record)
                    if not extracted_qr:
                        extracted_qr = get_qr_payload(cert["certID"]) or build_qr_payload(blockchain_record)

            log_debug("verify_pdf.blockchain_lookup_started", certID=cert["certID"])
            result = run_engine([
                "verify",
                cert["certID"],
                cert["studentName"],
                cert["universityName"],
                cert["degreeType"],
                cert["major"],
                cert["issueDate"],
                cert["gpa"],
                extracted_qr,
            ])

            report = result["stdout"] if result["ok"] else result["stderr"]
            verification = parse_engine_verification(report)
            verification["extracted"] = cert
            verification["qrPayload"] = get_qr_payload(cert["certID"]) or build_qr_payload(blockchain_record)
            verification["blockchainRecord"] = blockchain_record
            verification["correlationMethod"] = correlation_method
            log_debug(
                "verify_pdf.completed",
                certID=cert["certID"],
                decision=verification.get("decision"),
                authentic=verification.get("authentic"),
                riskScore=verification.get("riskScore"),
            )

            send_json(self, verification)
            return

        # -----------------------------------------------------------------
        # 4. RESUME FRAUD ANALYSIS
        # -----------------------------------------------------------------
        if parsed_path.path == "/api/analyze_resume":
            uploaded_path, parsed = extract_uploaded_resume(self)
            if "error" in parsed:
                log_debug("resume_analysis.failed", stage="upload_or_extract", error=parsed.get("error"))
                send_json(self, parsed, status=400)
                return

            analysis = analyze_resume_text(parsed["text"], parsed["filename"])
            analysis["filename"] = parsed["filename"]
            analysis["storedPath"] = os.path.relpath(uploaded_path, ROOT) if uploaded_path else ""
            log_debug(
                "resume_analysis.completed",
                filename=parsed["filename"],
                fraudRisk=analysis.get("fraudRisk"),
                trustScore=analysis.get("trustScore"),
            )
            send_json(self, analysis)
            return

        # -----------------------------------------------------------------
        # 5. VERIFY VIA JSON (fallback)
        # -----------------------------------------------------------------
        if parsed_path.path == "/api/verify_fields":
            try:
                data = read_json(self)
            except json.JSONDecodeError:
                send_json(self, {"error": "Invalid JSON"}, status=400)
                return

            required = ["certID", "studentName", "universityName", "degreeType", "major", "issueDate", "gpa"]
            missing = [key for key in required if not str(data.get(key, "")).strip()]
            if missing:
                send_json(self, {"error": "Missing fields", "fields": missing}, status=400)
                return

            result = run_engine([
                "verify",
                data["certID"],
                data["studentName"],
                data["universityName"],
                data["degreeType"],
                data["major"],
                data["issueDate"],
                data["gpa"],
                data.get("qrPayload", ""),
            ])
            output = result["stdout"] if result["ok"] else result["stderr"]
            send_json(self, parse_engine_verification(output), status=200 if result["ok"] else 500)
            return

        self.send_error(404)

    # =========================================================================
    # GET endpoints
    # =========================================================================
    def do_GET(self):
        try:
            self._handle_GET()
        except Exception as exc:
            log_debug("api.exception", method="GET", path=self.path, error=str(exc))
            log_debug("api.traceback", trace=traceback.format_exc().replace("\n", "\\n"))
            send_json(self, {"error": str(exc)}, status=500)

    def _handle_GET(self):
        parsed_path = urllib.parse.urlparse(self.path)
        if parsed_path.path.startswith("/api/"):
            log_debug("request.received", method="GET", path=parsed_path.path)

        if parsed_path.path == "/api/verify":
            query = urllib.parse.parse_qs(parsed_path.query)
            cert_id = query.get("id", [""])[0]
            if not cert_id:
                send_json(self, {"details": "Missing certificate id"}, status=400)
                return
            cert = find_certificate(cert_id)
            if cert is None:
                send_json(self, {"error": "Certificate not found"}, status=404)
            else:
                send_json(self, {"certificate": cert, "qrPayload": get_qr_payload(cert_id) or build_qr_payload(cert)})
            return

        if parsed_path.path == "/api/certificates":
            certificates = read_certificates()
            log_debug("certificates.completed", count=len(certificates))
            send_json(self, {"certificates": certificates})
            return

        if parsed_path.path == "/api/issuers":
            result = run_engine(["issuers"])
            issuers = []
            for line in result["stdout"].splitlines():
                parts = [part.strip() for part in line.split("|")]
                if len(parts) == 4:
                    issuers.append({
                        "issuerID": parts[0],
                        "issuerName": parts[1],
                        "issuerType": parts[2],
                        "trustStatus": parts[3],
                    })
            send_json(self, {"issuers": issuers})
            return

        if parsed_path.path == "/api/qr":
            query = urllib.parse.parse_qs(parsed_path.query)
            cert_id = query.get("id", [""])[0]
            cert = find_certificate(cert_id)
            payload = get_qr_payload(cert_id) or build_qr_payload(cert)
            if payload:
                send_json(self, {"certID": cert_id, "payload": payload})
            else:
                send_json(self, {"error": "QR payload not found"}, status=404)
            return

        if parsed_path.path == "/api/analytics":
            send_json(self, get_stats())
            return

        if parsed_path.path == "/api/activity":
            logs = []
            if os.path.exists(AUDIT_LOG):
                with open(AUDIT_LOG, "r", encoding="utf-8", errors="ignore") as f:
                    logs = [line.strip() for line in f.readlines()][-15:]
            send_json(self, {"logs": logs})
            return

        # Serve static files (frontend)
        return super().do_GET()


# =============================================================================
# Entry Point
# =============================================================================

if __name__ == "__main__":
    ip = get_local_ip()
    ensure_runtime_dirs()

    with open(os.path.join(ROOT, "data", "server_ip.txt"), "w") as f:
        f.write(ip)

    print(f"\n{'='*60}")
    print(f"  CREDSURE BLOCKCHAIN VERIFICATION SERVER v2.0")
    print(f"{'='*60}")
    print(f"  Engine: {ENGINE}")
    print(f"  Engine exists: {os.path.exists(ENGINE)}")
    print(f"  Ledger: {LEDGER}")
    print(f"  Local IP: {ip}")
    print(f"{'='*60}")
    print(f"  Issue PDF:    POST http://localhost:{PORT}/api/issue_pdf")
    print(f"  Verify PDF:   POST http://localhost:{PORT}/api/verify_pdf")
    print(f"  Resume Check: POST http://localhost:{PORT}/api/analyze_resume")
    print(f"  Certificates: GET  http://localhost:{PORT}/api/certificates")
    print(f"  Frontend:     http://localhost:{PORT}/frontend/index.html")
    print(f"{'='*60}\n")

    socketserver.TCPServer.allow_reuse_address = True
    with socketserver.TCPServer(("", PORT), VerifyHandler) as httpd:
        httpd.serve_forever()
