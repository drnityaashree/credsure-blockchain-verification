import qrcode
import cv2
import sys
import os

def generate_qr(data, output_path):
    """Generates a QR code and saves it as an image."""
    qr = qrcode.QRCode(
        version=1,
        error_correction=qrcode.constants.ERROR_CORRECT_H,
        box_size=10,
        border=4,
    )
    qr.add_data(data)
    qr.make(fit=True)

    img = qr.make_image(fill_color="black", back_color="white")
    img.save(output_path)
    print(f"[PYTHON] QR Code saved to {output_path}")

def scan_qr(image_path):
    """Scans a QR code from an image file."""
    img = cv2.imread(image_path)
    detector = cv2.QRCodeDetector()
    data, bbox, straight_qrcode = detector.detectAndDecode(img)
    if data:
        print(f"[PYTHON] QR Decoded: {data}")
        return data
    else:
        print("[PYTHON] No QR Code found.")
        return None

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: python qr_engine.py <mode: gen|scan> <data|path> [output_path]")
        sys.exit(1)

    mode = sys.argv[1]
    
    if mode == "gen":
        data = sys.argv[2]
        output = sys.argv[3]
        generate_qr(data, output)
    elif mode == "scan":
        path = sys.argv[2]
        scan_qr(path)
