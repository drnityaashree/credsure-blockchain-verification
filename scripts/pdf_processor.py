import sys
import json
import re
import os
import hashlib

try:
    import fitz
except ImportError:
    fitz = None

try:
    import PyPDF2
except ImportError:
    PyPDF2 = None

try:
    import cv2
    import numpy as np
except ImportError:
    cv2 = None
    np = None


KNOWN_ISSUERS = [
    ("INFOSYS", "Infosys Springboard", ("infosys", "springboard", "wingspan", "onwingspan")),
    ("BNMIT", "B.N.M. Institute of Technology", ("bnmit", "bnm institute", "b n m institute", "bnm institute of technology")),
    ("NPTEL", "NPTEL", ("nptel",)),
    ("COURSERA", "Coursera", ("coursera",)),
    ("UDEMY", "Udemy", ("udemy",)),
    ("EDX", "edX", ("edx", "ed x")),
]

STOP_PHRASES = (
    "certificate",
    "successfully",
    "awarded",
    "completed",
    "participated",
    "issued",
    "verify",
    "scan",
    "course",
    "programming",
    "congratulations",
    "technology",
    "university",
    "institute",
    "department",
    "society",
    "systems",
    "principal",
    "advisor",
    "professor",
    "director",
    "senior",
    "head",
)


def _clean(value):
    value = re.sub(r"\s+", " ", value or "").strip(" :\t\r\n")
    value = re.sub(r"\s+([,.;])", r"\1", value)
    visual_markers = [
        "CredSure",
        "BLOCKCHAIN VERIFIED",
        "DEGREE CERTIFICATE",
        "ONLINE COURSE CERTIFICATE",
        "INTERNSHIP COMPLETION CERTIFICATE",
        "MARKS / GRADE CERTIFICATE",
        "Original Tamper-Evident Certificate",
        "Certificate ID",
        "ISSUE DATE",
        "GRADE / CGPA",
        "TRUST SCORE",
        "Verification URL",
    ]
    for marker in visual_markers:
        index = value.find(marker)
        if index > 0:
            value = value[:index].strip(" :\t\r\n")
    return value


def _is_unknown(value):
    return not value or str(value).strip().lower() in {"unknown", "n/a", "na", "none", "null"}


def _first_match(text, patterns, default="Unknown"):
    for pattern in patterns:
        match = re.search(pattern, text, re.IGNORECASE | re.MULTILINE)
        if match:
            return _clean(match.group(1))
    return default


def _extract_text_with_fitz(pdf_path):
    if fitz is None:
        return ""
    try:
        doc = fitz.open(pdf_path)
        text = "\n".join(page.get_text("text") or "" for page in doc)
        doc.close()
        return text
    except Exception:
        return ""


def _extract_text_with_pypdf2(pdf_path):
    if PyPDF2 is None:
        return ""
    try:
        with open(pdf_path, "rb") as f:
            reader = PyPDF2.PdfReader(f)
            return "\n".join((page.extract_text() or "") for page in reader.pages)
    except Exception:
        return ""


def _merge_texts(*texts):
    seen = set()
    lines = []
    for text in texts:
        for raw in (text or "").splitlines():
            line = _clean(raw)
            key = line.lower()
            if line and key not in seen:
                seen.add(key)
                lines.append(line)
    return "\n".join(lines)


def _lines(text):
    return [_clean(line) for line in text.splitlines() if _clean(line)]


def _extract_qr_payload(text):
    payload = _first_match(text, [
        r"(CREDSURE\|CERT_ID=.*)",
        r"QR\s*Payload\s*[:\-]\s*(.+)",
        r"Verification\s*Payload\s*[:\-]\s*(.+)",
    ], "")
    return payload if payload != "Unknown" else ""


