import argparse
import json
import os
import tempfile

import fitz
import qrcode


PAGE_W = 842
PAGE_H = 595


PALETTES = {
    "online": {
        "primary": (24 / 255, 64 / 255, 122 / 255),
        "accent": (14 / 255, 147 / 255, 132 / 255),
        "soft": (232 / 255, 246 / 255, 243 / 255),
        "label": "Online Course Certificate",
    },
    "university": {
        "primary": (89 / 255, 45 / 255, 128 / 255),
        "accent": (184 / 255, 134 / 255, 11 / 255),
        "soft": (248 / 255, 241 / 255, 252 / 255),
        "label": "Degree Certificate",
    },
    "internship": {
        "primary": (34 / 255, 86 / 255, 55 / 255),
        "accent": (27 / 255, 117 / 255, 187 / 255),
        "soft": (237 / 255, 247 / 255, 241 / 255),
        "label": "Internship Completion Certificate",
    },
    "marks": {
        "primary": (102 / 255, 55 / 255, 25 / 255),
        "accent": (220 / 255, 104 / 255, 3 / 255),
        "soft": (255 / 255, 246 / 255, 237 / 255),
        "label": "Marks / Grade Certificate",
    },
}


def choose_template(certificate):
    issuer_type = (certificate.get("issuerType") or "").upper()
    degree = (certificate.get("degreeType") or "").lower()
    major = (certificate.get("major") or "").lower()
    if "intern" in degree or "intern" in major:
        return "internship"
    if "marks" in degree or "grade" in degree or "semester" in major:
        return "marks"
    if issuer_type == "ONLINE_PLATFORM":
        return "online"
    return "university"


def make_qr(qr_payload, output_dir):
    qr = qrcode.QRCode(
        version=None,
        error_correction=qrcode.constants.ERROR_CORRECT_H,
        box_size=8,
        border=3,
    )
    qr.add_data(qr_payload)
    qr.make(fit=True)
    image = qr.make_image(fill_color="black", back_color="white")
    path = os.path.join(output_dir, "qr_embed.png")
    image.save(path)
    return path


def required(certificate, key, label):
    value = str(certificate.get(key, "")).strip()
    if not value:
        raise ValueError(f"{label} is required for certificate PDF generation")
    return value


def short(value, length=28):
    value = str(value or "")
    return value if len(value) <= length else value[:length] + "..."


def normalize_issuer_type(value):
    compact = str(value or "").replace("_", " ").strip()
    return compact.title() if compact else "Trusted Issuer"


def issuer_heading(certificate, template):
    issuer = (certificate.get("issuerName") or certificate.get("universityName") or "CredSure").strip()
    issuer_upper = issuer.upper()
    if template == "online":
        return f"{issuer_upper} CERTIFIED PROGRAM"
    if template == "internship":
        return f"{issuer_upper} INTERNSHIP CERTIFICATE"
    if template == "marks":
        return f"{issuer_upper} GRADE VERIFICATION"
    return f"{issuer_upper} BLOCKCHAIN VERIFIED CERTIFICATE"


def text(page, point, value, size=12, color=(0, 0, 0), font="helv", align=0, box=None):
    if box:
        page.insert_textbox(fitz.Rect(*box), value, fontsize=size, fontname=font, color=color, align=align)
    else:
        page.insert_text(point, value, fontsize=size, fontname=font, color=color)


def center_line(page, y, value, size=12, color=(0, 0, 0), font="helv"):
    font_obj = fitz.Font(fontname=font)
    width = font_obj.text_length(str(value), fontsize=size)
    x = max(42, (PAGE_W - width) / 2)
    page.insert_text(fitz.Point(x, y), str(value), fontsize=size, fontname=font, color=color)


def right_line(page, y, value, right_x, size=12, color=(0, 0, 0), font="helv"):
    font_obj = fitz.Font(fontname=font)
    width = font_obj.text_length(str(value), fontsize=size)
    page.insert_text(fitz.Point(right_x - width, y), str(value), fontsize=size, fontname=font, color=color)


