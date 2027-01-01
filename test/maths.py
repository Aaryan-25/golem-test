# maths.py: checks golem.c's encryption part against Python's and OpenSSL's, and that false things are refused.
# Needs: clang, python3 with the "cryptography" package.
import subprocess, ctypes, os, sys, datetime, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cryptography import x509
from cryptography.x509.oid import NameOID
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec, x25519
from cryptography.hazmat.primitives.asymmetric.utils import decode_dss_signature
from cryptography.hazmat.primitives.ciphers.aead import ChaCha20Poly1305
import hashlib, hmac, base64, own
here = os.path.dirname(os.path.abspath(__file__)); T = tempfile.mkdtemp()
src = own.scripts()
# For the test only: our own "trusted" key, a fixed date, and nothing on the screen.
rootk = ec.generate_private_key(ec.SECP384R1())
pub = lambda k: k.public_key().public_bytes(serialization.Encoding.X962, serialization.PublicFormat.UncompressedPoint)[1:]
i = src.index("    if (i == 2) return"); src = src[:i] + '    if (i == 2) return (u8 *)"%s";\n' % pub(rootk).hex() + src[src.index("\n", i) + 1:]
def body(name, new):
    global src; i = src.index(name); j = src.index("\n}", i) if src[i:src.index("\n", i)].count("}") == 0 else src.index("\n", i); src = src[:i] + name + new + src[j + 2 if src[j + 1] == "}" else j:]
body("u64 today()", " { return 20261223; }"); body("void show_n(u8 *t, u64 n)", " { (void)t; (void)n; }")
f = own.load(src, os.environ.get("BY") == "golem")       # BY=golem: the same checks on what Golem's own compiler makes
U = ctypes.c_uint64
B = ctypes.create_string_buffer; N = 0
def ok(x, what):
    global N; N += 1
    if not x: raise SystemExit("WRONG: " + what)
for n in list(range(0, 260)) + [1000, 5000]:
    d = os.urandom(n); o = B(48); f("sha256", o, d, n); ok(o.raw[:32] == hashlib.sha256(d).digest(), "sha256"); f("sha384", o, d, n); ok(o.raw == hashlib.sha384(d).digest(), "sha384")
for n in range(0, 200):
    k, d = os.urandom(32), os.urandom(n); o = B(32); f("hmac", o, k, d, n); ok(o.raw == hmac.new(k, d, "sha256").digest(), "hmac")
special = [bytes([9]) + bytes(31), b"\xff" * 32, (2**255 - 10).to_bytes(32, "little"), (2**255 - 17).to_bytes(32, "little")]
for i in range(300):
    s = os.urandom(32); a = x25519.X25519PrivateKey.from_private_bytes(s)
    p = special[i] if i < len(special) else x25519.X25519PrivateKey.generate().public_key().public_bytes_raw()
    o = B(32); f("x25519", o, s, p)
    ok(o.raw == a.exchange(x25519.X25519PublicKey.from_public_bytes(p)), "x25519")
for n in list(range(0, 200)) + [16000, 16001]:
    k, once, head, d = os.urandom(32), os.urandom(12), os.urandom(5), os.urandom(n)
    if n % 3 == 0: d = b"\xff" * n
    c = B(d, n + 1); f("scramble", c, n, k, once); s = B(16); f("seal", s, k, once, head, c, n)
    ok(c.raw[:n] + s.raw == ChaCha20Poly1305(k).encrypt(once, d, head), "chacha20-poly1305")
A12 = U * 12
def num(x): return A12(*[(x >> (32 * i)) & 0xffffffff for i in range(12)])
for cv, bits, h in [(ec.SECP256R1(), 256, hashes.SHA256()), (ec.SECP384R1(), 384, hashes.SHA384()), (ec.SECP256R1(), 256, hashes.SHA384()), (ec.SECP384R1(), 384, hashes.SHA256())]:
    order = {256: 0xffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551, 384: 0xffffffffffffffffffffffffffffffffffffffffffffffffc7634d81f4372ddf581a0db248b0a77aecec196accc52973}[bits]
    for i in range(25):
        k = ec.generate_private_key(cv); m = os.urandom(50); r, s = decode_dss_signature(k.sign(m, ec.ECDSA(h))); d = hashlib.new(h.name, m).digest()
        t = lambda key, d, r, s: f("signature_real", bits, key, d, len(d), num(r), num(s))
        ok(t(pub(k), d, r, s) == 1, "a real signature was refused")
        ok(t(pub(k), d, r, order - s) == 1, "the mirrored signature is real too")
        bad = bytearray(d); bad[i % 32] ^= 1 << (i % 8); ok(t(pub(k), bytes(bad), r, s) == 0, "changed text")
        ok(t(pub(k), d, r ^ 1, s) == 0 and t(pub(k), d, r, s ^ 1) == 0, "changed signature"); ok(t(pub(ec.generate_private_key(cv)), d, r, s) == 0, "someone else's key")
        for a, b in [(0, 0), (0, s), (r, 0), (order, s), (r, order), (order, order), (r + order, s) if (r + order).bit_length() <= 384 else (0, 1)]: ok(t(pub(k), d, a, b) == 0, "numbers out of range")
