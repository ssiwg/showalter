#include "crypt.h"

static const char hexchars[] = "0123456789abcdef";
static const char itoa64[] =
    "./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

static void *c_memcpy(void *dst, const void *src, size_t n)
{
	uint8 *d = dst;
	const uint8 *s = src;
	size_t i;

	for(i = 0; i < n; i++)
		d[i] = s[i];
	return (dst);
}

static void *c_memset(void *dst, int val, size_t n)
{
	uint8 *d = dst;
	size_t i;

	for(i = 0; i < n; i++)
		d[i] = (uint8) val;
	return (dst);
}

static size_t c_strlen(const char *s)
{
	size_t n = 0;

	if(s == NULL)
		return (0);
	while(s[n] != '\0')
		n++;
	return (n);
}

static int c_strncmp(const char *a, const char *b, size_t n)
{
	size_t i;

	for(i = 0; i < n; i++) {
		if(a[i] != b[i])
			return ((int) ((uint8) a[i] - (uint8) b[i]));
		if(a[i] == '\0')
			return (0);
	}
	return (0);
}

static void c_strlcpy(char *dst, const char *src, size_t cap)
{
	size_t i = 0;

	if(cap == 0)
		return;
	while(i + 1 < cap && src[i] != '\0') {
		dst[i] = src[i];
		i++;
	}
	dst[i] = '\0';
}

static char *c_alloc_str(size_t len)
{
#ifdef _CRYPT_MALLOC
	return ((char *) _CRYPT_MALLOC(len));
#else
	extern void *malloc(unsigned int);
	return ((char *) malloc((unsigned int) len));
#endif
}

static inline uint32 rol32(uint32 x, int n)
{
	return ((x << n) | (x >> (32 - n)));
}

static void encode_le32(uint8 *dst, const uint32 *src, size_t nwords)
{
	size_t i;

	for(i = 0; i < nwords; i++) {
		dst[i * 4 + 0] = (uint8) (src[i] & 0xffU);
		dst[i * 4 + 1] = (uint8) ((src[i] >> 8) & 0xffU);
		dst[i * 4 + 2] = (uint8) ((src[i] >> 16) & 0xffU);
		dst[i * 4 + 3] = (uint8) ((src[i] >> 24) & 0xffU);
	}
}

static void decode_le32(uint32 *dst, const uint8 *src, size_t nwords)
{
	size_t i;

	for(i = 0; i < nwords; i++) {
		dst[i] = ((uint32) src[i * 4 + 0]) |
		    ((uint32) src[i * 4 + 1] << 8) |
		    ((uint32) src[i * 4 + 2] << 16) |
		    ((uint32) src[i * 4 + 3] << 24);
	}
}

static void encode_be32(uint8 *dst, const uint32 *src, size_t nwords)
{
	size_t i;

	for(i = 0; i < nwords; i++) {
		dst[i * 4 + 0] = (uint8) ((src[i] >> 24) & 0xffU);
		dst[i * 4 + 1] = (uint8) ((src[i] >> 16) & 0xffU);
		dst[i * 4 + 2] = (uint8) ((src[i] >> 8) & 0xffU);
		dst[i * 4 + 3] = (uint8) (src[i] & 0xffU);
	}
}

static void decode_be32(uint32 *dst, const uint8 *src, size_t nwords)
{
	size_t i;

	for(i = 0; i < nwords; i++) {
		dst[i] = ((uint32) src[i * 4 + 0] << 24) |
		    ((uint32) src[i * 4 + 1] << 16) |
		    ((uint32) src[i * 4 + 2] << 8) | ((uint32) src[i * 4 + 3]);
	}
}

static char *digest_to_hex(const uint8 *digest, size_t len, char *buf)
{
	size_t i;

	if(buf == NULL) {
		buf = c_alloc_str(len * 2 + 1);
		if(buf == NULL)
			return (NULL);
	}
	for(i = 0; i < len; i++) {
		buf[i * 2 + 0] = hexchars[(digest[i] >> 4) & 0x0fU];
		buf[i * 2 + 1] = hexchars[digest[i] & 0x0fU];
	}
	buf[len * 2] = '\0';
	return (buf);
}

