#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
"""Schreibt die Wurzelzertifikate, denen TafflynMesh vertraut: wurzeln.h für BearSSL.
Quelle ist der Bestand von Mozilla, wie ihn Debian als ca-certificates mitbringt. Braucht python3-cryptography."""
import pathlib, sys
from cryptography import x509
from cryptography.hazmat.primitives.asymmetric import ec, rsa
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat
HIER = pathlib.Path(__file__).resolve().parent
NAMEN = """ISRG_Root_X1 ISRG_Root_X2 GTS_Root_R1 GTS_Root_R4 Amazon_Root_CA_1 Amazon_Root_CA_3 DigiCert_Global_Root_G2 DigiCert_Global_Root_G3
USERTrust_RSA_Certification_Authority USERTrust_ECC_Certification_Authority SSL.com_TLS_RSA_Root_CA_2022 SSL.com_TLS_ECC_Root_CA_2022
Sectigo_Public_Server_Authentication_Root_E46 Sectigo_Public_Server_Authentication_Root_R46
GlobalSign_Root_CA_-_R3 GlobalSign_Root_CA_-_R6 GlobalSign_Root_R46 GlobalSign_Root_E46 DigiCert_TLS_RSA4096_Root_G5 DigiCert_TLS_ECC_P384_Root_G5
T-TeleSec_GlobalRoot_Class_2 T-TeleSec_GlobalRoot_Class_3 D-TRUST_Root_Class_3_CA_2_2009 D-TRUST_BR_Root_CA_1_2020 D-TRUST_BR_Root_CA_2_2023
Starfield_Services_Root_Certificate_Authority_-_G2 Go_Daddy_Root_Certificate_Authority_-_G2 Certum_Trusted_Network_CA HARICA_TLS_RSA_Root_CA_2021""".split()
KURVE = {"secp256r1": "BR_EC_secp256r1", "secp384r1": "BR_EC_secp384r1"}


def feld(name, d):
    return f"static const unsigned char {name}[] = {{{','.join(map(str, d))}}};\n"


def schreibe(zertifikate, ziel):
    kopf = "// Von wurzeln.py erzeugt, nicht von Hand ändern. Wurzelzertifikate aus dem Bestand von Mozilla\n#pragma once\n"
    bear, liste = kopf + "#include <bearssl.h>\n", ""
    for i, (n, roh) in enumerate(zertifikate):
        z = x509.load_pem_x509_certificate(roh)
        k = z.public_key()
        bear += f"// {n}, gültig bis {z.not_valid_after_utc:%d.%m.%Y}\n" + feld(f"dn{i}", z.subject.public_bytes())
        if isinstance(k, rsa.RSAPublicKey):
            p = k.public_numbers()
            bear += feld(f"n{i}", p.n.to_bytes((p.n.bit_length() + 7) // 8, "big")) + feld(f"e{i}", p.e.to_bytes(3, "big"))
            art = f"BR_KEYTYPE_RSA, {{.rsa = {{(unsigned char*)n{i}, sizeof n{i}, (unsigned char*)e{i}, sizeof e{i}}}}}"
        else:
            assert isinstance(k, ec.EllipticCurvePublicKey)
            bear += feld(f"q{i}", k.public_bytes(Encoding.X962, PublicFormat.UncompressedPoint))
            art = f"BR_KEYTYPE_EC, {{.ec = {{{KURVE[k.curve.name]}, (unsigned char*)q{i}, sizeof q{i}}}}}"
        liste += f"  {{{{(unsigned char*)dn{i}, sizeof dn{i}}}, BR_X509_TA_CA, {{{art}}}}},\n"
    pathlib.Path(ziel).write_text(bear + "static const br_x509_trust_anchor kWurzeln[] = {\n" + liste + "};\n", encoding="utf-8")


if __name__ == "__main__":
    if sys.argv[1:]:  # für die Prüfung: wurzeln.py <Zertifikat> <Ziel>
        schreibe([("pruefung", pathlib.Path(sys.argv[1]).read_bytes())], sys.argv[2])
    else:
        schreibe([(n, (pathlib.Path("/usr/share/ca-certificates/mozilla") / f"{n}.crt").read_bytes()) for n in NAMEN], HIER / "wurzeln.h")
