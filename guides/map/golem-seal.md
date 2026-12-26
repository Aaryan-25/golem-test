# The map: `golem/seal/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
11 scripts, 71 pieces.

## `golem/seal/certificate.c`

certificates: who is this computer, and who says so?

*It belongs to golem/seal/prints.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`copy`, `length`, `lower`, `same_bytes`); `golem/seal/numbers.c` (`number_from`)
- **Used by:** `golem/seal/chain.c` (`read_certificate`, `trusted`); `golem/seal/talk.c` (`signature_numbers`)
- **It keeps:** `trusted_count`; `box`, `box_end`, `box_kind`; `cert_signed`, `cert_signed_end` (the part that is signed); `cert_sign_bits` (signed with SHA-256 or SHA-384 (0 = a kind we don't know)); `cert_r`, `cert_s` (the signature); `cert_curve`, `cert_key` (whose key it is about); `cert_may_sign` (may this one sign others?); `cert_from`, `cert_to` (valid from .. to, as 20261223); `cert_name_fits` (is it for the name we asked for?)

| Piece | Line | What it does |
|---|---|---|
| `trusted` | 9 | the public key of name number i, as 192 hex digits: 0 Sectigo E46, 1 USERTrust ECC, 2 DigiCert G3, 3 ISRG X2. |
| `in_box` | 26 | a size below 128 is written as itself; for bigger ones the first byte says how many bytes the size has. |
| `in_box_kind` | 36 | go into the next box of a certificate, but only if it's of the kind that has to come here. |
| `signature_numbers` | 48 | a signature is a list of two numbers, r and s. Zeros in front of them are skipped. |
| `cert_date` | 62 | years written with two digits: below 50 is 20.., the others 19.. |
| `name_fits` | 72 | a * stands for exactly one piece of the name, so *.github.com does not fit a.b.github.com. |
| `read_certificate` | 82 | open the boxes one after the other, in the order the standard says, and note what we need. If any box is not what it should be: 0, and the whole certificate is refused. |

## `golem/seal/chain.c`

the chain of certificates, up to a name we trust

*It belongs to golem/seal/prints.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `get16`, `hex_value`); `golem/screen.c` (`show`, `show_line`, `show_number`); `golem/seal/certificate.c` (`read_certificate`, `trusted`); `golem/seal/prints.c` (`sha256`, `sha384`); `golem/online/way.c` (`big16`); `golem/seal/numbers.c` (`number_copy`); `golem/seal/signature.c` (`signature_real`)
- **Used by:** `golem/seal/talk.c` (`chain_real`, `today`)
- **It keeps:** `server_curve`, `server_key`; `chain_seen`, `chain_name`, `chain_day`

| Piece | Line | What it does |
|---|---|---|
| `key_signed` | 15 | did this key sign the certificate that was just read? |
| `today` | 23 | the date as one number, such as 20261223. |
| `chain_real` | 32 | the certificates the other side sent, as TLS packs them. 0 = fine; otherwise what's wrong. The first one's key is left in server_curve and server_key. chain_seen: |

## `golem/seal/dice.c`

numbers nobody can guess

*It belongs to golem/seal/prints.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get64` and 3 more); `golem/seal/prints.c` (`hmac`, `sha256`)
- **Used by:** `carapace/health/check.c` (`do_order`, `orders_start`); `carapace/health/health.c` (`do_order`, `orders_start`); `drivers/power/nap.c` (`do_order`, `orders_start`); `drivers/wifi/join.c` (`random_start`, `secret_bytes`); `golem/seal/password.c` (`random_start`, `secret_bytes`); `golem/seal/talk.c` (`random_start`, `secret_bytes`); `golem/speed.c` (`do_order`, `orders_start`); `carapace/disk/install.c` (`orders_start`); `carapace/health/parts.c` (`do_order`); and 6 other scripts
- **It keeps:** `order_can_random`; `order_random` (rdrand); `order_ticks` (rdtsc: ticks since the start); `order_tell`; `order_inside`; `name_random`; `orders` (where they are put: memory the processor may run); `secret_pool`; `strong` (did a real source of random numbers answer?)

| Piece | Line | What it does |
|---|---|---|
| `do_order` | 20 | run one of the little pieces above. |
| `orders_start` | 26 | put the few processor orders that our C can't say (random numbers, counting ticks, asking the processor about itself) into memory that may be run. |
| `random_start` | 38 | collect everything that is hard to guess into one heap, and make a fingerprint of the heap: that is the pool. Even if one of the sources were bad, the others still make it unguessable. |
| `secret_bytes` | 72 | 32 new ones. The pool moves on each time, so knowing one answer doesn't help with the others. |

## `golem/seal/halves.c`

X25519: two half-keys make one key

*It belongs to golem/seal/prints.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`copy`)
- **Used by:** `golem/seal/talk.c` (`x25519`)

| Piece | Line | What it does |
|---|---|---|
| `down16` | 7 | a number divided by 65536, also when it's below zero. |
| `carry` | 10 | what is too big for a piece goes to the next one. What comes out at the top counts 38 at the bottom, because we count around 2^255 - 19, and 2 * 19 = 38. |
| `swap_if` | 21 | swap the two if b is 1. It does the same steps either way, so nobody can tell from the time which it was: b comes from our secret. |
| `pack` | 26 | the finished number as 32 bytes. Before that, take 2^255 - 19 away as often as it fits (twice is enough). |
| `plus` | 41 | sums with such numbers, piece by piece. times does it the way you learned at school: every piece with every piece, each in its own column. The upper columns come back in at the bottom, times 38. |
| `minus` | 43 | a - b, for the curve's numbers of 16 pieces. The pieces may be below 0 for a while; carry puts that right. |
| `times` | 46 | a times b, for the curve. Every piece with every piece, as on paper. What runs over the end comes back in front 38 that is the trick of this curve (2 to the 256 is the same as 38). |
| `x25519` | 59 | the heart of it. Think of a point on a curve that is added to itself "secret" times. Going that way is quick, because it can be done bit by bit: double, and add if the bit is 1. But nobody knows a quick way back from the end point to the secret. |

## `golem/seal/line.c`

TLS 1.3: the sealed connection: its keys, and its pieces

*It belongs to golem/seal/prints.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/online/tcp.c` (`tcp_read`, `tcp_write`); `golem/online/way.c` (`big16`, `put_big16`); `golem/seal/scramble.c` (`scramble`, `seal`); `golem/tools.c` (`copy`, `length`); `golem/seal/prints.c` (`hmac`)
- **Used by:** `golem/seal/talk.c` (`keys_from`, `label`, `tls_message`, `tls_piece` and 1 more)
- **It keeps:** `talk`, `talk_size` (everything both sides said at the start (it gets fingerprinted)); `key_out`, `key_in`, `once_out`, `once_in` (the keys of the two directions); `count_out`, `count_in` (each sealed piece has a number, so none can be swapped or repeated); `secret_in`; `piece`, `piece_size`, `piece_kind` (the piece that just came in, unsealed); `sealed` (are we sealed already?); `trouble` (what went wrong, in words); `going`; `talk_seen` (how much of what came in was handled); `message`, `message_kind`, `message_size`; `waiting`, `waiting_size` (came in, not handled yet)

| Piece | Line | What it does |
|---|---|---|
| `label` | 15 | make one key out of another, for one purpose (HKDF-Expand-Label in the standard). |
| `keys_from` | 25 | the two things a direction needs, made from its secret: the key, and the number for "used once". |
| `once_for` | 31 | the number that must never be used twice with one key: the connection's own start, mixed with how many pieces went before. |
| `tcp_exactly` | 37 | wait until exactly n bytes have come. |
| `tls_send` | 41 | send one piece. Before the keys are there: a small header and the text. After: the text with its real kind behind it, scrambled, and the seal at the end. From outside every sealed piece looks the same (kind 23). |
| `tls_piece` | 52 | the next piece from the other side. 1 = it's in "piece". The seal is checked before anything is looked at. |
| `tls_message` | 83 | the next whole message of the start talk (a piece can hold several, or half a one). It's added to "talk". Each message has its kind and its size in front, so we know when it is whole. |

## `golem/seal/numbers.c`

sums with very big numbers

*It belongs to golem/seal/prints.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`hex_value`, `length`)
- **Used by:** `golem/seal/signature.c` (`is_zero`, `less`, `mod_add`, `mod_divide` and 9 more); `golem/seal/certificate.c` (`number_from`); `golem/seal/chain.c` (`number_copy`)
- **It keeps:** `pieces` (how many: 8 or 12); `mod`, `mod_once`, `mod_two` (the number we count around (like 12 on a clock), and two helpers made from it)