def _extract_qr_payload_from_image(pdf_path):
    if fitz is None or cv2 is None or np is None:
        return ""
    detector = cv2.QRCodeDetector()
    try:
        doc = fitz.open(pdf_path)
        for page in doc:
            for scale in (2, 3, 4):
                pix = page.get_pixmap(matrix=fitz.Matrix(scale, scale), alpha=False)
                image = np.frombuffer(pix.samples, dtype=np.uint8).reshape(pix.height, pix.width, pix.n)
                decoded, _, _ = detector.detectAndDecode(image)
                if decoded:
                    doc.close()
                    return _clean(decoded)
                ok, decoded_info, _, _ = detector.detectAndDecodeMulti(image)
                if ok:
                    for item in decoded_info:
                        if item:
                            doc.close()
                            return _clean(item)
        doc.close()
    except Exception:
        return ""
    return ""


def _cert_id_from_qr(qr_payload):
    if not qr_payload:
        return ""
    match = re.search(r"CERT_ID=([^|&\s]+)", qr_payload, re.IGNORECASE)
    return _clean(match.group(1)) if match else ""


def _infer_issuer(text, filename=""):
    compact = re.sub(r"[^a-z0-9]+", " ", f"{text} {filename}".lower())
    joined = compact.replace(" ", "")
    for issuer_id, issuer_name, tokens in KNOWN_ISSUERS:
        for token in tokens:
            token_compact = re.sub(r"[^a-z0-9]+", "", token.lower())
            if token.lower() in compact or token_compact in joined:
                return issuer_id, issuer_name
    return "", ""


def _looks_like_person_name(line):
    cleaned = _clean(line).strip(".")
    if not cleaned or len(cleaned) > 60:
        return False
    lower = cleaned.lower()
    if any(phrase in lower for phrase in STOP_PHRASES):
        return False
    if re.search(r"https?://|www\.|@|[0-9]{3,}", lower):
        return False
    letters = re.findall(r"[A-Za-z]", cleaned)
    if len(letters) < 3:
        return False
    words = re.findall(r"[A-Za-z]+", cleaned)
    initials = re.findall(r"\b[A-Za-z]\b", cleaned)
    return 1 <= len(words) + len(initials) <= 6


def _score_name_line(line, all_lines):
    score = 0
    if line.isupper():
        score += 3
    if re.search(r"\b[A-Z][a-z]+", line):
        score += 2
    if all_lines.count(line) > 1:
        score += 4
    if "." in line:
        score += 1
    return score


def _dynamic_student_name(text):
    explicit = _first_match(text, [
        r"Student\s*Name\s*[:\n\-]\s*([A-Za-z][A-Za-z .'-]+)",
        r"Candidate\s*Name\s*[:\n\-]\s*([A-Za-z][A-Za-z .'-]+)",
        r"awarded\s+to\s*\n\s*([A-Za-z][A-Za-z .'-]+)",
        r"awarded\s+to\s+([A-Za-z][A-Za-z .'-]+)",
        r"certify\s+that\s*\n\s*([A-Za-z][A-Za-z .'-]+)",
        r"certify\s+that\s+([A-Za-z][A-Za-z .'-]+)",
        r"presented\s+to\s*\n\s*([A-Za-z][A-Za-z .'-]+)",
        r"presented\s+to\s+([A-Za-z][A-Za-z .'-]+)",
    ], "")
    if explicit and _looks_like_person_name(explicit):
        return explicit

    all_lines = _lines(text)
    candidates = [line for line in all_lines if _looks_like_person_name(line)]
    if not candidates:
        return "Unknown"
    return sorted(candidates, key=lambda item: _score_name_line(item, all_lines), reverse=True)[0]


def _dynamic_issuer_name(text):
    explicit = _first_match(text, [
        r"University\s*[:\n\-]\s*([A-Za-z0-9 .,&'-]+)",
        r"Platform\s*/\s*University\s*[:\n\-]\s*([A-Za-z0-9 .,&'-]+)",
        r"Platform\s*[:\n\-]\s*([A-Za-z0-9 .,&'-]+)",
        r"Provider\s*[:\n\-]\s*([A-Za-z0-9 .,&'-]+)",
        r"Issuer\s*[:\n\-]\s*([A-Za-z0-9 .,&'-]+)",
        r"Issued\s+by\s*[:\n\-]?\s*([A-Za-z0-9 .,&'-]+)",
        r"Conferred\s+by\s*[:\n\-]?\s*([A-Za-z0-9 .,&'-]+)",
    ], "")
    if explicit:
        return explicit

    for line in _lines(text):
        if re.search(r"\b(university|institute|college|school|academy|springboard|nptel|coursera|udemy|edx|infosys)\b", line, re.I):
            return line
    return "Unknown"


