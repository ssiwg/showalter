#ifndef _yy_defines_h_
#define _yy_defines_h_

#define SEOS 257
#define SCOMMENT 258
#define SLABEL 259
#define SUNKNOWN 260
#define SHOLLERITH 261
#define SICON 262
#define SRCON 263
#define SDCON 264
#define SBITCON 265
#define SOCTCON 266
#define SHEXCON 267
#define STRUE 268
#define SFALSE 269
#define SFNAME 270
#define SNAMEEQ 271
#define SFIELD 272
#define SSCALE 273
#define SINCLUDE 274
#define SLET 275
#define SASSIGN 276
#define SAUTOMATIC 277
#define SBACKSPACE 278
#define SBLOCK 279
#define SCALL 280
#define SCHARACTER 281
#define SCLOSE 282
#define SCOMMON 283
#define SCOMPLEX 284
#define SCONTINUE 285
#define SDATA 286
#define SDCOMPLEX 287
#define SDIMENSION 288
#define SDO 289
#define SDOUBLE 290
#define SELSE 291
#define SELSEIF 292
#define SEND 293
#define SENDFILE 294
#define SENDIF 295
#define SENTRY 296
#define SEQUIV 297
#define SEXTERNAL 298
#define SFORMAT 299
#define SFUNCTION 300
#define SGOTO 301
#define SASGOTO 302
#define SCOMPGOTO 303
#define SARITHIF 304
#define SLOGIF 305
#define SIMPLICIT 306
#define SINQUIRE 307
#define SINTEGER 308
#define SINTRINSIC 309
#define SLOGICAL 310
#define SOPEN 311
#define SPARAM 312
#define SPAUSE 313
#define SPRINT 314
#define SPROGRAM 315
#define SPUNCH 316
#define SREAD 317
#define SREAL 318
#define SRETURN 319
#define SREWIND 320
#define SSAVE 321
#define SSTATIC 322
#define SSTOP 323
#define SSUBROUTINE 324
#define STHEN 325
#define STO 326
#define SUNDEFINED 327
#define SWRITE 328
#define SLPAR 329
#define SRPAR 330
#define SEQUALS 331
#define SCOLON 332
#define SCOMMA 333
#define SCURRENCY 334
#define SPLUS 335
#define SMINUS 336
#define SSTAR 337
#define SSLASH 338
#define SPOWER 339
#define SCONCAT 340
#define SAND 341
#define SOR 342
#define SNEQV 343
#define SEQV 344
#define SNOT 345
#define SEQ 346
#define SLT 347
#define SGT 348
#define SLE 349
#define SGE 350
#define SNE 351
#ifdef YYSTYPE
#undef  YYSTYPE_IS_DECLARED
#define YYSTYPE_IS_DECLARED 1
#endif
#ifndef YYSTYPE_IS_DECLARED
#define YYSTYPE_IS_DECLARED 1
typedef union YYSTYPE {
	struct labelblock *label;
	struct extsym *extsym;

	bigptr bigptr;
	chainp chainp;

	ftnint fint;
	char *str;
	char token;
	int num;
} YYSTYPE;
#endif /* !YYSTYPE_IS_DECLARED */
extern YYSTYPE yylval;

#endif /* _yy_defines_h_ */
