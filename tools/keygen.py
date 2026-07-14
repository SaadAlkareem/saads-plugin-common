#!/usr/bin/env python3
"""Saads Instruments licence key tool (offline RSA scheme).

One key pair signs keys for every product; each key carries an 8-character
product tag, so an AdanVerb key can't unlock anything else. The plugin side
(saads_plugin_common) holds only the public key.

Usage:
  python3 keygen.py init                 one-time: create the key pair
  python3 keygen.py make TAG [N]         print N fresh keys for a product (default 1)
  python3 keygen.py check TAG KEY        verify a key against a product tag

TAG is 1-8 characters, e.g. ADANVERB. Keys and the private key live in
../../saads-keys relative to this repo (outside git, so they can never be
pushed) - private_key.txt there is IRREPLACEABLE, keep a backup. Every key
`make` prints is also appended to issued_keys_<TAG>.txt as a record.
"""

import base64
import os
import re
import secrets
import sys

KEY_BITS = 1024
PUBLIC_EXPONENT = 65537
PAYLOAD_BYTES = 20  # 8-byte tag + 12 bytes of randomness

KEYS_DIR = os.environ.get(
    "SAADS_KEYS_DIR",
    os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                  "..", "..", "saads-keys")),
)
PRIVATE_FILE = os.path.join(KEYS_DIR, "private_key.txt")


def padded_tag(tag):
    if not re.fullmatch(r"[A-Za-z0-9_]{1,8}", tag):
        sys.exit(f"Bad product tag {tag!r} - use 1-8 letters/digits, e.g. ADANVERB.")
    return tag.upper().ljust(8, "_").encode()


def is_probable_prime(n, rounds=40):
    small_primes = (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37)
    for p in small_primes:
        if n % p == 0:
            return n == p
    d, r = n - 1, 0
    while d % 2 == 0:
        d //= 2
        r += 1
    for _ in range(rounds):
        a = secrets.randbelow(n - 3) + 2
        x = pow(a, d, n)
        if x in (1, n - 1):
            continue
        for _ in range(r - 1):
            x = pow(x, 2, n)
            if x == n - 1:
                break
        else:
            return False
    return True


def generate_prime(bits):
    while True:
        candidate = secrets.randbits(bits) | (1 << (bits - 1)) | 1
        # p % e != 1 guarantees gcd(e, p-1) == 1 since e is prime
        if candidate % PUBLIC_EXPONENT != 1 and is_probable_prime(candidate):
            return candidate


def load_private_key():
    if not os.path.exists(PRIVATE_FILE):
        sys.exit(f"No private key at {PRIVATE_FILE} - run 'init' first.")
    with open(PRIVATE_FILE) as f:
        lines = dict(line.strip().split("=", 1) for line in f if "=" in line)
    return int(lines["d"], 16), int(lines["n"], 16)


def key_bytes(n):
    return (n.bit_length() + 7) // 8


def make_key(tag8, d, n):
    # last byte's top bit set so the payload round-trips through JUCE's
    # BigInteger at a fixed length
    payload = tag8 + secrets.token_bytes(PAYLOAD_BYTES - 9) + bytes([secrets.randbelow(128) + 128])
    m = int.from_bytes(payload, "little")
    sig = pow(m, d, n)
    return base64.b64encode(sig.to_bytes(key_bytes(n), "little")).decode()


def verify_key(key, tag8, n):
    try:
        sig = int.from_bytes(base64.b64decode("".join(key.split())), "little")
    except Exception:
        return False
    if not 0 < sig < n:
        return False
    m = pow(sig, PUBLIC_EXPONENT, n)
    return m.to_bytes(key_bytes(n), "little").startswith(tag8)


def cmd_init():
    if os.path.exists(PRIVATE_FILE):
        sys.exit(f"{PRIVATE_FILE} already exists - refusing to overwrite it.")
    print("Generating key pair (a few seconds)...")
    p = generate_prime(KEY_BITS // 2)
    q = generate_prime(KEY_BITS // 2)
    n = p * q
    d = pow(PUBLIC_EXPONENT, -1, (p - 1) * (q - 1))
    os.makedirs(KEYS_DIR, exist_ok=True)
    with open(PRIVATE_FILE, "w") as f:
        f.write(f"d={d:x}\nn={n:x}\n")
    os.chmod(PRIVATE_FILE, 0o600)
    print(f"Private key saved to {PRIVATE_FILE} - back it up, never commit it.\n")
    print("Public key for saads_plugin_common/licensing/saads_Licensing.cpp:")
    print(f'  publicExponentHex = "{PUBLIC_EXPONENT:x}"')
    print(f'  publicModulusHex  = "{n:x}"')


def cmd_make(tag, count):
    tag8 = padded_tag(tag)
    d, n = load_private_key()
    keys = [make_key(tag8, d, n) for _ in range(count)]
    assert all(verify_key(k, tag8, n) for k in keys), "self-check failed"
    with open(os.path.join(KEYS_DIR, f"issued_keys_{tag.upper()}.txt"), "a") as f:
        f.write("\n".join(keys) + "\n")
    print("\n".join(keys))


def cmd_check(tag, key):
    _, n = load_private_key()
    ok = verify_key(key, padded_tag(tag), n)
    print("VALID" if ok else "INVALID")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    args = sys.argv[1:]
    if args[:1] == ["init"]:
        cmd_init()
    elif args[:1] == ["make"] and len(args) > 1:
        cmd_make(args[1], int(args[2]) if len(args) > 2 else 1)
    elif args[:1] == ["check"] and len(args) > 2:
        cmd_check(args[1], args[2])
    else:
        sys.exit(__doc__.strip())