static void to64(char *s, uint32 v, int n)
{
	while(--n >= 0) {
		*s++ = itoa64[v & 0x3fU];
		v >>= 6;
	}
}

/*
 * MD5 (RFC 1321)
 */
static inline uint32 md5_f(uint32 x, uint32 y, uint32 z)
{
	return (((x) & (y)) | ((~(x)) & (z)));
}

static inline uint32 md5_g(uint32 x, uint32 y, uint32 z)
{
	return (((x) & (z)) | ((y) & (~(z))));
}

static inline uint32 md5_h(uint32 x, uint32 y, uint32 z)
{
	return ((x) ^ (y) ^ (z));
}

static inline uint32 md5_i(uint32 x, uint32 y, uint32 z)
{
	return ((y) ^ ((x) | (~(z))));
}

#define MD5_STEP(fn, a, b, c, d, x, s, ac) do {				\
	(a) += (fn)((b), (c), (d)) + (x) + (uint32)(ac);		\
	(a) = rol32((a), (s));						\
	(a) += (b);							\
} while (0)

static void MD5Transform(uint32 state[4], const uint8 block[MD5_BLOCK_LENGTH])
{
	uint32 a = state[0], b = state[1], c = state[2], d = state[3];
	uint32 x[16];

	decode_le32(x, block, 16);

	/* Round 1 */
	MD5_STEP(md5_f, a, b, c, d, x[0], 7, 0xd76aa478U);
	MD5_STEP(md5_f, d, a, b, c, x[1], 12, 0xe8c7b756U);
	MD5_STEP(md5_f, c, d, a, b, x[2], 17, 0x242070dbU);
	MD5_STEP(md5_f, b, c, d, a, x[3], 22, 0xc1bdceeeU);
	MD5_STEP(md5_f, a, b, c, d, x[4], 7, 0xf57c0fafU);
	MD5_STEP(md5_f, d, a, b, c, x[5], 12, 0x4787c62aU);
	MD5_STEP(md5_f, c, d, a, b, x[6], 17, 0xa8304613U);
	MD5_STEP(md5_f, b, c, d, a, x[7], 22, 0xfd469501U);
	MD5_STEP(md5_f, a, b, c, d, x[8], 7, 0x698098d8U);
	MD5_STEP(md5_f, d, a, b, c, x[9], 12, 0x8b44f7afU);
	MD5_STEP(md5_f, c, d, a, b, x[10], 17, 0xffff5bb1U);
	MD5_STEP(md5_f, b, c, d, a, x[11], 22, 0x895cd7beU);
	MD5_STEP(md5_f, a, b, c, d, x[12], 7, 0x6b901122U);
	MD5_STEP(md5_f, d, a, b, c, x[13], 12, 0xfd987193U);
	MD5_STEP(md5_f, c, d, a, b, x[14], 17, 0xa679438eU);
	MD5_STEP(md5_f, b, c, d, a, x[15], 22, 0x49b40821U);

	/* Round 2 */
	MD5_STEP(md5_g, a, b, c, d, x[1], 5, 0xf61e2562U);
	MD5_STEP(md5_g, d, a, b, c, x[6], 9, 0xc040b340U);
	MD5_STEP(md5_g, c, d, a, b, x[11], 14, 0x265e5a51U);
	MD5_STEP(md5_g, b, c, d, a, x[0], 20, 0xe9b6c7aaU);
	MD5_STEP(md5_g, a, b, c, d, x[5], 5, 0xd62f105dU);
	MD5_STEP(md5_g, d, a, b, c, x[10], 9, 0x02441453U);
	MD5_STEP(md5_g, c, d, a, b, x[15], 14, 0xd8a1e681U);
	MD5_STEP(md5_g, b, c, d, a, x[4], 20, 0xe7d3fbc8U);
	MD5_STEP(md5_g, a, b, c, d, x[9], 5, 0x21e1cde6U);
	MD5_STEP(md5_g, d, a, b, c, x[14], 9, 0xc33707d6U);
	MD5_STEP(md5_g, c, d, a, b, x[3], 14, 0xf4d50d87U);
	MD5_STEP(md5_g, b, c, d, a, x[8], 20, 0x455a14edU);
	MD5_STEP(md5_g, a, b, c, d, x[13], 5, 0xa9e3e905U);
	MD5_STEP(md5_g, d, a, b, c, x[2], 9, 0xfcefa3f8U);
	MD5_STEP(md5_g, c, d, a, b, x[7], 14, 0x676f02d9U);
	MD5_STEP(md5_g, b, c, d, a, x[12], 20, 0x8d2a4c8aU);

	/* Round 3 */
	MD5_STEP(md5_h, a, b, c, d, x[5], 4, 0xfffa3942U);
	MD5_STEP(md5_h, d, a, b, c, x[8], 11, 0x8771f681U);
	MD5_STEP(md5_h, c, d, a, b, x[11], 16, 0x6d9d6122U);
	MD5_STEP(md5_h, b, c, d, a, x[14], 23, 0xfde5380cU);
	MD5_STEP(md5_h, a, b, c, d, x[1], 4, 0xa4beea44U);
	MD5_STEP(md5_h, d, a, b, c, x[4], 11, 0x4bdecfa9U);
	MD5_STEP(md5_h, c, d, a, b, x[7], 16, 0xf6bb4b60U);
	MD5_STEP(md5_h, b, c, d, a, x[10], 23, 0xbebfbc70U);
	MD5_STEP(md5_h, a, b, c, d, x[13], 4, 0x289b7ec6U);
	MD5_STEP(md5_h, d, a, b, c, x[0], 11, 0xeaa127faU);
	MD5_STEP(md5_h, c, d, a, b, x[3], 16, 0xd4ef3085U);
	MD5_STEP(md5_h, b, c, d, a, x[6], 23, 0x04881d05U);
	MD5_STEP(md5_h, a, b, c, d, x[9], 4, 0xd9d4d039U);
	MD5_STEP(md5_h, d, a, b, c, x[12], 11, 0xe6db99e5U);
	MD5_STEP(md5_h, c, d, a, b, x[15], 16, 0x1fa27cf8U);
	MD5_STEP(md5_h, b, c, d, a, x[2], 23, 0xc4ac5665U);

	/* Round 4 */
	MD5_STEP(md5_i, a, b, c, d, x[0], 6, 0xf4292244U);
	MD5_STEP(md5_i, d, a, b, c, x[7], 10, 0x432aff97U);
	MD5_STEP(md5_i, c, d, a, b, x[14], 15, 0xab9423a7U);
	MD5_STEP(md5_i, b, c, d, a, x[5], 21, 0xfc93a039U);
	MD5_STEP(md5_i, a, b, c, d, x[12], 6, 0x655b59c3U);
	MD5_STEP(md5_i, d, a, b, c, x[3], 10, 0x8f0ccc92U);
	MD5_STEP(md5_i, c, d, a, b, x[10], 15, 0xffeff47dU);
	MD5_STEP(md5_i, b, c, d, a, x[1], 21, 0x85845dd1U);
	MD5_STEP(md5_i, a, b, c, d, x[8], 6, 0x6fa87e4fU);
	MD5_STEP(md5_i, d, a, b, c, x[15], 10, 0xfe2ce6e0U);
	MD5_STEP(md5_i, c, d, a, b, x[6], 15, 0xa3014314U);
	MD5_STEP(md5_i, b, c, d, a, x[13], 21, 0x4e0811a1U);
	MD5_STEP(md5_i, a, b, c, d, x[4], 6, 0xf7537e82U);
	MD5_STEP(md5_i, d, a, b, c, x[11], 10, 0xbd3af235U);
	MD5_STEP(md5_i, c, d, a, b, x[2], 15, 0x2ad7d2bbU);
	MD5_STEP(md5_i, b, c, d, a, x[9], 21, 0xeb86d391U);

	state[0] += a;
	state[1] += b;
	state[2] += c;
	state[3] += d;

	c_memset(x, 0, sizeof(x));
}

