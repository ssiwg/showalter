#ifndef _CRYPT_H_
#define _CRYPT_H_

#include <sys/types.h>

#ifndef NULL
#define NULL ((void *)0)
#endif

#ifndef _SIZE_T_DECLARED
typedef unsigned long size_t;
#define _SIZE_T_DECLARED
#endif

#ifndef _UINT8_T_DECLARED
typedef unsigned char uint8;
#define _UINT8_T_DECLARED
#endif

#ifndef _UINT32_T_DECLARED
typedef unsigned int uint32;
#define _UINT32_T_DECLARED
#endif

#define MD5_BLOCK_LENGTH   64
#define MD5_DIGEST_LENGTH  16
#define SHA1_DIGEST_LENGTH 20
#define SHA0_DIGEST_LENGTH 20

typedef struct {
	uint32 state[4];
	uint64 count;
	uint8 buffer[MD5_BLOCK_LENGTH];
} MD5_CTX;

typedef struct {
	uint32 state[5];
	uint64 count;
	uint8 buffer[64];
} SHA1_CTX;

typedef struct {
	uint32 state[5];
	uint64 count;
	uint8 buffer[64];
} SHA0_CTX;

void MD5Init(MD5_CTX *);
void MD5Update(MD5_CTX *, const void *, size_t);
void MD5Final(uint8[MD5_DIGEST_LENGTH], MD5_CTX *);
char *MD5End(MD5_CTX *, char *);
char *MD5Data(const void *, size_t, char *);

void SHA1Init(SHA1_CTX *);
void SHA1Update(SHA1_CTX *, const void *, size_t);
void SHA1Final(uint8[SHA1_DIGEST_LENGTH], SHA1_CTX *);
char *SHA1End(SHA1_CTX *, char *);
char *SHA1Data(const void *, size_t, char *);

void SHA0Init(SHA0_CTX *);
void SHA0Update(SHA0_CTX *, const void *, size_t);
void SHA0Final(uint8[SHA0_DIGEST_LENGTH], SHA0_CTX *);
char *SHA0End(SHA0_CTX *, char *);
char *SHA0Data(const void *, size_t, char *);

char *crypt_md5(const char *, const char *);
char *crypt_sha1(const char *, const char *);
char *crypt_sha0(const char *, const char *);
char *crypt(const char *, const char *);

#endif				/* _CRYPT_H_ */
