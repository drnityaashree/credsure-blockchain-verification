import json
import os
import sys

# Add scripts directory to path
sys.path.append(os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "scripts")))
from certificate_pdf_generator import generate_certificate_pdf

def main():
    cert_data = {
        "certID": "BNMIT-2026-CSE-001",
        "studentName": "Nityashree",
        "issuerName": "BNMIT",
        "issuerType": "UNIVERSITY",
        "universityName": "BNMIT",
        "degreeType": "BE CSE",
        "major": "Computer Science",
        "issueDate": "2026-05-20",
        "gpa": "9.80"
    }
    
    # Save a temporary json file for data
    temp_json = "temp_cert.json"
    with open(temp_json, "w", encoding="utf-8") as f:
        json.dump(cert_data, f)
        
    output_pdf = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "data", "test_original_base.pdf"))
    os.makedirs(os.path.dirname(output_pdf), exist_ok=True)
    
    # Generate original base PDF (with dummy QR payload)
    generate_certificate_pdf(
        cert_data,
        "CERT_ID=BNMIT-2026-CSE-001|HASH=dummy",
        output_pdf
    )
    
    # Clean up temp json
    if os.path.exists(temp_json):
        os.remove(temp_json)
        
    print(f"Original base certificate PDF generated at: {output_pdf}")

if __name__ == "__main__":
    main()