void MD5Init(MD5_CTX *ctx)
{
	ctx->count = 0;
	ctx->state[0] = 0x67452301U;
	ctx->state[1] = 0xefcdab89U;
	ctx->state[2] = 0x98badcfeU;
	ctx->state[3] = 0x10325476U;
}

void MD5Update(MD5_CTX *ctx, const void *data, size_t len)
{
	const uint8 *src = data;
	size_t idx, partlen, i;

	if(len == 0)
		return;

	idx = (size_t) (ctx->count & (MD5_BLOCK_LENGTH - 1));
	ctx->count += len;
	partlen = MD5_BLOCK_LENGTH - idx;

	if(len >= partlen) {
		c_memcpy(&ctx->buffer[idx], src, partlen);
		MD5Transform(ctx->state, ctx->buffer);

		for(i = partlen; i + MD5_BLOCK_LENGTH <= len;
		    i += MD5_BLOCK_LENGTH)
			MD5Transform(ctx->state, &src[i]);

		idx = 0;
	} else {
		i = 0;
	}

	if(i < len)
		c_memcpy(&ctx->buffer[idx], &src[i], len - i);
}

void MD5Final(uint8 digest[MD5_DIGEST_LENGTH], MD5_CTX *ctx)
{
	uint8 bits[8];
	uint64 bitlen = ctx->count * 8U;
	size_t idx, padlen;

	bits[0] = (uint8) (bitlen & 0xffU);
	bits[1] = (uint8) ((bitlen >> 8) & 0xffU);
	bits[2] = (uint8) ((bitlen >> 16) & 0xffU);
	bits[3] = (uint8) ((bitlen >> 24) & 0xffU);
	bits[4] = (uint8) ((bitlen >> 32) & 0xffU);
	bits[5] = (uint8) ((bitlen >> 40) & 0xffU);
	bits[6] = (uint8) ((bitlen >> 48) & 0xffU);
	bits[7] = (uint8) ((bitlen >> 56) & 0xffU);

	idx = (size_t) (ctx->count & (MD5_BLOCK_LENGTH - 1));
	padlen = (idx < 56) ? (56 - idx) : (120 - idx);

	MD5Update(ctx, "\x80", 1);
	if(padlen > 1) {
		uint8 zeros[MD5_BLOCK_LENGTH];
		c_memset(zeros, 0, sizeof(zeros));
		MD5Update(ctx, zeros, padlen - 1);
	}
	MD5Update(ctx, bits, 8);

	encode_le32(digest, ctx->state, 4);
	c_memset(ctx, 0, sizeof(*ctx));
}

