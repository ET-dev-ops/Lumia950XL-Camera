"""Create a workspace-local, code-signing-only test certificate.

The private key and random PFX password stay under build/signing and are never
copied into the installable package. This certificate is not a production or
Microsoft attestation signature.
"""
from datetime import datetime, timedelta, timezone
from pathlib import Path
import secrets

from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import rsa
from cryptography.hazmat.primitives.serialization import pkcs12
from cryptography.x509.oid import ExtendedKeyUsageOID, NameOID

project_dir = Path(__file__).resolve().parent
output_dir = project_dir / "build" / "signing"
output_dir.mkdir(parents=True, exist_ok=True)

subject = issuer = x509.Name([
    x509.NameAttribute(NameOID.COMMON_NAME, "Lumia950XLCamera Development Test"),
    x509.NameAttribute(NameOID.ORGANIZATION_NAME, "Independent Lumia 950 XL Driver Project"),
])
now = datetime.now(timezone.utc)
key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
certificate = (
    x509.CertificateBuilder()
    .subject_name(subject)
    .issuer_name(issuer)
    .public_key(key.public_key())
    .serial_number(x509.random_serial_number())
    .not_valid_before(now - timedelta(days=1))
    .not_valid_after(now + timedelta(days=365))
    .add_extension(x509.BasicConstraints(ca=False, path_length=None), critical=True)
    .add_extension(x509.ExtendedKeyUsage([ExtendedKeyUsageOID.CODE_SIGNING]), critical=True)
    .add_extension(
        x509.KeyUsage(
            digital_signature=True,
            content_commitment=False,
            key_encipherment=False,
            data_encipherment=False,
            key_agreement=False,
            key_cert_sign=False,
            crl_sign=False,
            encipher_only=False,
            decipher_only=False,
        ),
        critical=True,
    )
    .add_extension(x509.SubjectKeyIdentifier.from_public_key(key.public_key()), critical=False)
    .sign(key, hashes.SHA256())
)

password = secrets.token_urlsafe(32)
pfx_path = output_dir / "Lumia950XLCamera-Test.pfx"
cer_path = output_dir / "Lumia950XLCamera-Test.cer"
password_path = output_dir / "pfx-password.txt"

pfx_path.write_bytes(
    pkcs12.serialize_key_and_certificates(
        name=b"Lumia950XLCamera Development Test",
        key=key,
        cert=certificate,
        cas=None,
        encryption_algorithm=serialization.BestAvailableEncryption(password.encode("utf-8")),
    )
)
cer_path.write_bytes(certificate.public_bytes(serialization.Encoding.DER))
password_path.write_text(password, encoding="ascii")

print(f"PFX: {pfx_path}")
print(f"Public certificate: {cer_path}")
print(f"PFX password file: {password_path}")
print("Test certificate only; do not distribute the PFX or password file.")