| Piece | Line | What it does |
|---|---|---|
| `number_from` | 11 | a big number from its bytes (biggest first). |
| `number_hex` | 17 | a long number, written with signs from 0 to f, into pieces that we can work with. |
| `number_copy` | 24 | copy a big number. |
| `is_zero` | 26 | is a long number 0? It looks at all pieces, always. |
| `less` | 28 | is the long number a smaller than b? The biggest piece decides, so it begins there. |
| `number_add` | 30 | piece by piece, and take the 1 along to the next piece. They give back what was left over. |
| `number_sub` | 36 | a - b for long numbers, with borrowing from piece to piece. The answer is what had to be borrowed at the end: 1 = b was bigger. |
| `mod_add` | 41 | like the hours on a clock: when the sum gets past "mod", take mod away once; below 0, add it once. |
| `mod_sub` | 43 | a - b, but always a number between 0 and the curve's own number: if it went below 0, that number is added once. |
| `mod_times` | 45 | (Montgomery's way) a * b, divided by 2^(32 * pieces). Numbers are kept multiplied by that, so it cancels out. |
| `mod_set` | 61 | choose the number to count around |
| `mod_in` | 70 | into that way of writing numbers, and back out of it. |
| `mod_out` | 72 | out of the quick way of writing numbers (Montgomery's) and back to the ordinary one: that is a multiplication by 1. |
| `mod_divide` | 74 | 1 / a, counted around that number: a to the power (mod - 2). |

## `golem/seal/password.c`

locking a small secret with a password

*It belongs to golem/seal/prints.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get64`, `length` and 3 more); `golem/seal/prints.c` (`hmac`, `sha256`, `sha256_block`); `golem/seal/dice.c` (`random_start`, `secret_bytes`); `golem/seal/scramble.c` (`scramble`, `seal`); `golem/online/way.c` (`put_big32`)
- **Used by:** `carapace/github/key.c` (`lock`, `unlock`)

| Piece | Line | What it does |
|---|---|---|
| `lock_mark` | 14 | how such a file begins. |
| `lock_state` | 17 | begin a fingerprint with 64 bytes made from the key, and keep how far it came. (Both halves of an HMAC begin the same way in every round, so that part is only done once.) |
| `lock_half` | 25 | go on from there with 32 bytes ("b": they lie at its beginning, and behind them the end mark, already filled in). |
| `lock_key` | 31 | the password into a key of 32 bytes. |
| `lock` | 45 | put a secret (n bytes) into "to", locked. The answer: how long that is. 0 = there are no good random numbers here, so it isn't done. |
| `unlock` | 56 | the other way round. "p" is the file, n bytes; the secret goes into "to", with a 0 behind it. The answer: how long it is. 0 = the password is wrong, or it isn't such a file. |

## `golem/seal/prints.c`

fingerprints: SHA-256 and SHA-384

*It goes on in golem/seal/dice.c, golem/seal/halves.c, golem/seal/scramble.c, golem/seal/password.c, golem/seal/numbers.c, golem/seal/signature.c, golem/seal/certificate.c, golem/seal/chain.c, golem/seal/line.c, golem/seal/talk.c.*

The sealed connection

What this gives: a sealed connection (TLS 1.3, what https uses). Nobody on the way can read it or change it, and the other side has proven that it is who we asked for.

HOW A SEALED CONNECTION STARTS

```
  1. Both sides send each other a half-key in the open. Each mixes the other's half with its own secret, and both get
     the same key, though nobody who only saw the two halves can work it out (X25519).
  2. From then on everything is sealed: ChaCha20 scrambles it, Poly1305 puts a tamper-proof seal on each piece.
  3. The other side shows its certificates: "this key belongs to github.com, signed by A", "A is real, signed by B" ...
     until one signed by a name we trust already (the list "trusted" below). Then it signs our conversation with its
     key (ECDSA). If anything is off by one bit, we hang up before the token is sent.
```

WHERE IT'S FROM: X25519 and Poly1305 follow TweetNaCl (public domain, by D. J. Bernstein and others), rewritten for this file's small C. The rest follows the public standards: SHA-2 (FIPS 180-4), ChaCha20 (RFC 8439), HMAC and HKDF (RFC 2104, 5869), ECDSA (FIPS 186-4), TLS 1.3 (RFC 8446). test/ checks each against known answers.

- **In:** Golem
- **It uses:** `golem/online/way.c` (`big32`, `put_big32`); `golem/tools.c` (`copy`, `fill`)
- **Used by:** `golem/seal/password.c` (`hmac`, `sha256`, `sha256_block`); `golem/seal/talk.c` (`hmac`, `sha256`, `sha384`); `golem/seal/chain.c` (`sha256`, `sha384`); `golem/seal/dice.c` (`hmac`, `sha256`); `carapace/disk/inside.c` (`sha256`); `carapace/github/get.c` (`sha256`); `drivers/blue/chip.c` (`sha256`); `drivers/wifi/chip.c` (`sha256`); `golem/seal/line.c` (`hmac`)
- **It keeps:** `k256`; `k512`; `start256`; `start384`; `hash_state`

| Piece | Line | What it does |
|---|---|---|
| `turn32` | 60 | turn a number round to the right: what falls off at the right comes back in at the left. |
| `turn64` | 62 | turn the 64 bits of a number to the right: what falls out on one side comes in at the other. SHA-512 is made of this. |
| `sha256_block` | 67 | mix 64 bytes into hash_state. First the 16 numbers in the block are stretched to 64, each new one made from four older ones. Then 64 rounds: |
| `sha512_block` | 88 | the same for 128 bytes, with bigger numbers, 80 rounds, and other steps to turn by. SHA-384 is made with it. |
| `sha256` | 110 | a whole text: block after block, then the filled-up last one (or two, if the length does not fit in any more). |
| `sha384` | 122 | the same with the bigger blocks. Only six of the eight numbers are given out. |
| `hmac` | 134 | a fingerprint only someone with the key can make. (Keys here are always 32 bytes, texts at most 300.) |

## `golem/seal/scramble.c`

ChaCha20 and Poly1305: scramble and seal

*It belongs to golem/seal/prints.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get32`, `put32`)
- **Used by:** `golem/seal/line.c` (`scramble`, `seal`); `golem/seal/password.c` (`scramble`, `seal`); `drivers/wifi/wpa.c` (`left32`)
- **It keeps:** `seal_text`

| Piece | Line | What it does |
|---|---|---|
| `left32` | 9 | turn a 32 bit number round to the left. |
| `quarter` | 11 | one quarter turn of ChaCha20: four numbers are added, mixed and turned, until nobody can see what they were. |
| `chacha` | 20 | 64 bytes that look random, made from the key, a number used once, and a count. Data is mixed with them. |
| `scramble` | 35 | mix each byte with one from chacha. Doing it twice gives the old text back. Number 0 is kept for the seal, so the count starts at 1. |
| `poly1305` | 47 | the seal. The text is cut into pieces of 16 bytes, each seen as one big number. For each: add it to h, multiply by a secret number r, and keep only what is left when dividing by 2^130 - 5. At the end a second secret number is added. |
| `seal` | 82 | the tamper-proof seal over a scrambled piece "p" and its open header "head" (always 5 bytes here). |

## `golem/seal/signature.c`

ECDSA: is this signature real?

*It belongs to golem/seal/prints.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/seal/numbers.c` (`is_zero`, `less`, `mod_add`, `mod_divide` and 9 more)
- **Used by:** `golem/seal/chain.c` (`signature_real`); `golem/seal/talk.c` (`signature_real`)

| Piece | Line | What it does |
|---|---|---|
| `point_double` | 8 | a point added to itself. |
| `point_add` | 20 | add two points of a curve. If one is the "nowhere" point, the answer is the other one. The formula works without a division, which would be slow. |
| `curve` | 36 | one number of one curve: bits says which curve, "which" says which number. |
| `signature_real` | 51 | did the owner of public key x,y (bytes, one after the other) sign this fingerprint? r and s are the signature. |

## `golem/seal/talk.c`

the first talk of a sealed connection, and then reading and writing

*It belongs to golem/seal/prints.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/seal/line.c` (`keys_from`, `label`, `tls_message`, `tls_piece` and 1 more); `golem/tools.c` (`copy`, `fill`, `length`, `same_bytes` and 1 more); `golem/online/way.c` (`big16`, `put_big16`, `way_out`); `golem/seal/prints.c` (`hmac`, `sha256`, `sha384`); `golem/online/tcp.c` (`connect`, `tcp_close`); `golem/seal/chain.c` (`chain_real`, `today`); `golem/seal/dice.c` (`random_start`, `secret_bytes`); `golem/online/names.c` (`find`); `golem/seal/certificate.c` (`signature_numbers`); and 2 other scripts
- **Used by:** `carapace/github/github.c` (`tls_close`, `tls_open`, `tls_read`, `tls_write`); `carapace/health/check.c` (`tls_close`, `tls_open`); `carapace/health/hands.c` (`tls_close`, `tls_open`)

| Piece | Line | What it does |
|---|---|---|
| `tls_talk` | 6 | the whole start of a connection, as described at the top: hello, their hello, keys, their certificates, their proof, both say "done". 1 = sealed, and the other side is who we asked for. |
| `tls_open` | 111 | a sealed connection to a name. 0 = it didn't work, and "trouble" says why. |
| `tls_write` | 122 | send as much as you like, cut into pieces. |
| `tls_read` | 130 | the next piece of real data is in "piece". 0 = the end ("trouble" is "finished" if it ended properly). |
| `tls_close` | 144 | say goodbye properly, so the other side knows that nothing was cut off. |
