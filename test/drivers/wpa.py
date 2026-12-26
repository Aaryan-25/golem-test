# wpa.py: drivers/wpa.c against the examples in the official papers (FIPS 180, FIPS 197, RFC 3394, RFC 6070, IEEE 802.11i) and against Python's own library
import os, sys, ctypes, hashlib, hmac, subprocess
R = os.path.dirname(os.path.abspath(__file__)) + "/../.."; import sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); import tree; r = tree.read
pick = lambda t, *names: "\n".join(next(l for l in t.split("\n") if l.startswith(("u64 " + n + "(", "void " + n + "("))) for n in names)
net = r("golem/internet.c"); enc = r("golem/encryption.c"); t = r("golem/tools.c"); i = t.index("void copy("); tools = t[i:t.index("// starts:")]
src = "typedef unsigned long long u64; typedef unsigned char u8;\n" + tools + pick(net, "big16", "big32", "put_big16", "put_big32") + "\n" + pick(enc, "left32") + "\n" + r("drivers/wpa.c")
os.makedirs("/tmp/wm", exist_ok=True); open("/tmp/wm/wpa.c", "w").write(src); subprocess.check_call("gcc -O1 -w -fno-builtin -fno-strict-aliasing -shared -fPIC -o /tmp/wm/wpa.so /tmp/wm/wpa.c", shell=True); g = ctypes.CDLL("/tmp/wm/wpa.so")
U = ctypes.c_uint64; B = lambda n: ctypes.create_string_buffer(n); H = bytes.fromhex; S = lambda b: ctypes.create_string_buffer(bytes(b), len(b) + 1)
o = B(40); g.master_key(o, S(b"password"), S(b"IEEE"), U(4)); assert o.raw[:32].hex() == "f42c6fc52df0ebef9ebb4b90b38a5f902e83fe1b135a70e23aed762e9710a12e"
o = B(40); g.master_key(o, S(b"ThisIsAPassword"), S(b"ThisIsASSID"), U(11)); assert o.raw[:32].hex() == "0dc0d6eb90555ed6419756b9a15ec3e3209b63df707dd508d14581f8982721af"
for n in range(0, 200):
    m = os.urandom(n); k = os.urandom(n % 64 + 1); o = B(20); g.hmac1_key(S(k), U(len(k))); g.hmac1(o, S(m), U(n)); assert o.raw == hmac.new(k, m, hashlib.sha1).digest(), n
k = B(176); g.aes_key(k, S(H("000102030405060708090a0b0c0d0e0f"))); b = S(H("00112233445566778899aabbccddeeff")); g.aes(b, k); assert b.raw[:16].hex() == "69c4e0d86a7b0430d8cdb78070b4c55a"; g.aes_back(b, k); assert b.raw[:16].hex() == "00112233445566778899aabbccddeeff"
o = B(64); assert g.unwrap(o, S(H("1fa68b0a8112b447aef34bd8fb5a7b829d3e862371d2cfe5")), U(24), S(H("000102030405060708090a0b0c0d0e0f"))) == 1 and o.raw[:16].hex() == "00112233445566778899aabbccddeeff"
assert g.unwrap(o, S(H("1fa68b0a8112b447aef34bd8fb5a7b829d3e862371d2cfe4")), U(24), S(H("000102030405060708090a0b0c0d0e0f"))) == 0
# the example packet in IEEE 802.11 (CCMP)
key = H("c97c1f67ce371185514a8a19f2bdd52f"); head = H("0848c32c0fd2e128a57c5030f1844408abaea5b8fcba8033"); plain = H("f8ba1a55d02f85ae967bb62fb6cda8eb7e78a050"); want = H("f3d0a2fe9a3dbf2342a643e43246e80c3c04d019" "7845ce0b16f97623")
g.aes_key(k, S(key)); p = S(plain); s = B(8); g.packet_lock(s, k, S(head), U(24), U(0xb5039776e70c), p, U(20), U(1)); assert p.raw[:20] + s.raw == want, (p.raw.hex(), s.raw.hex())
g.packet_lock(s, k, S(head), U(24), U(0xb5039776e70c), p, U(20), U(0)); assert p.raw[:20] == plain and s.raw == want[20:]
try:
    from cryptography.hazmat.primitives.ciphers.aead import AESCCM
    for n in list(range(0, 70)) + [1500]:
        ky = os.urandom(16); no = os.urandom(13); ad = os.urandom(22 + n % 3); m = os.urandom(n); g.aes_key(k, S(ky)); p = S(m); g.ccm(s, k, S(no), S(ad), U(len(ad)), p, U(n), U(1)); assert p.raw[:n] + s.raw == AESCCM(ky, tag_length=8).encrypt(no, m, ad), n
except ImportError: print("(no cryptography library)")
print("OK: the locks of Wi-Fi")