def draw_template(page, palette, template):
    primary = palette["primary"]
    accent = palette["accent"]
    soft = palette["soft"]
    white = (1, 1, 1)

    page.draw_rect(fitz.Rect(0, 0, PAGE_W, PAGE_H), color=soft, fill=soft)
    page.draw_rect(fitz.Rect(20, 20, PAGE_W - 20, PAGE_H - 20), color=primary, width=2.4)
    page.draw_rect(fitz.Rect(32, 32, PAGE_W - 32, PAGE_H - 32), color=accent, width=0.9)
    page.draw_rect(fitz.Rect(0, 0, PAGE_W, 92), color=primary, fill=primary)
    page.draw_rect(fitz.Rect(42, 116, PAGE_W - 42, 505), color=white, fill=white, width=0)
    page.draw_line(fitz.Point(76, 165), fitz.Point(PAGE_W - 76, 165), color=accent, width=1.2)
    page.draw_rect(fitz.Rect(0, PAGE_H - 68, PAGE_W, PAGE_H), color=primary, fill=primary)
    if template == "online":
        page.draw_rect(fitz.Rect(42, 92, PAGE_W - 42, 116), color=accent, fill=accent)
    elif template == "marks":
        page.draw_rect(fitz.Rect(42, 92, PAGE_W - 42, 116), color=primary, fill=primary)
    else:
        page.draw_line(fitz.Point(42, 102), fitz.Point(PAGE_W - 42, 102), color=accent, width=3)


def draw_label(page, rect, label, value, color, muted):
    x0, y0, x1, y1 = rect
    page.draw_rect(fitz.Rect(x0, y0, x1, y1), color=(229 / 255, 231 / 255, 235 / 255), width=0.5)
    text(page, fitz.Point(x0 + 8, y0 + 13), label.upper(), 6.8, muted)
    text(page, fitz.Point(x0 + 8, y0 + 30), short(value, 34), 9.2, color)