char *MD5End(MD5_CTX *ctx, char *buf)
{
	uint8 digest[MD5_DIGEST_LENGTH];
	char *res;

	MD5Final(digest, ctx);
	res = digest_to_hex(digest, MD5_DIGEST_LENGTH, buf);
	c_memset(digest, 0, sizeof(digest));
	return (res);
}

char *MD5Data(const void *data, size_t len, char *buf)
{
	MD5_CTX ctx;

	MD5Init(&ctx);
	MD5Update(&ctx, data, len);
	return (MD5End(&ctx, buf));
}

/*
 * SHA-1 and SHA-0 shared core (rotate == 1 for SHA-1, rotate == 0 for SHA-0)
 */
static void
SHA_Transform_Core(uint32 state[5], const uint8 block[64], int rotate)
{
	uint32 w[80];
	uint32 a = state[0], b = state[1], c = state[2], d = state[3], e =
	    state[4];
	int t;

	decode_be32(w, block, 16);
	for(t = 16; t < 80; t++) {
		uint32 val = w[t - 3] ^ w[t - 8] ^ w[t - 14] ^ w[t - 16];
		w[t] = rotate ? rol32(val, 1) : val;
	}

	for(t = 0; t < 80; t++) {
		uint32 f, k, temp;

		if(t < 20) {
			f = (b & c) | ((~b) & d);
			k = 0x5a827999U;
		} else if(t < 40) {
			f = b ^ c ^ d;
			k = 0x6ed9eba1U;
		} else if(t < 60) {
			f = (b & c) | (b & d) | (c & d);
			k = 0x8f1bbcdcU;
		} else {
			f = b ^ c ^ d;
			k = 0xca62c1d6U;
		}

		temp = rol32(a, 5) + f + e + k + w[t];
		e = d;
		d = c;
		c = rol32(b, 30);
		b = a;
		a = temp;
	}

	state[0] += a;
	state[1] += b;
	state[2] += c;
	state[3] += d;
	state[4] += e;

	c_memset(w, 0, sizeof(w));
}

