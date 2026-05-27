# CredSure Certificate Templates

CredSure uses original, non-branded certificate layouts for demos.

Template styles are selected automatically:

- `online`: online course issuers such as NPTEL, Coursera, Udemy, edX.
- `university`: degree and institutional certificates.
- `internship`: company internship certificates.
- `marks`: marks card / grade certificates.

The renderer is `scripts/certificate_pdf_generator.py`. It uses PyMuPDF for PDF drawing and `qrcode` for QR image generation because those libraries are available locally and keep the C++ backend focused on trust logic.