def _dynamic_degree(text):
    explicit = _first_match(text, [
        r"^Course\s*Name\s*[:\-]\s*([A-Za-z0-9+ .,&'/-]+)",
        r"^Course\s*[:\-]\s*([A-Za-z0-9+ .,&'/-]+)",
        r"^Degree\s*[:\-]\s*([A-Za-z0-9+ .,&'/-]+)",
        r"^Program\s*[:\-]\s*([A-Za-z0-9+ .,&'/-]+)",
        r"completing[ \t]+the[ \t]+course[ \t]+([A-Za-z0-9+ .,&'/-]+)",
        r"participated\s+in\s+([A-Za-z0-9+ .,&'/-]+?)(?:,|\s+held|\s+on)",
        r"completed\s+([A-Za-z0-9+ .,&'/-]+?)(?:,|\s+on|\s+from|\s+with)",
    ], "")
    if explicit:
        return explicit

    course_words = r"(course|program|certification|hackathon|workshop|internship|training|bootcamp|contest|competition|degree)"
    for line in _lines(text):
        if re.search(course_words, line, re.I) and not re.search(r"certificate|successfully|awarded|verify", line, re.I):
            return line

    degree = _first_match(text, [
        r"\b(B\.?E\.?|BTech|B\.?Tech|MTech|M\.?Tech|MBA|BSc|MSc|PhD|Diploma)\b",
    ], "")
    return degree or "General Credential"


def _dynamic_major(text):
    major = _first_match(text, [
        r"(?:Branch|Major|Department|Specialization)\s*[:\n\-]\s*([A-Za-z0-9 .,&'/-]+)",
        r"in\s+(Computer Science|Information Science|Electronics|Mechanical|Civil|Data Science|Artificial Intelligence)",
    ], "")
    return major or "General"


def _dynamic_issue_date(text):
    date_value = _first_match(text, [
        r"Issue\s*Date\s*[:\n\-]\s*([0-9]{4}-[0-9]{2}-[0-9]{2})",
        r"Issue\s*Date\s*[:\n\-]\s*([A-Za-z]+\s+[0-9]{1,2}(?:st|nd|rd|th)?[,]?\s+20[0-9]{2})",
        r"Date\s*of\s*Issue\s*[:\n\-]\s*([0-9]{4}-[0-9]{2}-[0-9]{2})",
        r"Date\s*of\s*Issue\s*[:\n\-]\s*([A-Za-z]+\s+[0-9]{1,2}(?:st|nd|rd|th)?[,]?\s+20[0-9]{2})",
        r"Issued\s*on\s*[:\n\-]?\s*(?:[A-Za-z]+,\s*)?([A-Za-z]+\s+[0-9]{1,2}(?:st|nd|rd|th)?[,]?\s+20[0-9]{2})",
        r"\bon\s+([A-Za-z]+\s+[0-9]{1,2}(?:st|nd|rd|th)?[,]?\s+20[0-9]{2})",
        r"\b([0-9]{1,2}(?:st|nd|rd|th)?\s+[A-Za-z]+[,]?\s+20[0-9]{2})\b",
        r"Issued\s*on\s*[:\n\-]?\s*([0-9]{1,2}[/-][0-9]{1,2}[/-][0-9]{2,4})",
        r"\b(20[0-9]{2}-[0-9]{2}-[0-9]{2})\b",
        r"\b(20[0-9]{2})\b",
    ], "")
    return re.sub(r"\b([0-9]{1,2})(st|nd|rd|th)\b", r"\1", date_value, flags=re.I) if date_value else "Not Available"


def _dynamic_grade(text):
    grade = _first_match(text, [
        r"(?:Grade\s*/\s*)?CGPA\s*[:\n\-]\s*([^\n]+)",
        r"(?:CGPA|GPA)\s*[:\n\-]\s*([0-9]{1,2}(?:\.[0-9]{1,2})?)",
        r"(?:Marks|(?<!Trust\s)Score|Grade)\s*[:\n\-]\s*([^\n]+)",
    ], "")
    return grade or "Not Applicable"