static void SHA_Init_Core(uint32 state[5], uint64 *count)
{
	*count = 0;
	state[0] = 0x67452301U;
	state[1] = 0xefcdab89U;
	state[2] = 0x98badcfeU;
	state[3] = 0x10325476U;
	state[4] = 0xc3d2e1f0U;
}

static void
SHA_Update_Core(uint32 state[5], uint64 *count, uint8 buffer[64],
		const void *data, size_t len, int rotate)
{
	const uint8 *src = data;
	size_t idx, partlen, i;

	if(len == 0)
		return;

	idx = (size_t) (*count & 63U);
	*count += len;
	partlen = 64 - idx;

	if(len >= partlen) {
		c_memcpy(&buffer[idx], src, partlen);
		SHA_Transform_Core(state, buffer, rotate);

		for(i = partlen; i + 64 <= len; i += 64)
			SHA_Transform_Core(state, &src[i], rotate);

		idx = 0;
	} else {
		i = 0;
	}

	if(i < len)
		c_memcpy(&buffer[idx], &src[i], len - i);
}

static void
SHA_Final_Core(uint8 digest[20], uint32 state[5], uint64 *count,
	       uint8 buffer[64], int rotate)
{
	uint8 bits[8];
	uint64 bitlen = (*count) * 8U;
	size_t idx, padlen;

	bits[0] = (uint8) ((bitlen >> 56) & 0xffU);
	bits[1] = (uint8) ((bitlen >> 48) & 0xffU);
	bits[2] = (uint8) ((bitlen >> 40) & 0xffU);
	bits[3] = (uint8) ((bitlen >> 32) & 0xffU);
	bits[4] = (uint8) ((bitlen >> 24) & 0xffU);
	bits[5] = (uint8) ((bitlen >> 16) & 0xffU);
	bits[6] = (uint8) ((bitlen >> 8) & 0xffU);
	bits[7] = (uint8) (bitlen & 0xffU);

	idx = (size_t) (*count & 63U);
	padlen = (idx < 56) ? (56 - idx) : (120 - idx);

	SHA_Update_Core(state, count, buffer, "\x80", 1, rotate);
	if(padlen > 1) {
		uint8 zeros[64];
		c_memset(zeros, 0, sizeof(zeros));
		SHA_Update_Core(state, count, buffer, zeros, padlen - 1,
				rotate);
	}
	SHA_Update_Core(state, count, buffer, bits, 8, rotate);

	encode_be32(digest, state, 5);
	c_memset(state, 0, sizeof(uint32) * 5);
	c_memset(buffer, 0, 64);
	*count = 0;
}

void SHA1Init(SHA1_CTX *ctx)
{
	SHA_Init_Core(ctx->state, &ctx->count);
}

void SHA1Update(SHA1_CTX *ctx, const void *data, size_t len)
{
	SHA_Update_Core(ctx->state, &ctx->count, ctx->buffer, data, len, 1);
}

void SHA1Final(uint8 digest[SHA1_DIGEST_LENGTH], SHA1_CTX *ctx)
{
	SHA_Final_Core(digest, ctx->state, &ctx->count, ctx->buffer, 1);
}

char *SHA1End(SHA1_CTX *ctx, char *buf)
{
	uint8 digest[SHA1_DIGEST_LENGTH];
	char *res;

	SHA1Final(digest, ctx);
	res = digest_to_hex(digest, SHA1_DIGEST_LENGTH, buf);
	c_memset(digest, 0, sizeof(digest));
	return (res);
}

char *SHA1Data(const void *data, size_t len, char *buf)
{
	SHA1_CTX ctx;

	SHA1Init(&ctx);
	SHA1Update(&ctx, data, len);
	return (SHA1End(&ctx, buf));
}

void SHA0Init(SHA0_CTX *ctx)
{
	SHA_Init_Core(ctx->state, &ctx->count);
}

void SHA0Update(SHA0_CTX *ctx, const void *data, size_t len)
{
	SHA_Update_Core(ctx->state, &ctx->count, ctx->buffer, data, len, 0);
}

void SHA0Final(uint8 digest[SHA0_DIGEST_LENGTH], SHA0_CTX *ctx)
{
	SHA_Final_Core(digest, ctx->state, &ctx->count, ctx->buffer, 0);
}