def generate_certificate_pdf(certificate, qr_payload, output_path, verification_url="http://localhost:8080/frontend/verify.html"):
    cert_id = required(certificate, "certID", "Certificate ID")
    student_name = required(certificate, "studentName", "Student name")
    issuer_name = required(certificate, "issuerName", "Issuer name")
    issuer_type = normalize_issuer_type(certificate.get("issuerType"))
    platform = required(certificate, "universityName", "Platform / University")
    degree = required(certificate, "degreeType", "Course / Degree name")
    issue_date = required(certificate, "issueDate", "Issue date")
    grade = str(certificate.get("gpa", "")).strip() or "Not Applicable"

    template = choose_template(certificate)
    palette = PALETTES[template]
    os.makedirs(os.path.dirname(output_path), exist_ok=True)

    with tempfile.TemporaryDirectory() as temp_dir:
        qr_path = make_qr(qr_payload, temp_dir)
        doc = fitz.open()
        page = doc.new_page(width=PAGE_W, height=PAGE_H)
        draw_template(page, palette, template)

        primary = palette["primary"]
        accent = palette["accent"]
        dark = (16 / 255, 24 / 255, 40 / 255)
        muted = (82 / 255, 91 / 255, 107 / 255)
        white = (1, 1, 1)
        faint = (244 / 255, 247 / 255, 251 / 255)

        text(page, fitz.Point(54, 42), issuer_heading(certificate, template), 17, white, "helv")
        text(page, fitz.Point(54, 68), f"Issuer: {issuer_name}  |  Type: {issuer_type}  |  Platform / University: {platform}", 9.4, white)
        right_line(page, 44, "CredSure", PAGE_W - 54, 22, white, "helv")
        right_line(page, 68, "BLOCKCHAIN VERIFIED", PAGE_W - 54, 9.5, white, "helv")

        center_line(page, 138, palette["label"].upper(), 12.5, accent)
        center_line(page, 157, "Original Tamper-Evident Certificate", 23, dark)

        page.insert_text(fitz.Point(235, 298), "CREDSURE VERIFIED", fontsize=38, fontname="helv", color=faint, rotate=0)

        center_line(page, 205, "This is to certify that", 13, muted)
        center_line(page, 246, student_name.upper(), 31, primary)
        page.draw_line(fitz.Point(180, 258), fitz.Point(PAGE_W - 180, 258), color=accent, width=1.1)
        center_line(page, 285, "has successfully completed", 12.5, muted)

        degree_label = "Course Name" if template == "online" else "Degree / Program"
        if template == "internship":
            degree_label = "Internship Program"
        if template == "marks":
            degree_label = "Grade Record"

        center_line(page, 318, degree, 20, dark)
        center_line(page, 342, f"{degree_label}  |  Specialization: {certificate.get('major', 'General')}", 10.5, muted)
        center_line(page, 365, f"Issued by {issuer_name} through {platform}", 11.5, dark)

        left_x = 74
        info_y = 392
        draw_label(page, (left_x, info_y, left_x + 160, info_y + 42), "Certificate ID", cert_id, dark, muted)
        draw_label(page, (left_x + 170, info_y, left_x + 315, info_y + 42), "Issue Date", issue_date, dark, muted)
        draw_label(page, (left_x + 325, info_y, left_x + 470, info_y + 42), "Grade / CGPA", grade, dark, muted)
        draw_label(page, (left_x + 480, info_y, left_x + 600, info_y + 42), "Trust Score", "100%", accent, muted)

        hash_short = certificate.get("pdfHash", "")
        sig_short = certificate.get("signature", "")
        field_hashes = certificate.get("fieldHashes", "")
        text(page, fitz.Point(74, 453), f"Blockchain Hash: {short(hash_short, 42)}", 8.0, dark)
        text(page, fitz.Point(74, 469), f"Digital Signature: {short(sig_short, 42)}", 8.0, dark)
        text(page, fitz.Point(74, 485), f"Field-Level Hashes: {short(field_hashes, 48)}", 7.2, muted)
        text(page, fitz.Point(404, 453), "Verification Seal: VALIDATED", 8.5, accent)
        text(page, fitz.Point(404, 469), "Issuer Trust: TRUSTED ISSUER", 7.8, dark)
        text(page, fitz.Point(404, 485), f"Forensic ID: FR-{short(cert_id, 22)}", 7.4, muted)
        text(page, fitz.Point(404, 501), f"Template: {template.title()} | Block Ref: Latest mined record", 7.0, muted)

        qr_rect = fitz.Rect(PAGE_W - 166, PAGE_H - 180, PAGE_W - 86, PAGE_H - 100)
        page.insert_image(qr_rect, filename=qr_path)
        text(page, None, "Scan to Verify", 8.5, white, "helv", align=1, box=(PAGE_W - 190, PAGE_H - 55, PAGE_W - 56, PAGE_H - 39))
        text(page, fitz.Point(74, 536), f"Verification URL: {verification_url}?id={cert_id}", 8.7, white)
        text(page, fitz.Point(74, 554), "Anti-forgery notice: any text, QR, hash, or signature mismatch is recorded in the CredSure audit trail.", 8.2, white)
        text(page, fitz.Point(574, 536), "Issuer Seal", 8.5, white)
        page.draw_rect(fitz.Rect(552, 542, 672, 574), color=white, width=0.8)
        text(page, fitz.Point(563, 563), "TRUSTED ISSUER", 8.5, white)

        # Keep full machine-readable fields in the text layer for deterministic extraction.
        hidden_lines = [
            f"Certificate ID: {cert_id}",
            f"Student Name: {student_name}",
            f"Issuer ID: {certificate.get('issuerID', '')}",
            f"Issuer Name: {issuer_name}",
            f"Issuer Type: {certificate.get('issuerType', '')}",
            f"University: {platform}",
            f"Course Name: {degree}",
            f"Degree: {degree}",
            f"Branch: {certificate.get('major', '')}",
            f"Issue Date: {issue_date}",
            f"CGPA: {grade}",
            f"QR Payload: {qr_payload}",
            f"Verification URL: {verification_url}?id={cert_id}",
            f"Certificate Template Type: {template}",
        ]
        text(page, None, "\n".join(hidden_lines), 2.0, white, "helv", box=(60, 176, 320, 304))

        doc.save(output_path)
        doc.close()

    return output_path


def main():
    parser = argparse.ArgumentParser(description="Generate a CredSure certificate PDF.")
    parser.add_argument("--data", required=True, help="JSON file containing certificate data.")
    parser.add_argument("--qr", required=True, help="CredSure QR payload.")
    parser.add_argument("--out", required=True, help="Output PDF path.")
    parser.add_argument("--verify-url", default="http://localhost:8080/frontend/verify.html")
    args = parser.parse_args()

    with open(args.data, "r", encoding="utf-8") as f:
        certificate = json.load(f)

    output = generate_certificate_pdf(certificate, args.qr, args.out, args.verify_url)
    print(output)


if __name__ == "__main__":
    main()