def _generate_cert_id(issuer_id, student_name, degree, issue_date, text, filename):
    year_match = re.search(r"\b(20[0-9]{2})\b", issue_date or text)
    year = year_match.group(1) if year_match else "DOC"
    stable_basis = "|".join([
        issuer_id or "GEN",
        re.sub(r"\s+", " ", degree or "Credential").strip().lower(),
        re.sub(r"\s+", " ", issue_date or "").strip().lower(),
        re.sub(r"\s+", " ", student_name or "").strip().lower(),
    ])
    digest = hashlib.sha256(stable_basis.encode("utf-8")).hexdigest()[:8].upper()
    prefix = issuer_id if issuer_id else "CERT"
    return f"{prefix}-{year}-{digest}"


def extract_certificate_data(pdf_path):
    """
    Extract visible certificate details without assuming a single template.

    Missing fields are returned as semantic defaults so the issuer workflow can
    register certificates that do not publish GPA, branch, or native IDs.
    """
    if not os.path.exists(pdf_path):
        return {"error": "File not found"}
    if fitz is None and PyPDF2 is None:
        return {"error": "No PDF text extractor available. Install PyMuPDF or PyPDF2."}

    try:
        fitz_text = _extract_text_with_fitz(pdf_path)
        pypdf_text = _extract_text_with_pypdf2(pdf_path)
        text = _merge_texts(fitz_text, pypdf_text)

        if not text.strip():
            return {"error": "No selectable text found in PDF. Please upload a text-based PDF."}

        qr_payload = _extract_qr_payload(text) or _extract_qr_payload_from_image(pdf_path)
        cert_from_qr = _cert_id_from_qr(qr_payload)
        filename = os.path.basename(pdf_path)
        inferred_issuer_id, inferred_issuer_name = _infer_issuer(text, filename)

        cert_id = cert_from_qr or _first_match(text, [
            r"Certificate\s*(?:ID|Identifier|No\.?|Number)\s*[:\n\-]\s*([A-Z0-9][A-Z0-9\-_/]+)",
            r"Cert\s*(?:ID|No\.?)\s*[:\n\-]\s*([A-Z0-9][A-Z0-9\-_/]+)",
            r"Unique\s*(?:ID|Identifier)\s*[:\n\-]\s*([A-Z0-9][A-Z0-9\-_/]+)",
        ], "")

        student_name = _dynamic_student_name(text)
        university = _dynamic_issuer_name(text)
        if inferred_issuer_name and (
            _is_unknown(university) or university.lower() == inferred_issuer_id.lower()
        ):
            university = inferred_issuer_name

        degree = _dynamic_degree(text)
        major = _dynamic_major(text)
        issue_date = _dynamic_issue_date(text)
        gpa = _dynamic_grade(text)

        generated_id = False
        if _is_unknown(cert_id):
            cert_id = _generate_cert_id(inferred_issuer_id, student_name, degree, issue_date, text, filename)
            generated_id = True

        missing = []
        for key, value in {
            "studentName": student_name,
            "universityName": university,
            "issuerID": inferred_issuer_id,
            "degreeType": degree,
        }.items():
            if _is_unknown(value):
                missing.append(key)

        return {
            "certID": cert_id,
            "uniqueID": cert_id,
            "studentName": student_name,
            "universityName": university,
            "university": university,
            "issuerID": inferred_issuer_id,
            "issuerName": inferred_issuer_name or university,
            "degreeType": degree,
            "degree": degree,
            "major": major,
            "issueDate": issue_date,
            "year": issue_date,
            "gpa": gpa,
            "cgpa": gpa,
            "qrPayload": qr_payload,
            "generatedCertID": generated_id,
            "missingFields": missing,
            "raw_text": text,
        }

    except Exception as e:
        return {"error": str(e)}


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(json.dumps({"error": "No PDF path provided"}))
    else:
        print(json.dumps(extract_certificate_data(sys.argv[1]), indent=4))