char *SHA0End(SHA0_CTX *ctx, char *buf)
{
	uint8 digest[SHA0_DIGEST_LENGTH];
	char *res;

	SHA0Final(digest, ctx);
	res = digest_to_hex(digest, SHA0_DIGEST_LENGTH, buf);
	c_memset(digest, 0, sizeof(digest));
	return (res);
}

char *SHA0Data(const void *data, size_t len, char *buf)
{
	SHA0_CTX ctx;

	SHA0Init(&ctx);
	SHA0Update(&ctx, data, len);
	return (SHA0End(&ctx, buf));
}

/*
 * BSD MD5-crypt ($1$) and modular crypt routines
 */
char *crypt_md5(const char *pw, const char *salt)
{
	static const char magic[] = "$1$";
	static char out[120];
	const char *sp, *ep;
	char saltbuf[9];
	size_t saltlen, pwlen, i, pos;
	MD5_CTX ctx, ctx1;
	uint8 final[MD5_DIGEST_LENGTH];
	char *p;

	if(pw == NULL)
		pw = "";
	if(salt == NULL)
		salt = "";

	sp = salt;
	if(c_strncmp(sp, magic, sizeof(magic) - 1) == 0)
		sp += sizeof(magic) - 1;

	for(ep = sp; *ep != '\0' && *ep != '$' && (size_t) (ep - sp) < 8; ep++);
	saltlen = (size_t) (ep - sp);
	if(saltlen > 0) {
		c_memcpy(saltbuf, sp, saltlen);
		saltbuf[saltlen] = '\0';
	} else {
		c_strlcpy(saltbuf, "salt0000", sizeof(saltbuf));
		saltlen = 8;
	}

	pwlen = c_strlen(pw);

	MD5Init(&ctx);
	MD5Update(&ctx, pw, pwlen);
	MD5Update(&ctx, magic, sizeof(magic) - 1);
	MD5Update(&ctx, saltbuf, saltlen);

	MD5Init(&ctx1);
	MD5Update(&ctx1, pw, pwlen);
	MD5Update(&ctx1, saltbuf, saltlen);
	MD5Update(&ctx1, pw, pwlen);
	MD5Final(final, &ctx1);

	for(i = pwlen; i > MD5_DIGEST_LENGTH; i -= MD5_DIGEST_LENGTH)
		MD5Update(&ctx, final, MD5_DIGEST_LENGTH);
	MD5Update(&ctx, final, i);

	c_memset(final, 0, sizeof(final));

	for(i = pwlen; i != 0; i >>= 1) {
		if(i & 1U)
			MD5Update(&ctx, "", 1);
		else
			MD5Update(&ctx, pw, 1);
	}

	c_strlcpy(out, magic, sizeof(out));
	pos = c_strlen(out);
	c_strlcpy(out + pos, saltbuf, sizeof(out) - pos);
	pos = c_strlen(out);
	if(pos + 1 < sizeof(out)) {
		out[pos++] = '$';
		out[pos] = '\0';
	}
	p = out + pos;

	MD5Final(final, &ctx);

	for(i = 0; i < 1000; i++) {
		MD5Init(&ctx1);
		if(i & 1U)
			MD5Update(&ctx1, pw, pwlen);
		else
			MD5Update(&ctx1, final, MD5_DIGEST_LENGTH);

		if(i % 3U)
			MD5Update(&ctx1, saltbuf, saltlen);
		if(i % 7U)
			MD5Update(&ctx1, pw, pwlen);

		if(i & 1U)
			MD5Update(&ctx1, final, MD5_DIGEST_LENGTH);
		else
			MD5Update(&ctx1, pw, pwlen);

		MD5Final(final, &ctx1);
	}

	to64(p,
	     ((uint32) final[0] << 16) | ((uint32) final[6] << 8) | final[12],
	     4);
	p += 4;
	to64(p,
	     ((uint32) final[1] << 16) | ((uint32) final[7] << 8) | final[13],
	     4);
	p += 4;
	to64(p,
	     ((uint32) final[2] << 16) | ((uint32) final[8] << 8) | final[14],
	     4);
	p += 4;
	to64(p,
	     ((uint32) final[3] << 16) | ((uint32) final[9] << 8) | final[15],
	     4);
	p += 4;
	to64(p,
	     ((uint32) final[4] << 16) | ((uint32) final[10] << 8) | final[5],
	     4);
	p += 4;
	to64(p, final[11], 2);
	p += 2;
	*p = '\0';

	c_memset(final, 0, sizeof(final));
	return (out);
}

