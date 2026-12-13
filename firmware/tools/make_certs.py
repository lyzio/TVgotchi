"""Make data/x509_crt_bundle.bin (the root certificates the ESP32 trusts) from Mozilla's list.

    pip install certifi cryptography && python3 tools/make_certs.py
"""
import os, struct, certifi
from cryptography import x509
from cryptography.hazmat.primitives import serialization as ser

certs = []
for block in open(certifi.where(), 'rb').read().split(b'-----END CERTIFICATE-----'):
    if b'-----BEGIN' not in block:
        continue
    cert = x509.load_pem_x509_certificate(block[block.index(b'-----BEGIN'):] + b'-----END CERTIFICATE-----\n')
    name = cert.subject.public_bytes()
    key = cert.public_key().public_bytes(ser.Encoding.DER, ser.PublicFormat.SubjectPublicKeyInfo)
    certs.append((name, key))
certs.sort()
path = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'x509_crt_bundle.bin')
os.makedirs(os.path.dirname(path), exist_ok=True)
with open(path, 'wb') as f:
    f.write(struct.pack('>H', len(certs)))
    for name, key in certs:
        f.write(struct.pack('>HH', len(name), len(key)) + name + key)
print(len(certs), 'certificates,', os.path.getsize(path) // 1024, 'kB')