# Certificates
D = datetime.datetime; day = datetime.timedelta(days=1); now = D(2026, 12, 23)
def cert(key, name, by, by_name, h, ca=None, names=None, frm=now - 30 * day, to=now + 30 * day):
    n = lambda x: x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, x)])
    b = x509.CertificateBuilder().subject_name(n(name)).issuer_name(n(by_name)).public_key(key.public_key()).serial_number(x509.random_serial_number()).not_valid_before(frm).not_valid_after(to)
    if ca is not None: b = b.add_extension(x509.BasicConstraints(ca, None), True)
    if names: b = b.add_extension(x509.SubjectAlternativeName([x509.DNSName(x) for x in names]), False)
    return b.sign(by, h).public_bytes(serialization.Encoding.DER)
def chain(*cs):
    d = b"".join(len(c).to_bytes(3, "big") + c + b"\0\0" for c in cs); b = B(d, len(d)); a = ctypes.addressof(b)
    x = f("chain_real", b, a + len(d), b"api.github.com"); return ctypes.string_at(x).decode() if x else "fine"
ik, lk = ec.generate_private_key(ec.SECP256R1()), ec.generate_private_key(ec.SECP256R1()); S2, S3 = hashes.SHA256(), hashes.SHA384()
inter = cert(ik, "I", rootk, "R", S3, True); leaf = cert(lk, "L", ik, "I", S2, False, ["*.github.com", "github.com"])
ok(chain(leaf, inter) == "fine", "a good chain: " + chain(leaf, inter)); ok(chain(cert(lk, "L", rootk, "R", S3, False, ["api.github.com"])) == "fine", "signed directly")
def no(what, *cs): w = chain(*cs); ok(w != "fine", what + " was accepted"); print("  refused:", what, "->", w)
no("only the first certificate", leaf); no("another website's", cert(lk, "L", ik, "I", S2, False, ["evil.com", "api.github.com.evil.com", "*.com", "github.com"]), inter)
no("an old one", cert(lk, "L", ik, "I", S2, False, ["*.github.com"], now - 90 * day, now - 5 * day), inter); no("one from the future", cert(lk, "L", ik, "I", S2, False, ["*.github.com"], now + 5 * day, now + 90 * day), inter)
fk = ec.generate_private_key(ec.SECP384R1()); no("signed by a stranger", leaf, cert(ik, "I", fk, "R", S3, True)); no("a stranger who adds itself", leaf, cert(ik, "I", fk, "R", S3, True), cert(fk, "R", fk, "R", S3, True))
no("signed by a website's own certificate", cert(lk, "L", ik, "I", S2, False, ["*.github.com"]), cert(ik, "I", rootk, "R", S3, False, ["a.com"])); no("the middle one swapped", leaf, cert(fk, "I", rootk, "R", S3, True))
for again in range(12):                                  # signatures differ every time, so look at a dozen
    leaf = cert(lk, "L", ik, "I", S2, False, ["*.github.com", "github.com"]); ok(chain(leaf, inter) == "fine", "a good chain")
    for i in range(len(leaf)):                           # every single byte of it changed, one at a time
        for bit in (1, 128): b = bytearray(leaf); b[i] ^= bit; ok(chain(bytes(b), inter) != "fine", "a changed certificate was accepted (byte %d of %d)" % (i, len(leaf)))
for i in range(0, len(leaf), 3): chain(leaf[:i]); chain(leaf[:i] + os.urandom(len(leaf) - i), inter)      # rubbish must not crash it
for n in range(100): d = os.urandom(n); o = B(200); f("base64", o, d, n); ok(o.value == base64.b64encode(d), "base64")
print("OK: %d checks of the encryption" % N + (", all run by code from Golem's own compiler" if os.environ.get("BY") == "golem" else ""))