static char *crypt_sha_generic(const char *pw, const char *salt,
			       const char *prefix, int use_sha1)
{
	static char out[128];
	const char *sp, *ep;
	char saltbuf[17];
	size_t saltlen, pfxlen, pos;
	uint8 digest[SHA1_DIGEST_LENGTH];
	char b64[32];

	if(pw == NULL)
		pw = "";
	if(salt == NULL)
		salt = "";

	pfxlen = c_strlen(prefix);
	sp = salt;
	if(c_strncmp(sp, prefix, pfxlen) == 0)
		sp += pfxlen;

	for(ep = sp; *ep != '\0' && *ep != '$' && (size_t) (ep - sp) < 16;
	    ep++);
	saltlen = (size_t) (ep - sp);
	if(saltlen > 0) {
		c_memcpy(saltbuf, sp, saltlen);
		saltbuf[saltlen] = '\0';
	} else {
		c_strlcpy(saltbuf, "salt0000", sizeof(saltbuf));
		saltlen = 8;
	}

	if(use_sha1) {
		SHA1_CTX ctx;
		SHA1Init(&ctx);
		SHA1Update(&ctx, pw, c_strlen(pw));
		SHA1Update(&ctx, "$", 1);
		SHA1Update(&ctx, saltbuf, saltlen);
		SHA1Final(digest, &ctx);
	} else {
		SHA0_CTX ctx;
		SHA0Init(&ctx);
		SHA0Update(&ctx, pw, c_strlen(pw));
		SHA0Update(&ctx, "$", 1);
		SHA0Update(&ctx, saltbuf, saltlen);
		SHA0Final(digest, &ctx);
	}

	to64(b64 + 0,
	     ((uint32) digest[0] << 16) | ((uint32) digest[1] << 8) | digest[2],
	     4);
	to64(b64 + 4,
	     ((uint32) digest[3] << 16) | ((uint32) digest[4] << 8) | digest[5],
	     4);
	to64(b64 + 8,
	     ((uint32) digest[6] << 16) | ((uint32) digest[7] << 8) | digest[8],
	     4);
	to64(b64 + 12,
	     ((uint32) digest[9] << 16) | ((uint32) digest[10] << 8) |
	     digest[11], 4);
	to64(b64 + 16,
	     ((uint32) digest[12] << 16) | ((uint32) digest[13] << 8) |
	     digest[14], 4);
	to64(b64 + 20,
	     ((uint32) digest[15] << 16) | ((uint32) digest[16] << 8) |
	     digest[17], 4);
	to64(b64 + 24, ((uint32) digest[18] << 8) | digest[19], 3);
	b64[27] = '\0';

	c_strlcpy(out, prefix, sizeof(out));
	pos = c_strlen(out);
	c_strlcpy(out + pos, saltbuf, sizeof(out) - pos);
	pos = c_strlen(out);
	if(pos + 1 < sizeof(out)) {
		out[pos++] = '$';
		out[pos] = '\0';
	}
	pos = c_strlen(out);
	c_strlcpy(out + pos, b64, sizeof(out) - pos);

	c_memset(digest, 0, sizeof(digest));
	return (out);
}

char *crypt_sha1(const char *pw, const char *salt)
{
	return (crypt_sha_generic(pw, salt, "$sha1$", 1));
}

char *crypt_sha0(const char *pw, const char *salt)
{
	return (crypt_sha_generic(pw, salt, "$sha0$", 0));
}

char *crypt(const char *key, const char *salt)
{
	if(salt != NULL && c_strncmp(salt, "$1$", 3) == 0)
		return (crypt_md5(key, salt));
	if(salt != NULL && c_strncmp(salt, "$sha1$", 6) == 0)
		return (crypt_sha1(key, salt));
	if(salt != NULL && c_strncmp(salt, "$sha0$", 6) == 0)
		return (crypt_sha0(key, salt));
	return (crypt_md5(key, salt));
}
