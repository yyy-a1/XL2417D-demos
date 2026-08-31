/**
****************************************************************************************
*
* @file bt_util_sp.c
*
* @brief Link Manager Simple Pairing functions
*
* Copyright (C) RivieraWaves 2009-2015
*
*
****************************************************************************************
*/

/**
****************************************************************************************
* @addtogroup LMSPCOMPUTATION
* @{
****************************************************************************************
*/

#include <string.h>               // string definitions
#include "co_math.h"
#include "bt_util_sp.h"
#include "lm.h"
#include "ld.h"


/*
 * DEFINES
 ****************************************************************************************
 */


#define LM_SP_DHKEY_CALC_NUM_BITS_PER_CALL  0x08


/*
 * CONSTANT DEFINITIONS
 ****************************************************************************************
 */

#define INV_INPUTS
#define INV_OUTPUT
/// SP SHA256
__STATIC const uint32_t lm_sp_sha256k[]=
{
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4,
    0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe,
    0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f,
    0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc,
    0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
    0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116,
    0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7,
    0xc67178f2

};


/* rotates the hard way */
#define ROL(x, y) ( (((unsigned long)(x)<<(unsigned long)((y)&31)) | (((unsigned long)(x)&0xFFFFFFFFUL)>>(unsigned long)(32-((y)&31)))) & 0xFFFFFFFFUL)
#define ROR(x, y) ( ((((unsigned long)(x)&0xFFFFFFFFUL)>>(unsigned long)((y)&31)) | ((unsigned long)(x)<<(unsigned long)(32-((y)&31)))) & 0xFFFFFFFFUL)
#define ROLc(x, y) ( (((unsigned long)(x)<<(unsigned long)((y)&31)) | (((unsigned long)(x)&0xFFFFFFFFUL)>>(unsigned long)(32-((y)&31)))) & 0xFFFFFFFFUL)
#define RORc(x, y) ( ((((unsigned long)(x)&0xFFFFFFFFUL)>>(unsigned long)((y)&31)) | ((unsigned long)(x)<<(unsigned long)(32-((y)&31)))) & 0xFFFFFFFFUL)

#define SHA_256_BlockSize_In_Words 16
#define SHA_256_BlockSize_In_Bytes 64

__STATIC u_int8 GenericHashOutput[32];


/// SP SHA Hash
__STATIC const uint32_t lm_sp_sha_256hash_init[]=
{
    0x6a09e667,
    0xbb67ae85,
    0x3c6ef372,
    0xa54ff53a,
    0x510e527f,
    0x9b05688c,
    0x1f83d9ab,
    0x5be0cd19
};

/// SP P192 Field
__STATIC const lm_sp_num_192 lm_sp_p192_field =
{
    0x00000000,
    { 0xffffffff,0xffffffff,0xfffffffe,0xffffffff,0xffffffff,0xffffffff }
};

/// SP P192 Data
__STATIC const lm_sp_p192_group_data lm_sp_p192_data =
{
    {
        { 0x00000000,
          {0x82FF1012,0xF4FF0AFD,0x43A18800,0x7CBF20EB,0xB03090F6,0x188DA80E} },
        { 0x00000000,
          {0x1e794811,0x73f977a1,0x6b24cdd5,0x631011ed,0xffc8da78,0x07192b95} },
        { 0x00000000,
          {0x00000001,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000} }
    },
    {
        0x00000000,    
        {0xFFFFFFFC,0xFFFFFFFF,0xFFFFFFFE,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF}
    }
};

/// SP P192 Coef B
__STATIC const lm_sp_num_192 lm_sp_p192_coef_b =
{
    0x00000000,
    { 0xc146b9b1,0xfeb8deec,0x72243049,0x0fa7e9ab,0xe59c80e7,0x64210519 }
};

/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */

/// SP SHA Buffer
__STATIC uint8_t lm_sp_sha_buffer[192];

/*
 * LOCAL FUNCTION DEFINITION
 * ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief This function is used for SHA-256 calculation
 *
 * @param[in] x       coordinate
 * @param[in] y       coordinate
 * @param[in] z       coordinate
 *
 * @return uint32_t
 ****************************************************************************************
 */
__STATIC uint32_t lm_ch(uint32_t x, uint32_t y, uint32_t z)
{
    return ((x&y)^((~x)&z));
}

/*
 ****************************************************************************************
 * @brief This function is used for SHA-256 calculation
 *
 * @param[in] x       coordinate
 * @param[in] y       coordinate
 * @param[in] z       coordinate
 *
 * @return uint32_t
 *
 ****************************************************************************************
 */
__STATIC uint32_t lm_maj(uint32_t x, uint32_t y, uint32_t z)
{
    return ((x&y)^(x&z)^(y&z));
}


/*
 ****************************************************************************************
 * @brief This function is used for SHA-256 calculation
 *
 * @param[in] x     coordinate
 *
 * @return uint32_t
 *
 ****************************************************************************************
 */
__STATIC uint32_t lm_sigma0(uint32_t x)
{
    uint32_t result=0;
    result =  ((x>> 7)|(x<<(32- 7)));
    result ^= ((x>>18)|(x<<(32-18)));
    result ^= (x>> 3);
    return result;
}

/*
 ****************************************************************************************
 * @brief This function is used for SHA-256 calculation
 *
 * @param[in] x    coordinate
 *
 * @return uint32_t
 *
 ****************************************************************************************
 */
__STATIC uint32_t lm_sigma1(uint32_t x)
{
    uint32_t result=0;
    result =  ((x>>17)|(x<<(32-17)));
    result ^= ((x>>19)|(x<<(32-19)));
    result ^= (x>>10);
    return result;
}

/*
 ****************************************************************************************
 * @brief This function is used for SHA-256 calculation
 *
 * @param[in] x     coordinate
 *
 * @return uint32_t
 *
 ****************************************************************************************
 */
__STATIC uint32_t lm_sigma0_1(uint32_t x)
{
    uint32_t result=0;
    result =  ((x>> 2)|(x<<(32- 2)));
    result ^= ((x>>13)|(x<<(32-13)));
    result ^= ((x>>22)|(x<<(32-22)));
    return result;
}

/*
 ****************************************************************************************
 * @brief This function is used for SHA-256 calculation
 *
 * @param[in] x     coordinate
 *
 * @return uint32_t
 *
 ****************************************************************************************
 */
__STATIC uint32_t lm_sigma1_1(uint32_t x)
{
    uint32_t result=0;
    result =  ((x>> 6)|(x<<(32-6)));
    result ^= ((x>>11)|(x<<(32-11)));
    result ^= ((x>>25)|(x<<(32-25)));
    return result;
}


/*
 ****************************************************************************************
 * @brief This function is used to pad the message block for the SHA-256
 *
 * @param[in] Message_in The input message block
 * @param[in] Length Length of the input message block
 *
 * @return returns the number of blocks of 64 bytes after the padding.
 *
 ****************************************************************************************
 */
__STATIC uint8_t lm_sha_256_pad_msg(uint8_t* Message_in,uint16_t Length)
{

    memset((Message_in+Length),0,(192-Length));
    Message_in[Length]=0x80;
    if(Length > 119)
    {
        Message_in[190] = ((uint16_t)Length*8)>>8;
        Message_in[191] = ((uint16_t)Length*8)& 0xff;
        return 3;
    }
    else if(Length > 55 )
    {
        Message_in[126] =  ((uint16_t)Length*8)>>8;
        Message_in[127] =  ((uint16_t)Length*8)& 0xff;
        return 2;
    }
    else
    {
        Message_in[63]=Length*8;
        return 1;
    }
}


/*
 ****************************************************************************************
 * @brief This function calculates the SHA hash for the given input block
 *
 * @param[in] Hash          The pointer to the hash value calculated
 * @param[in] Message       The pointer to the message block for which hash is
 *                          to be calculated
 * @param[in] Num_Chunks    The number of chunks
 *
 ****************************************************************************************
 */
__STATIC void lm_sha_256_calc_hash(uint32_t* Hash, uint8_t* Message,uint8_t Num_Chunks)
{
    uint32_t a,b,c,d,e,f,g,h;
    uint32_t W[64];
    uint8_t  t,ctr;
    uint8_t  Chunk_Num=0;
    uint8_t* Message_Ptr;

    for(Chunk_Num=0;Chunk_Num<Num_Chunks;Chunk_Num++)
    {
        Message_Ptr = &(Message[Chunk_Num*64]);

        /* Initialize the W for t<16                                                    */
        for(ctr=t=0;t<16;ctr+=4,t++)
        {
            W[t] = ( (Message_Ptr[ctr+0]<<24) | 
                     (Message_Ptr[ctr+1]<<16) | 
                     (Message_Ptr[ctr+2]<<8)  | 
                     Message_Ptr[ctr+3]
                   );
        }
        
        for(t=16;t<64;t++)
        {
            W[t] = lm_sigma1(W[t-2]) +  W[t-7] +  lm_sigma0(W[t-15])+ W[t-16];
        }

        a = Hash[0];
        b = Hash[1];
        c = Hash[2];
        d = Hash[3];
        e = Hash[4];
        f = Hash[5];
        g = Hash[6];
        h = Hash[7];

        for(t=0;t<64;t++)
        {
            uint32_t T1,T2;
            T1 = h + lm_sigma1_1(e) + lm_ch(e,f,g) + lm_sp_sha256k[t] + W[t];
            T2 = lm_sigma0_1(a) + lm_maj(a,b,c);
            h=g;
            g=f;
            f=e;
            e=d+T1;
            d=c;
            c=b;
            b=a;
            a=T1+T2;
        }
        Hash[0] += a;
        Hash[1] += b;
        Hash[2] += c;
        Hash[3] += d;
        Hash[4] += e;
        Hash[5] += f;
        Hash[6] += g;
        Hash[7] += h;
    }
}

/*
 ****************************************************************************************
 * @brief This function returns the position of the highest bit set in a uint32_t
 *
 * @param[in] x the input word
 *
 * @return uint32_t
 *
 ****************************************************************************************
 */
__STATIC uint32_t lm_word_highest_bit_idx(uint32_t x)
{
    uint32_t r = 0;
    if ( 0==x ) 
        return 0;
    if ( x & 0xffff0000 ) 
    { 
        x >>= 16; 
        r += 16; 
    }
    if ( x & 0x0000ff00 ) 
    { 
        x >>= 8; r += 8; 
    }
    if ( x & 0x000000f0 ) 
    { 
        x >>= 4; r += 4; 
    }
    if ( x & 0x0000000c ) 
    { 
        x >>= 2; r += 2; 
    }
    if ( x & 0x00000002 ) 
    { 
        r += 1; 
    }
    return (r+1);
}

/*
 ****************************************************************************************
 * @brief This function adds the number of words to be added
 *
 * @param[in] r  the result of the word addition
 * @param[in] a  One of the operand for addition
 * @param[in] b  Other operand for addition
 * @param[in] n  number of uint32_t words to be added
 *
 * @return the carry after addition.
 *
 ****************************************************************************************
 */

__STATIC uint32_t lm_word_add(uint32_t *r,uint32_t *a,uint32_t *b, int n)
{
    uint32_t c,l,t;
    int i;
    if (n <= 0) 
    {
        return((uint32_t)0);
    }

    c=0;
    for (i=0;i<n;i++)
    {
        t=a[i];
        t=(t+c);
        c=(t < c);
        l=(t+b[i]);
        c+=(l < t);
        r[i]=l;
    }
    return((uint32_t)c);
}

/*
 ****************************************************************************************
 * @brief This function subtracts the array pf two words
 *
 * @param[in] r  the result of the word addition
 * @param[in] a  One of the operand for addition
 * @param[in] b  Other operand for addition
 * @param[in] n  number of uint32_t words to be added
 *
 * @return uint32_t the borrow
 *
 ****************************************************************************************
 */
__STATIC uint32_t lm_word_sub(uint32_t *r, uint32_t *a, uint32_t *b, int n)
{
    uint32_t t1,t2;
    int c=0;
    int i;

    if (n == 0)
    {
        return((uint32_t)0);
    }

    for (i=0;i<n;i++)
    {
        t1=a[i]; 
        t2=b[i];
        r[i]=(t1-t2-c);
        if (t1 != t2) 
        {
            c=(t1 < t2);
        }
    }
    return(c);
}

/*
 ****************************************************************************************
 * @brief This function multiplies the array of uint32_t with a int
 *
 * @param[in]  rp      The result of the multiplication
 * @param[in]  ap      The array of number to be multiplied
 * @param[in]  num     The number of words to be multiplied
 * @param[in]  w       The number to be multiplied
 *
 * @return uint32_t 0 on success , non zero on failure
 *
 ****************************************************************************************
 */

__STATIC uint32_t lm_word_mul(uint32_t *rp,uint32_t *ap, uint16_t num, uint32_t w)
{
    uint32_t carry=0;
    uint32_t bl,bh;
    uint16_t i;

    if (num <= 0) 
    {
        return((uint32_t)0);
    }

    bl=LM_SPLBITS(w);
    bh=LM_SPHBITS(w);

    for (i=0;i<num;i++)
    {
        uint32_t m,m1,l,h;
        h = ap[i];
        l = LM_SPLBITS(h);
        h = LM_SPHBITS(h);
        m = bh*l;
        l *= bl;
        m1 = bl*h;
        h *= bh;
        m=(m+m1); 
        if (m < m1)
        {
            h+=LM_SPL2HBITS((uint32_t)1);
        }
        h += LM_SPHBITS(m);
        m1 = LM_SPL2HBITS(m);
        l+=m1;
        if (l < m1)
        {
            h++;
        }
        l+=carry;
        if(l< carry)
        {
            h++;
        }
        carry=h;
        rp[i]=l;
        
    }
    return(carry);
}

/*
 ****************************************************************************************
 * @brief This function does the multiplication and the addition of the words
 *
 * @param[in] rp     The result of the multiplication
 * @param[in] ap     The array of number to be multiplied
 * @param[in] num    The number of words to be multiplied
 * @param[in] w      The number to be multiplied
 *
 * @return uint32_t 0 on success , non zero on failure
 *
 ****************************************************************************************
 */
__STATIC uint32_t lm_word_mul_add(uint32_t *rp, const uint32_t *ap, uint16_t num, uint32_t w)
{
    uint32_t i,c=0;
    uint32_t bl,bh;
    
    if (num == 0) 
    {
        return((uint32_t)0);
    }

    bl=LM_SPLBITS(w);
    bh=LM_SPHBITS(w);

    for (i=0;i<num;i++)
    {
        uint32_t l,h;
        uint32_t m,m1;
        h = ap[i];
        l = LM_SPLBITS(h);
        h = LM_SPHBITS(h);
        m = bh*l;
        l *= bl;
        m1 = bl*h;
        h *= bh;
        m=(m+m1); 
        if (m < m1)
        {
            h += LM_SPL2HBITS((uint32_t)1);
        }
        h += LM_SPHBITS(m);
        m1 = LM_SPL2HBITS(m);
        l+=m1;
        if (l < m1)
        {
            h++;
        }
        l=(l+ c); 
        if (l < c) 
        {
            h++;
        }
        c=rp[i];
        l=(l+c); 
        if (l < c)
        {
            h++;
        }
        c=h;
        rp[i]=l;
    }
    return(c);
} 

/*
 ****************************************************************************************
 * @brief This function is used to square the number
 *
 * @param[in] r    The square of the array
 * @param[in] a    The input number to be squared
 * @param[in] n    The number of elements in the array a
 *
 * @return uint32_t 0 on success , non zero on failure
 *
 ****************************************************************************************
 */
__STATIC void lm_word_sqr(uint32_t *r, const uint32_t *a, int n)
{
    int i;
    if (n == 0) 
    {
        return;
    }
    for (i=0;i<n;i++)
    {
        uint32_t l,h,m;
        h=a[i];
        l = LM_SPLBITS(h);
        h = LM_SPHBITS(h);
        m =(l)*(h);
        l*=l;
        h*=h;
        h+=(m & LM_SP_WORD_MASK2h1)>>(LM_SP_WORD_BITS4-1);
        m =(m & LM_SP_WORD_MASK2l)<<(LM_SP_WORD_BITS4+1);
        l=(l+m); 
        if (l < m)
        {
            h++;
        }
        r[2*i]=l;
        r[2*i+1]=h;
    }
}

/*
 ****************************************************************************************
 * @brief This function is used to get the number of words in the N-192 number
 *
 * @param[in] a     The input
 * @param[in] Type  Type of the input
 *
 * @return the number of words in a number
 *
 ****************************************************************************************
 */
__STATIC uint16_t lm_n_get_words(void* a,uint32_t type)
{
    int16_t i=0;
    
    type *= LM_SP_NUM_192_BYTES;

    for(i=(type-1);i>=0;i--)
    {
        if((((lm_sp_num_384*)a)->Number[i]))
        {
            break;
        }
    }
    return (i+1);
}

/*
 ****************************************************************************************
 * @brief This function returns the number of bits in a given number
 *
 * @param[in]  a     The input
 * @param[in]  Type  Type of the input
 *
 * @return number of bits in a given number
 *
 ****************************************************************************************
 */
__STATIC int lm_n_num_bits(void *a,uint32_t type)
{
    int i = 0;
    type *= LM_SP_NUM_192_BYTES;
    uint32_t result = 0;

    if (lm_n_is_zero(a,type))
    {
        return 0;
    }
    for(i=(type-1);i>=0;i--)
    {
    	result = ((lm_sp_num_384*)a)->Number[i];
        if(result)
        {
            break;
        }
    }
    return ((i * LM_SP_NUM_192_BITS) + lm_word_highest_bit_idx(result));
}

/*
 ****************************************************************************************
 * @brief This function os used to make a given number zero
 *
 * @param[in] a     The input
 * @param[in] Type  Type of the input
 ****************************************************************************************
 */

__STATIC void lm_n_zero(void* a,uint32_t type)
{
    if(type==2)
    {
        memset(a,0,sizeof(lm_sp_num_384));
    }
    else
    {
        memset(a,0,sizeof(lm_sp_num_192));
    }
}

/*
 ****************************************************************************************
 * @brief This function is used to check if the input number is one
 *
 * @param[in]  a     The input
 * @param[in]  Type  Type of the input
 *
 * @return nonzero if number is one else zero.
 *
 ****************************************************************************************
 */
__STATIC int lm_n_is_one(void *a,uint32_t type)
{
    uint16_t i;
    type*=LM_SP_NUM_192_BYTES;
    for(i=1;i < type;i++)
    {
        if(((lm_sp_num_384*)a)->Number[i])
            return 0;
    }
    if(((lm_sp_num_384*)a)->Number[0]!=1)
    {
        return 0;
    }
    return 1;    
}

/*
 ****************************************************************************************
 * @brief This function copies the number to other number.
 *
 * @param[in] dest  The destination of copy
 * @param[in] src   The source of copy
 * @param[in] Type  Type of the input
 *
 * @return non zero on success and vice-versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n_copy(void *dest, void *src,uint32_t type)
{
    if(dest==src)
    {
        return 1;
    }
    else
    {
        if(type==2)
        {
            memset(dest,0,sizeof(lm_sp_num_384));
            memcpy(dest,src,sizeof(lm_sp_num_384));
        }
        else
        {
            memset(dest,0,sizeof(lm_sp_num_192));
            memcpy(dest,src,sizeof(lm_sp_num_192));
        }
    }
    return 1;
}

/*
 ****************************************************************************************
 * @brief This function checks if the given bit in the number is set or clear
 *
 * @param[in] a       The input
 * @param[in] bit     The bit number to be checked for value
 * @param[in] Type    The type of the number
 *
 * @return non-zero if bit is set and vice-versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n_is_set(void* a,uint16_t bit,uint32_t type)
{
    uint16_t word;
    lm_sp_num_384* tmp;
    tmp = (lm_sp_num_384*)a;
    word = bit/LM_SP_NUM_192_BITS;
    bit = bit - (word * LM_SP_NUM_192_BITS);

    if(word >= (LM_SP_NUM_192_BYTES*type))
    {
        return 0;
    }
    else
    {
        return (tmp->Number[word] & ((uint32_t)1)<<bit)?1:0;
    }
}

/*
 ****************************************************************************************
 * @brief This functions does the unsigned comparison of two NUM192 numbers
 *
 * @param[in] LM_SP_NUM_192* a: One of the operand for comparison
 * @param[in] LM_SP_NUM_192* b: other operand for comparison
 *
 * @return non zero if not equal else zero
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_ucmp(lm_sp_num_192*a,lm_sp_num_192  *b)
{
    int i;
    uint32_t t1,t2;

    for (i=(LM_SP_NUM_192_BYTES-1); i>=0; i--)
    {
        t1= a->Number[i];
        t2= b->Number[i];
        if (t1 != t2)
            return((t1 > t2) ? 1 : -1);
    }
    return(0);
}

/*
 ****************************************************************************************
 * @brief This functions does the unsigned comparison of NUM192 and NUM384
 *        numbers
 *
 * @param[in] lm_sp_num_192* a: One of the operand for comparison
 * @param[in] lm_sp_num_384* b: other operand for comparison
 *
 * @return non zero if not equal else zero
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_384_ucmp(lm_sp_num_384 *a,lm_sp_num_192* b )
{
    int la = lm_n_num_bits((void*)a,LM_SP_TYPE_NUM_384);
    if(la>192)
    {
        return 1;
    }
    return lm_n192_ucmp((lm_sp_num_192*)a,b);
}

/*
 ****************************************************************************************
 * @brief This function does the comparison of the signed numbers
 *
 * @param[in] a One of the operand for comparison
 * @param[in] b Other operand for comparison
 *
 * @return non zero if not equal else zero
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_384_cmp(lm_sp_num_384 *a,lm_sp_num_192* b )
{
    int i;
    if (a->Neg != b->Neg)
    {
        if (a->Neg)
        {
            return(-1);
        }
        else
        {
            return(1);
        }
    }

    i = lm_n192_384_ucmp(a,b);
    if (a->Neg)
    { 
        return -i;
    }
    else    
    { 
        return i;
    }
}

/*
 ****************************************************************************************
 * @brief This function subtracts two unsigned numbers
 *
 * @param[in] r      The result of subtraction
 * @param[in] a      The operand for the subtraction
 * @param[in] b      The operand for the subtraction
 *
 * @return Borrow
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_usub(lm_sp_num_192 *r, lm_sp_num_192 *a, lm_sp_num_192 *b)
{
    int c=0;
    lm_n_zero(r,LM_SP_TYPE_NUM_192);
    c = lm_word_sub(r->Number,a->Number,b->Number,LM_SP_NUM_192_BYTES);
    if(c)
    {
        return 0;
    }
    return 1;
}

/*
 ****************************************************************************************
 * @brief This function performs the addition of two 192 bit numbers
 *
 * @param[in] r    The result of addition
 * @param[in] a    The operand for the addition
 * @param[in] b    The operand for the addition
 *
 * @return non zero on success and vice versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_uadd(lm_sp_num_384 *r, lm_sp_num_192 *a, lm_sp_num_192 *b)
{
    uint32_t c=0;

    lm_n_zero(r,LM_SP_TYPE_NUM_384);
    c = lm_word_add(r->Number,a->Number,b->Number,LM_SP_NUM_192_BYTES);
    r->Number[LM_SP_NUM_192_BYTES]=c;
    return 1;
}

/*
 ****************************************************************************************
 * @brief This function does the subtraction of two signed 192 bit numbers
 *
 * @param[in] r       The result of subtraction
 * @param[in] a       The operand for the subtraction
 * @param[in] b       The operand for the subtraction
 *
 * @return non zero on success and vice versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_sub(lm_sp_num_384* r,lm_sp_num_192 *a,lm_sp_num_192 *b)
{
    int add=0,neg=0;
    lm_sp_num_192*tmp;

    if (a->Neg)
    {
        if (b->Neg)
        { 
            tmp=a; 
            a=b; 
            b=tmp; 
        }
        else
        { 
            add=1; 
            neg=1; 
        }
    }
    else
    {
        if (b->Neg) 
        { 
            add=1; 
            neg=0; 
        }
    }

    if (add)
    {
        if (!lm_n192_uadd(r,a,b))
        {
            return(0);
        }
        r->Neg=neg;
        return(1);
    }

    if (lm_n192_ucmp(a,b) < 0)
    {
        if (!lm_n192_usub((lm_sp_num_192*)r,b,a))
        {
            return(0);
        }
        r->Neg=1;
    }
    else
    {
        if (!lm_n192_usub((lm_sp_num_192*)r,a,b))
        {
            return(0);
        }
        r->Neg=0;
    }
    return(1);
}

/*
 ****************************************************************************************
 * @brief This function does the addition of two signed 192 bit numbers
 *
 * @param[in] r        The result of addition
 * @param[in] a        The operand for the addition
 * @param[in] b        The operand for the addition
 *
 * @return non zero on success and vice versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_add(lm_sp_num_384 *r, lm_sp_num_192 *a, lm_sp_num_192 *b)
{
    lm_sp_num_192 *tmp;
    int a_Neg = a->Neg, ret;

    if (a_Neg ^ b->Neg)
    {
        if (a_Neg)
        { 
            tmp=a; 
            a=b; 
            b=tmp; 
        }

        if (lm_n192_ucmp(a,b) < 0)
        {
            if (!lm_n192_usub((lm_sp_num_192*)r,b,a))
            {
                return(0);
            }
            r->Neg=1;
        }
        else
        {
            if (!lm_n192_usub((lm_sp_num_192*)r,a,b))
            {
                return(0);
            }
            r->Neg=0;
        }
        return(1);
    }

    ret = lm_n192_uadd(r,a,b);
    r->Neg = a_Neg;
    return ret;
}


/*
 ****************************************************************************************
 * @brief This function performs the left shift by one for 192 bit number mul by 2
 *
 * @param[in] r      The result of shifting
 * @param[in] a      The operand for the shifting
 *
 * @return non-zero on success and vice-versa.
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_lshift1(lm_sp_num_384 *r, lm_sp_num_192 *a)
{
    uint32_t *ap,*rp,t,c;
    int i;

    if(r!=(lm_sp_num_384*)a)
    {
        lm_n_zero(r,LM_SP_TYPE_NUM_384);
        lm_n_copy(r,a,LM_SP_TYPE_NUM_192);
    }
    ap=a->Number;
    rp=r->Number;
    c=0;

    for (i=0; i<LM_SP_NUM_192_BYTES; i++)
    {
        t= *(ap++);
        *(rp++)=((t<<1)|c);
        c=(t & LM_SP_NUM_192_SIGN_BIT)?1:0;
    }
    if (c)
    {
        *rp=1;
    }
    return(1);
}

/*
 ****************************************************************************************
 * @brief This function performs the right shift by one
 *
 * @param[in] r        The result of shifting
 * @param[in] a        The operand for the shifting
 * @param[in] Type     Type of the operand
 *
 * @return non-zero on success and vice-versa.
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_rshift1(void *r, void *a,uint32_t type)
{
    uint32_t *ap,*rp,t,c;
    int i;

    if (lm_n_is_zero(a,type))
    {
        lm_n_zero(r,type);
        return(1);
    }
    if (a != r)
    {
        ((lm_sp_num_384*)r)->Neg=((lm_sp_num_384*)a)->Neg;
    }

    ap=((lm_sp_num_384*)a)->Number;
    rp=((lm_sp_num_384*)r)->Number;
    c=0;
    type *= LM_SP_NUM_192_BYTES;
    type -=1;
    for (i=type; i>=0; i--)
    {
        t=ap[i];
        rp[i]=(t>>1)|c;
        c=(t&1)?LM_SP_NUM_192_SIGN_BIT:0;
    }
    return(1);
}


/*
 ****************************************************************************************
 * @brief This function performs the left shift operation.
 *
 * @param[in] r    The result
 * @param[in] a    The operand
 * @param[in] n    The number of bits to be shifted
 * @param[in] type Type of the number
 *
 * @return non-zero on success and vice-versa.
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_lshift(lm_sp_num_384 *r, void *a, uint16_t n,uint32_t type)
{
    int i,nw,lb,rb;
    uint32_t *t,*f;
    uint32_t l;
    
    type *= LM_SP_NUM_192_BYTES;
    if(r!=a)
    {
        lm_n_zero(r,LM_SP_TYPE_NUM_384);
    }

    
    if(n>(192*type))
    {
        lm_n_zero(r,LM_SP_TYPE_NUM_384);
        return 1;
    }

    r->Neg=((lm_sp_num_384*)a)->Neg;

    nw = n / LM_SP_NUM_192_BITS;
    lb = n - (nw * LM_SP_NUM_192_BITS);
    rb = LM_SP_NUM_192_BITS-lb;
    f= ((lm_sp_num_384*)a)->Number;
    t=r->Number;

    if (lb == 0)
    {
        for (i=(type-1); i>=0; i--)
        {
            t[nw+i]=f[i];
        }
    }
    else
    {
        for (i=(type-1); i>=0; i--)
        {
            l=f[i];
            t[nw+i+1]|=(l>>rb);
            t[nw+i]=(l<<lb);
        }
    }
    memset(t,0,nw*sizeof(t[0]));
    return(1);
}


/*
 ****************************************************************************************
 * @brief This function performs the right shift operation
 *
 * @param[in] r       The result
 * @param[in] a       The operand
 * @param[in] n       The number of bits to be shifted
 *
 * @return non-zero on success and vice-versa.
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_rshift(lm_sp_num_192 *r,lm_sp_num_192 *a, int n)
{
    int i,j,nw,lb,rb;
    uint32_t *t,*f;
    uint32_t l,tmp;

    nw=n/LM_SP_NUM_192_BITS;
    rb = n - (nw * LM_SP_NUM_192_BITS);
    lb=LM_SP_NUM_192_BITS-rb;

    if (n  >  192)
    {
        lm_n_zero(r,LM_SP_TYPE_NUM_192);
        return(1);
    }
    
    if (r != a)
    {
        r->Neg=a->Neg;
    }
    else
    {
        if (n == 0)
            return 1;
    }

    f= &(a->Number[nw]);
    t=r->Number;
    j=LM_SP_NUM_192_BYTES-nw;

    if (rb == 0)
    {
        for (i=j; i != 0; i--)
            *(t++)= *(f++);
    }
    else
    {
        l= *(f++);
        for (i=j-1; i != 0; i--)
        {
            tmp =(l>>rb);
            l= *(f++);
            *(t++) =(tmp|(l<<lb));
        }
        *(t++) =(l>>rb);
    }
    return(1);
}

/*
 ****************************************************************************************
 * @brief This function multiplies two lm_sp_num_192numbers.
 *
 * @param[in] r      The result
 * @param[in] a      The operand for the Mul
 * @param[in] b      The operand for the Mul
 *
 * @return non-zero on success and vice-versa.
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_mul(lm_sp_num_384* r,lm_sp_num_192 *a,lm_sp_num_192 *b)
{
    uint16_t i;
    uint32_t *rr;
    uint16_t  na,nb;

    na = lm_n_get_words(a,LM_SP_TYPE_NUM_192);
    nb = lm_n_get_words(b,LM_SP_TYPE_NUM_192);
    lm_n_zero(r,LM_SP_TYPE_NUM_384);
    if( (!na) || (!nb))
    {
        return 1;
    }

    if(na<nb)
    {
        i = na;
        na =nb;
        nb = i;

        rr = (uint32_t *)a;
        a = b;
        b = (lm_sp_num_192*) rr;

    }
    rr = &(r->Number[na]);

    rr[0]=lm_word_mul(r->Number,a->Number,na,b->Number[0]);
    
    for (i=0;i<(nb-1);i++)
    {
        rr[i+1]=lm_word_mul_add(&(r->Number[i+1]),(a->Number),na, b->Number[i+1]);
    }    
    return 1;    
}

/*
 ****************************************************************************************
 * @brief This function squares two lm_sp_num_192 numbers.
 *
 * @param[in] lm_sp_num_384* r,The result
 * @param[in] lm_sp_num_192* a, The operand for the Sqr
 *
 * @return non-zero on success and vice-versa.
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_sqr(lm_sp_num_384 *r, lm_sp_num_192 *a)
{
    lm_sp_num_384 tmp;
    int i,j,max,n;
    uint32_t *ap;
    uint32_t *rp;

    r->Neg=0;
    lm_n_zero(&tmp,LM_SP_TYPE_NUM_384);
    n=lm_n_get_words(a,LM_SP_TYPE_NUM_192);
    max=n<<1;
    ap = a->Number;
    rp=r->Number;
    rp[0]=rp[max-1]=0;
    rp++;
    j=n;

    if (--j > 0)
    {
        ap++;
        rp[j]=lm_word_mul(rp,ap,(uint16_t) j,ap[-1]);
        rp+=2;
    }

    for (i=n-2; i>0; i--)
    {
        j--;
        ap++;
        rp[j]=lm_word_mul_add(rp,ap,(uint16_t) j,ap[-1]);
        rp+=2;
    }

    lm_word_add(r->Number,r->Number,r->Number,max);
    lm_word_sqr(tmp.Number,a->Number,n);
    lm_word_add(r->Number,r->Number,tmp.Number,max);
    return 1;
}

/*
 ****************************************************************************************
 * @brief This function does the subtraction of two signed 192 bit numbers from
 *        384 bit number
 *
 * @param[in] r    The result of subtraction
 * @param[in] a    The operand for the subtraction
 * @param[in] b    The operand for the subtraction
 *
 * @return non zero on success and vice versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n384_192_sub(lm_sp_num_192 *r, lm_sp_num_384 *a, lm_sp_num_192 *b)
{
    int c=0;
    c = lm_word_sub(r->Number,a->Number,b->Number,LM_SP_NUM_192_BYTES);
    if(c)
    {
        if(a->Number[LM_SP_NUM_192_BYTES])
        {
            a->Number[LM_SP_NUM_192_BYTES]-=c;
            if(a->Number[LM_SP_NUM_192_BYTES])
            {
                return 0;
            }
        }
    }
    return 1;

}

/*
 ****************************************************************************************
 * @brief This function does the modular addition of two 192 both number.
 *
 * @param[in] r     The result of addition
 * @param[in] a     The operand for the addition
 * @param[in] b     The operand for the addition
 *
 * @return non zero on success and vice versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_mod_add(lm_sp_num_192 *r, lm_sp_num_192 *a, lm_sp_num_192 *b)
{
    lm_sp_num_384 tmp;

    memset((uint8_t*)&tmp, 0, sizeof(lm_sp_num_384));

    if (!lm_n192_uadd(&tmp,a, b))
    {
        return 0;
    }

    if (lm_n192_384_ucmp(&tmp, (lm_sp_num_192*)&lm_sp_p192_field) >= 0)
    {
        return lm_n384_192_sub(r, &tmp, (lm_sp_num_192*)&lm_sp_p192_field);
    }
    else
    {
        return lm_n_copy(r,&tmp,LM_SP_TYPE_NUM_192);
    }
}

/*
 ****************************************************************************************
 * @brief This function performs the modular sub.
 *
 * @param[in] r  The result of sub
 * @param[in] a  The operand for the sub
 * @param[in] b  The operand for the sub
 *
 * @return non zero on success and vice versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_mod_sub(lm_sp_num_192 *r, lm_sp_num_192 *a, lm_sp_num_192 *b)
{
    lm_sp_num_384 tmp;

    memset((uint8_t*)&tmp, 0, sizeof(lm_sp_num_384));

    if (!lm_n192_sub(&tmp, a, b)) return 0;
    if (tmp.Neg)
    {
        return (lm_n192_add((lm_sp_num_384*)r,(lm_sp_num_192*)&tmp,
                        (lm_sp_num_192*)&lm_sp_p192_field));
    }
    else
    {
        return lm_n_copy(r,&tmp,LM_SP_TYPE_NUM_192);
    }
}

/**
 ****************************************************************************************
 * @brief This function is used to find the Modulus with the P-192 field.
 *
 * @param[in] r,The result
 * @param[in] a, The operand for the Modulus
 *
 * @return non-zero on success and vice-versa.
 *
 ****************************************************************************************
 */
__STATIC int lm_sp_n192_n_mod(lm_sp_num_192 *r, lm_sp_num_384 *a)
{
    int i;
    uint32_t *res;
    lm_sp_num_384 tmp1;
    lm_sp_num_192 tmp2;

    memset((uint8_t*)&tmp1, 0, sizeof(tmp1));
    memset((uint8_t*)&tmp2, 0, sizeof(tmp2));

    r->Neg=0;
    if(lm_n_is_zero(a,LM_SP_TYPE_NUM_384))
    {
        return lm_n_copy(r,a,LM_SP_TYPE_NUM_384);
    }

    i=lm_n192_384_cmp(a,(lm_sp_num_192*)&lm_sp_p192_field);
    if(i==0)
    {
        lm_n_zero(r,LM_SP_TYPE_NUM_192);
        return 1;
    }
    else if (i<0)
    {
        return lm_n_copy(r,a,LM_SP_TYPE_NUM_192);
    }
    i=0;
    if(!lm_n_copy(&tmp1,a,LM_SP_TYPE_NUM_192))
    {
        return 0;
    }
    res = r->Number;

    lm_n_zero(&tmp2,LM_SP_TYPE_NUM_192);
    tmp2.Number[0]= a->Number[6];
    tmp2.Number[1]= a->Number[7];
    tmp2.Number[2]= a->Number[6];
    tmp2.Number[3]= a->Number[7];

    if(lm_word_add(res,tmp1.Number,tmp2.Number,LM_SP_NUM_192_BYTES))
    {
        i++;
    }

    lm_n_zero(&tmp2,LM_SP_TYPE_NUM_192);
    tmp2.Number[2]= a->Number[8];
    tmp2.Number[3]= a->Number[9];
    tmp2.Number[4]= a->Number[8];
    tmp2.Number[5]= a->Number[9];

    if(lm_word_add(res,res,tmp2.Number,LM_SP_NUM_192_BYTES))
    {
        i++;
    }

    lm_n_zero(&tmp2,LM_SP_TYPE_NUM_192);
    tmp2.Number[0]= a->Number[10];
    tmp2.Number[1]= a->Number[11];
    tmp2.Number[2]= a->Number[10];
    tmp2.Number[3]= a->Number[11];
    tmp2.Number[4]= a->Number[10];
    tmp2.Number[5]= a->Number[11];

    if(lm_word_add(res,res,tmp2.Number,LM_SP_NUM_192_BYTES))
    {
        i++;
    }

    while(i)
    {
        lm_word_sub(res,res,(uint32_t*)lm_sp_p192_field.Number,LM_SP_NUM_192_BYTES);
        --i;
    }
    if(lm_n192_ucmp(r,(lm_sp_num_192*)&lm_sp_p192_field)>=0)
    {
        lm_word_sub(res,res,(uint32_t*)lm_sp_p192_field.Number,LM_SP_NUM_192_BYTES);
    }

    return 1;
}

/*
 ****************************************************************************************
 * @brief This function performs the modular mul
 *
 * @param[in] r    The result of MUL
 * @param[in] a    The operand for the MUL
 * @param[in] b    The operand for the MUL
 *
 * @return non zero on success and vice versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_mod_mul(lm_sp_num_192 *r, lm_sp_num_192 *a, lm_sp_num_192 *b)
{
    lm_sp_num_384 t;

    memset((uint8_t*)&t, 0, sizeof(t));

    if (a == b)
    { 
        if (!lm_n192_sqr(&t,a))
            return 0;
    }
    else
    { 
        if (!lm_n192_mul(&t,a,b))
        {
            return 0;
        }
    }
    if (!lm_sp_n192_n_mod(r,&t))
    {
        return 0;
    }
    return 1;
}


/*
 ****************************************************************************************
 * @brief This function performs the modular sqr
 *
 * @param[in] r     The result of sqr
 * @param[in] a     The operand for the sqr
 * @param[in] b     The operand for the sqr
 *
 * @return non zero on success and vice versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_mod_sqr(lm_sp_num_192 *r, lm_sp_num_192 *a)
{
    lm_sp_num_384 tmp;
    lm_n_zero(&tmp,LM_SP_TYPE_NUM_384);
    if (!lm_n192_sqr(&tmp, a))
    {
        return 0;
    }
    return lm_sp_n192_n_mod(r, &tmp);
}

/*
 ****************************************************************************************
 * @brief This function performs the modular left shift or mul by 2
 *
 * @param[in] r      The result of sqr
 * @param[in] a      The operand for the sqr
 *
 * @return non zero on success and vice versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_mod_lshift1_quick(lm_sp_num_192 *r, lm_sp_num_192 *a)
{
    lm_sp_num_384 tmp;
    lm_n_zero(&tmp,LM_SP_TYPE_NUM_384);
    if (!lm_n192_lshift1(&tmp, a))
    {
        return 0;
    }
    if (lm_n192_384_cmp(&tmp, (lm_sp_num_192*)&lm_sp_p192_field) >= 0)
    {
        return lm_n384_192_sub(r, &tmp,(lm_sp_num_192*)&lm_sp_p192_field);
    }
    else
    {
        return lm_n_copy(r,&tmp,LM_SP_TYPE_NUM_192);
    }
}

/*
 ****************************************************************************************
 * @brief This function performs the modular left shift.
 *
 * @param[in] r       The result of sqr
 * @param[in] a       The operand for the sqr
 * @param[in] n       The number of bits to be shifted
 *
 * @return non zero on success and vice versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_mod_lshift_quick(lm_sp_num_192 *r, lm_sp_num_192 *a, int n)
{
    lm_sp_num_384 tmp;

    lm_n_zero(&tmp,LM_SP_TYPE_NUM_384);
    lm_n_copy(&tmp,a,LM_SP_TYPE_NUM_192);

    while (n > 0)
    {
        int max_shift;

        max_shift = LM_SP_NUM_192_BITS*LM_SP_NUM_192_BYTES - lm_n_num_bits(&tmp,LM_SP_TYPE_NUM_192);

        if (max_shift < 0)
        {
            return 0;
        }

        if (max_shift > n)
        {
            max_shift = n;
        }

        if (max_shift)
        {
            if (!lm_n192_lshift(&tmp, &tmp, max_shift,LM_SP_TYPE_NUM_192))
            {
                return 0;
            }
            n -= max_shift;
        }
        else
        {
            if (!lm_n192_lshift1(&tmp, (lm_sp_num_192*)&tmp))
            {
                return 0;
            }
            --n;
        }
        if (lm_n192_384_cmp(&tmp, (lm_sp_num_192*)&lm_sp_p192_field) >= 0)
        {
            if (!lm_n384_192_sub((lm_sp_num_192*)&tmp,
                               &tmp, 
                               (lm_sp_num_192*)&lm_sp_p192_field))
            {
                return 0;
            }
        }
    }
    lm_n_copy(r,&tmp,LM_SP_TYPE_NUM_192);
    return 1;
}


/*
 ****************************************************************************************
 * @brief This function returns the inverse of a number i.e. solves ax=1.
 *
 * @param[in] r         The result of sqr
 * @param[in] a         The operand for the sqr
 *
 * @return non zero on success and vice versa
 *
 ****************************************************************************************
 */
__STATIC int lm_n192_mod_inverse(lm_sp_num_192 *in,lm_sp_num_192 *a)
{
    lm_sp_num_192 X,Y;
    lm_sp_num_192 A;
    lm_sp_num_192 B;
    uint16_t shift;

    memset((uint8_t*)&A, 0, sizeof(A));
    memset((uint8_t*)&B, 0, sizeof(B));

    lm_sp_n_one (&X,LM_SP_TYPE_NUM_192);
    lm_n_zero(&Y,LM_SP_TYPE_NUM_192);

    if (!lm_n_copy(&B,a,LM_SP_TYPE_NUM_192))
    {
        return 0;
    }
    if (!lm_n_copy(&A,(lm_sp_num_192*)&lm_sp_p192_field,LM_SP_TYPE_NUM_192))
    {
        return 0;
    }
    
    A.Neg = 0;

    if (B.Neg || (lm_n192_ucmp(&B, &A) >= 0))
    {
        lm_sp_num_384 tmp;
        lm_n_zero(&tmp,LM_SP_TYPE_NUM_384);
        lm_n_copy(&tmp,&B,LM_SP_TYPE_NUM_192);
        if (!lm_sp_n192_n_mod(&B, (lm_sp_num_384*)&tmp))
        {
            return 0;
        }
    }
    while (!lm_n_is_zero(&B,LM_SP_TYPE_NUM_192))
    {
        shift = 0;
        while (!lm_n_is_set(&B,shift,LM_SP_TYPE_NUM_192))
        {
            shift++;
            if (X.Number[0]&0x01)
            {
                lm_sp_num_384 tmp;
                if (!lm_n192_add(&tmp, &X,(lm_sp_num_192*)&lm_sp_p192_field))
                {
                    return 0;
                }
                if (!lm_n192_rshift1(&tmp, &tmp, LM_SP_TYPE_NUM_384))
                {
                    return 0;
                }
                if(!lm_sp_n192_n_mod(&X,&tmp))
                {
                    return 0;
                }
            }
            else
            {
                if(!lm_n192_rshift1(&X, &X, LM_SP_TYPE_NUM_192))
                {
                    return 0;
                }
            }
        }
        if (shift > 0)
        {
            if (!lm_n192_rshift(&B, &B, shift))
            {
                return 0;
            }
        }

        shift = 0;
        while (!lm_n_is_set(&A,shift,LM_SP_TYPE_NUM_192))
        {
            shift++;

            if (Y.Number[0]&0x01)
            {
                lm_sp_num_384 tmp;
                if (!lm_n192_add(&tmp, &Y, (lm_sp_num_192*)&lm_sp_p192_field))
                {
                    return 0;
                }
                if (!lm_n192_rshift1(&tmp, &tmp,LM_SP_TYPE_NUM_384))
                {
                    return 0;
                }
                if(!lm_sp_n192_n_mod(&Y,&tmp))
                {
                    return 0;
                }
            }
            else
            {
                if(!lm_n192_rshift1(&Y, &Y, LM_SP_TYPE_NUM_192))
                {
                    return 0;
                }
            }
        }
        if (shift > 0)
        {
            if (!lm_n192_rshift(&A, &A, shift))
            {
                return 0;
            }
        }

        if (lm_n192_ucmp(&B, &A) >= 0)
        {
            if (!lm_n192_mod_sub(&X, &X, &Y))
            {
                return 0;
            }
            if (!lm_n192_mod_sub(&B, &B, &A))
            {
                return 0;
            }
        }
        else
        {
            if (!lm_n192_mod_sub(&Y, &Y, &X))
            {
                return 0;
            }
            if (!lm_n192_mod_sub(&A, &A, &B))
            {
                return 0;
            }
        }
    }
    if (lm_n_is_one(&A,LM_SP_TYPE_NUM_192))
    {
        if (!lm_n_copy(in,&Y,LM_SP_TYPE_NUM_192))
        {
            return 0;
        }
    }
    else
    {
        return 0;
    }
    return 1;
}

/*
 ****************************************************************************************
 * @brief This function checks of the point is at infinity
 *
 * @param[in] p        Input
 *
 * @return non zero if point is at infinity and vice-versa
 *
 ****************************************************************************************
 */
__STATIC int lm_p192_is_point_at_inf(lm_sp_p192_point *p)
{
    return lm_n_is_zero(&p->Z,LM_SP_TYPE_NUM_192);
}

__STATIC bool lm_p192_is_point_valid(lm_sp_p192_point *p)
{
    // Check to see if X and Y point exist on the ECDH curve.
    // This is only required for Public Keys recieved from the peer.
    // Y^2 = X^3 - 3X  + b

    lm_sp_num_192 Y_square;
    lm_sp_num_192 X_square;
    lm_sp_num_192 X_cube;
    lm_sp_num_192 double_X;
    lm_sp_num_192 tripple_X;
    lm_sp_num_192 interim_result1;
    lm_sp_num_192 interim_result2;

    memset(&Y_square.Number[0], 0, sizeof(Y_square.Number));
    Y_square.Neg = 0;
    memset(&X_square.Number[0], 0, sizeof(X_square.Number));
    X_square.Neg = 0;
    memset(&X_cube.Number[0], 0, sizeof(X_cube.Number));
    X_cube.Neg = 0;
    memset(&double_X.Number[0], 0, sizeof(double_X.Number));
    double_X.Neg = 0;
    memset(&tripple_X.Number[0], 0, sizeof(tripple_X.Number));
    tripple_X.Neg = 0;
    memset(&interim_result1.Number[0], 0, sizeof(interim_result1.Number));
    interim_result1.Neg = 0;
    memset(&interim_result2.Number[0], 0, sizeof(interim_result2.Number));
    interim_result2.Neg = 0;

    // First Determine Y^2
    lm_n192_mod_mul(&Y_square, &p->Y, &p->Y);

    // Now Determine X^3
    lm_n192_mod_mul(&X_square, &p->X, &p->X);
    lm_n192_mod_mul(&X_cube, &p->X, &X_square);

    // Determine 3x
    lm_n192_mod_add(&double_X, &p->X, &p->X);
    lm_n192_mod_add(&tripple_X, &p->X, &double_X);

    // X^3 -3x
    lm_n192_mod_sub(&interim_result1, &X_cube, &tripple_X);

    // interim_result + coeficient_b
    lm_n192_mod_add(&interim_result2, &interim_result1, (lm_sp_num_192 *) &lm_sp_p192_coef_b);

    // Now check if Y^2 = interim_result2 (x^3 -3x + b)
    return (memcmp(&Y_square.Number[0], &interim_result2.Number[0], 24) == 0);
}

/*
 ****************************************************************************************
 * @brief This function converts the uint8_t Array to uint32_t Array
 *
 * @param[out] Output                Output uint8_t size value
 * @param[in]  Input                 Input uint32_t size value
 * @param[in]  NumByte               Number of bytes
 *
 ****************************************************************************************
 */
__STATIC void lm_convert_u32_to_u8(uint8_t* OutPut, uint32_t* Input, uint32_t NumByte)
{
    uint8_t ctr=0, InputWordPos;
    uint32_t Temp;

    while(ctr<NumByte)
    {
        InputWordPos = (ctr>>2);
        memcpy(&Temp,&(Input[InputWordPos]),sizeof(uint32_t));
        OutPut[ctr]= Temp & 0xff;
        Temp>>=8;
        OutPut[ctr+1]= Temp & 0xff;
        Temp>>=8;
        OutPut[ctr+2]= Temp & 0xff;
        Temp>>=8;
        OutPut[ctr+3]= Temp & 0xff;
        ctr+=4;
    }
}
/*
 ****************************************************************************************
 * @brief This function swaps position values
 *
 * @param[out] OutputArray                Output array value
 * @param[in]  InputArray                 Input array value
 * @param[in]  NumByte                    Number of bytes
 *
 ****************************************************************************************
 */
__STATIC void lm_convert_u8_to_arr(uint8_t* OutputArray, uint8_t* InputArray, uint32_t NumByte)
{
    uint8_t  ctr = 0, Tmp;
    uint32_t HalfMark, SwapPosition;

    HalfMark = (NumByte>>1);

    while (ctr<HalfMark)
    {
        SwapPosition = NumByte - ctr;
        SwapPosition -=1;
        Tmp = InputArray[ctr];
        InputArray[ctr] = InputArray[SwapPosition];
        InputArray[SwapPosition] = Tmp;
        ctr++;
    }
}


/*
 * EXPRORTED FUNCTION DEFINITION
 * ****************************************************************************************
 */

int lm_n_is_zero(void* a,uint32_t type)
{
    uint16_t i;
    type *= LM_SP_NUM_192_BYTES;
    for(i=0;i < type;i++)
    {
        if(((lm_sp_num_384*)a)->Number[i])
            return 0;
    }
    return 1;
}

void lm_sp_sha256_calculate(uint8_t* Input_Message,uint32_t* SHA_256_Hash,uint32_t Length)
{
    uint8_t Num_Message_Chunk = lm_sha_256_pad_msg(Input_Message,Length);

    /* Initialize the hash                                                                */
    memcpy(SHA_256_Hash, lm_sp_sha_256hash_init,sizeof(uint32_t)*8);

    lm_sha_256_calc_hash(SHA_256_Hash,Input_Message,Num_Message_Chunk);
}

void lm_sp_n_one(void* a,uint32_t type)
{
    if(type==2)
    {
        memset(a,0,sizeof(lm_sp_num_384));
    }
    else
    {
        memset(a,0,sizeof(lm_sp_num_192));
    }
    ((lm_sp_num_192*)a)->Number[0] = 1;
}

int lm_sp_n192_convert_wnaf(signed char *r, lm_sp_num_192* input, uint32_t *ret_len)
{
    
    int window_val;
    uint32_t len, j;

    len = lm_n_num_bits(input,LM_SP_TYPE_NUM_192);
    window_val = input->Number[0] & LM_SP_WNAF_DIGIT_MASK;
    j = 0;
    while ((window_val != 0) || (j + LM_SP_WNAF_WINDOW + 1 < len))
    {

        int digit = 0;
        if (window_val & 1)
        {
            if (window_val & LM_SP_WNAF_MSB_BIT)
            {
                digit = window_val - LM_SP_WNAF_NEXT_DIGIT_BIT;

                if (j + LM_SP_WNAF_WINDOW + 1 >= len)
                {
                    digit = window_val & (LM_SP_WNAF_DIGIT_MASK >> 1);
                }
            }
            else
            {
                digit = window_val;
            }

            if ( digit <= -LM_SP_WNAF_MSB_BIT || 
                 digit >= LM_SP_WNAF_MSB_BIT || !(digit & 1)
               )
            {
                return 0;
            }
            window_val -= digit;
            if ( window_val != 0 && 
                 window_val != LM_SP_WNAF_NEXT_DIGIT_BIT && 
                 window_val != LM_SP_WNAF_MSB_BIT
               )
            {
                return 0;
            }
        }

        r[j++] = digit;

        window_val >>= 1;
        window_val += LM_SP_WNAF_MSB_BIT * lm_n_is_set(input, j + LM_SP_WNAF_WINDOW,LM_SP_TYPE_NUM_192);

        if (window_val > LM_SP_WNAF_NEXT_DIGIT_BIT)
        {
            return 0;
        }
    }

    if (j > len + 1)
    {
        return 0;
    }
    len = j;
    *ret_len = len;    
    return 1;
}

int lm_sp_p192_point_to_inf(lm_sp_p192_point *p)
{
    lm_n_zero(&p->Z,LM_SP_TYPE_NUM_192);
    return 1;
}

int lm_sp_p192_point_jacobian_to_affine(lm_sp_p192_point *p)
{
    lm_sp_num_192 Z_1;
    lm_sp_num_192 Z_2;

    memset((uint8_t*)&Z_1, 0, sizeof(Z_1));
    memset((uint8_t*)&Z_2, 0, sizeof(Z_2));

    if (lm_n_is_one(&p->Z,LM_SP_TYPE_NUM_192) || lm_p192_is_point_at_inf(p))
    {
        return 1;
    }

    if(!lm_n192_mod_inverse(&Z_1,&p->Z))
    {
        return 0;
    }
    if(!lm_n192_mod_sqr(&Z_2,&Z_1))
    {
        return 0;
    }
    if(!lm_n192_mod_mul(&p->X,&Z_2,&p->X))
    {
        return 0;
    }
    if(!lm_n192_mod_mul(&Z_2,&Z_2,&Z_1))
    {
        return 0;
    }

    if(!lm_n192_mod_mul(&p->Y,&Z_2,&p->Y))
    {
        return 0;
    }
    lm_sp_n_one(&p->Z,LM_SP_TYPE_NUM_192);
    return 1;
}

int lm_sp_p192_points_jacobian_to_affine(lm_sp_p192_point *points)
{
    uint32_t i;
    lm_sp_num_192 tmp0;
    lm_sp_num_192 tmp1;
    lm_sp_num_192 heap[8];

    memset((uint8_t*)&tmp0, 0, sizeof(lm_sp_num_192));
    memset((uint8_t*)&tmp1, 0, sizeof(lm_sp_num_192));
    memset(heap,0,sizeof(heap));
    
    for(i=0;i<4;i++)    
    {
        lm_n_copy((heap+4+i), &((points+i)->Z),LM_SP_TYPE_NUM_192);
    }
    
    for(i=3;i>0;i--)
    {
        if(!lm_n192_mod_mul(&heap[i],&heap[2*i],&heap[2*i+1]))
        {
            return 0;
        }
    }
    if(!lm_n192_mod_inverse(&heap[1],&heap[1]))
    {
        return 0;
    }

    for(i=2;i<8;i+=2)
    {
        if(!lm_n192_mod_mul(&tmp0,&heap[i/2],&heap[i+1]))
        {
            return 0;
        }    
        if(!lm_n192_mod_mul(&tmp1,&heap[i/2],&heap[i]))
        {
            return 0;
        }        
        if(!lm_n_copy(&heap[i],&tmp0,LM_SP_TYPE_NUM_192))
        {
            return 0;
        }
        if(!lm_n_copy(&heap[i+1],&tmp1,LM_SP_TYPE_NUM_192))
        {
            return 0;
        }
    }
    for (i = 4; i < 8; i++)
    {
        lm_sp_p192_point *p = &points[i-4];

        if (!lm_n_is_zero(&p->Z,LM_SP_TYPE_NUM_192))
        {
            if (!lm_n192_mod_sqr(&tmp1,&heap[i]))
            {
                return 0;
            }
            if (!lm_n192_mod_mul(&p->X, &p->X, &tmp1))
            {
                return 0;
            }

            if (!lm_n192_mod_mul(&tmp1, &tmp1, &heap[i]))
            {
                return 0;
            }
            if (!lm_n192_mod_mul(&p->Y, &p->Y, &tmp1))
            {
                return 0;
            }
            lm_sp_n_one(&p->Z,LM_SP_TYPE_NUM_192);
        }
    }

    return 1;
}

int lm_sp_pre_compute_points(lm_sp_p192_point *r)
{
    lm_sp_p192_point tmp;

    memset((uint8_t*)&tmp, 0, sizeof(tmp));

    int i;
    
    if(!lm_sp_p192_dbl(&tmp,&r[0]))
    {
        return 0;
    }
    for(i=1;i<4;i++)
    {
        if(!lm_sp_p192_add(&r[i],&r[i-1],&tmp))
        {
            return 0;
        }
    }
    return 1;
}


int lm_sp_p192_dbl(lm_sp_p192_point *r, lm_sp_p192_point *a)
{
    lm_sp_num_192 n0;
    lm_sp_num_192 n1;
    lm_sp_num_192 n2;
    lm_sp_num_192 n3;

    memset((uint8_t*)&n0, 0, sizeof(n0));
    memset((uint8_t*)&n1, 0, sizeof(n1));
    memset((uint8_t*)&n2, 0, sizeof(n2));
    memset((uint8_t*)&n3, 0, sizeof(n3));

    if (lm_p192_is_point_at_inf(a))
    {
        lm_n_zero(&r->Z,LM_SP_TYPE_NUM_192);
        return 1;
    }

    if (lm_n_is_one(&a->Z,LM_SP_TYPE_NUM_192))
    {
        if (!lm_n192_mod_sqr(&n0,&a->X))
        {
            return 0;
        }
        if (!lm_n192_mod_lshift1_quick(&n1, &n0))
        {
            return 0;
        }
        if (!lm_n192_mod_add(&n0,&n0,&n1))
        {
            return 0;
        }
        if (!lm_n192_mod_add(&n1, &n0, (lm_sp_num_192*)&lm_sp_p192_data.A))
        {
            return 0;
        }
    }
    else
    {
        if (!lm_n192_mod_sqr(&n1, &a->Z))
        {
            return 0;
        }
        if (!lm_n192_mod_add(&n0, &a->X, &n1))
        {
            return 0;
        }
        if (!lm_n192_mod_sub(&n2, &a->X, &n1))
        {
            return 0;
        }
        if (!lm_n192_mod_mul(&n1, &n0, &n2))
        {
            return 0;
        }
        if (!lm_n192_mod_lshift1_quick(&n0, &n1))
        {
            return 0;
        }
        if (!lm_n192_mod_add(&n1, &n0, &n1))
        {
            return 0;
        }
    }

    if (lm_n_is_one(&a->Z,LM_SP_TYPE_NUM_192))
    {
        if (!lm_n_copy(&n0, &a->Y,LM_SP_TYPE_NUM_192))
        {
            return 0;
        }
    }
    else
    {
        if (!lm_n192_mod_mul(&n0, &a->Y, &a->Z))
        {
            return 0;
        }
    }
    if (!lm_n192_mod_lshift1_quick(&r->Z, &n0))
    {
        return 0;
    }

    if (!lm_n192_mod_sqr(&n3, &a->Y))
    {
        return 0;
    }
    if (!lm_n192_mod_mul(&n2, &a->X, &n3))
    {
        return 0;
    }
    if (!lm_n192_mod_lshift_quick(&n2, &n2, 2))
    {
        return 0;
    }

    if (!lm_n192_mod_lshift1_quick(&n0, &n2))
    {
        return 0;
    }
    if (!lm_n192_mod_sqr(&r->X, &n1))
    {
        return 0;
    }
    if (!lm_n192_mod_sub(&r->X, &r->X, &n0))
    {
        return 0;
    }

    if (!lm_n192_mod_sqr(&n0, &n3))
    {
        return 0;
    }
    if (!lm_n192_mod_lshift_quick(&n3, &n0, 3))
    {
        return 0;
    }

    if (!lm_n192_mod_sub(&n0, &n2, &r->X))
    {
        return 0;
    }
    if (!lm_n192_mod_mul(&n0, &n1, &n0))
    {
        return 0;
    }
    if (!lm_n192_mod_sub(&r->Y, &n0, &n3))
    {
        return 0;
    }
    return 1;

}

int lm_sp_p192_add(lm_sp_p192_point *r, lm_sp_p192_point *a, lm_sp_p192_point *b)
{
    lm_sp_num_192 n0;
    lm_sp_num_192 n1;
    lm_sp_num_192 n2;
    lm_sp_num_192 n3;
    lm_sp_num_192 n4;
    lm_sp_num_192 n5;
    lm_sp_num_192 n6;

    memset((uint8_t*)&n0, 0, sizeof(n0));
    memset((uint8_t*)&n1, 0, sizeof(n1));
    memset((uint8_t*)&n2, 0, sizeof(n2));
    memset((uint8_t*)&n3, 0, sizeof(n3));
    memset((uint8_t*)&n5, 0, sizeof(n5));
    memset((uint8_t*)&n6, 0, sizeof(n6));

    if (a == b)
    {
        return lm_sp_p192_dbl(r, a);
    }
    if (lm_p192_is_point_at_inf( a))
    {
        memcpy(r,a,sizeof(lm_sp_p192_point));
        return 1;
    }
    if (lm_p192_is_point_at_inf( b))
    {
        memcpy(r,b,sizeof(lm_sp_p192_point));
        return 1;
    }

    if (lm_n_is_one(&b->Z,LM_SP_TYPE_NUM_192))
    {
        if (!lm_n_copy(&n1, &a->X,LM_SP_TYPE_NUM_192))
        {
            goto end;
        }
        if (!lm_n_copy(&n2, &a->Y,LM_SP_TYPE_NUM_192))
        {
            goto end;
        }
    }
    else
    {
        if (!lm_n192_mod_sqr(&n0, &b->Z ))
        {
            goto end;
        }
        if (!lm_n192_mod_mul(&n1, &a->X, &n0))
        {
            goto end;
        }

        if (!lm_n192_mod_mul(&n0, &n0, &b->Z))
        {
            goto end;
        }
        if (!lm_n192_mod_mul(&n2, &a->Y, &n0))
        {
            goto end;
        }
    }

    if (lm_n_is_one(&a->Z,LM_SP_TYPE_NUM_192))
    {
        if (!lm_n_copy(&n3, &b->X,LM_SP_TYPE_NUM_192))
        {
            goto end;
        }
        if (!lm_n_copy(&n4, &b->Y,LM_SP_TYPE_NUM_192))
        {
            goto end;
        }
    }
    else
    {
        if (!lm_n192_mod_sqr(&n0, &a->Z))
        {
            goto end;
        }
        if (!lm_n192_mod_mul(&n3, &b->X, &n0))
        {
            goto end;
        }

        if (!lm_n192_mod_mul(&n0, &n0, &a->Z))
        {
            goto end;
        }
        if (!lm_n192_mod_mul( &n4, &b->Y, &n0))
        {
            goto end;
        }
    }

    if (!lm_n192_mod_sub(&n5, &n1, &n3))
    {
        goto end;
    }
    if (!lm_n192_mod_sub(&n6, &n2, &n4))
    {
        goto end;
    }

    if (lm_n_is_zero(&n5,LM_SP_TYPE_NUM_192))
    {
        if (lm_n_is_zero(&n6,LM_SP_TYPE_NUM_192))
        {
            return lm_sp_p192_dbl( r, a);
            
        }
        else
        {
            lm_n_zero(&r->Z,LM_SP_TYPE_NUM_192);
            return 1;
        }
    }

    if (!lm_n192_mod_add(&n1, &n1, &n3))
    {
        goto end;
    }
    if (!lm_n192_mod_add(&n2,&n2, &n4))
    {
        goto end;
    }

    if (lm_n_is_one(&a->Z,LM_SP_TYPE_NUM_192) && lm_n_is_one(&b->Z,LM_SP_TYPE_NUM_192))
    {
        if (!lm_n_copy(&r->Z, &n5,LM_SP_TYPE_NUM_192))
        {
            goto end;
        }
    }
    else
    {
        if (lm_n_is_one(&a->Z,LM_SP_TYPE_NUM_192))
        { 
            if (!lm_n_copy(&n0, &b->Z,LM_SP_TYPE_NUM_192))
            {
                goto end; 
            }
        }
        else if (lm_n_is_one(&b->Z,LM_SP_TYPE_NUM_192))
        { 
            if (!lm_n_copy(&n0, &a->Z,LM_SP_TYPE_NUM_192))
            {
                goto end;
            }
        }
        else
        { 
            if (!lm_n192_mod_mul( &n0, &a->Z, &b->Z))
            {
                goto end;
            }
        }
        if (!lm_n192_mod_mul( &r->Z, &n0, &n5))
        {
            goto end;
        }
    }

    if (!lm_n192_mod_sqr( &n0, &n6))
    {
        goto end;
    }
    if (!lm_n192_mod_sqr( &n4, &n5))
    {
        goto end;
    }
    if (!lm_n192_mod_mul( &n3, &n1, &n4))
    {
        goto end;
    }
    if (!lm_n192_mod_sub(&r->X, &n0, &n3))
    {
        goto end;
    }

    if (!lm_n192_mod_lshift1_quick(&n0, &r->X))
    {
        goto end;
    }
    if (!lm_n192_mod_sub(&n0, &n3, &n0))
    {
        goto end;
    }

    if (!lm_n192_mod_mul( &n0,&n0, &n6))
    {
        goto end;
    }
    if (!lm_n192_mod_mul( &n5,&n4, &n5))
    {
        goto end;
    }
    if (!lm_n192_mod_mul( &n1, &n2, &n5))
    {
        goto end;
    }
    if (!lm_n192_mod_sub(&n0, &n0, &n1))
    {
        goto end;
    }
    if (n0.Number[0]&0x01)
    {
        lm_sp_num_384 tmp;
        if (!lm_n192_add(&tmp,&n0,(lm_sp_num_192*)&lm_sp_p192_field))
        {
            goto end;
        }
        if (!lm_n192_rshift1(&tmp, &tmp,LM_SP_TYPE_NUM_384))
        {
            goto end;
        }
        if(!lm_n_copy(&r->Y,&tmp,LM_SP_TYPE_NUM_192))
        {
            goto end;
        }
        return 1;
    }

    if (!lm_n192_rshift1(&r->Y, &n0,LM_SP_TYPE_NUM_192))
    {
        goto end;
    }
    return 1;

end:
    return 0;
}

int lm_sp_p192_invert(lm_sp_p192_point *p)
{
    if (lm_p192_is_point_at_inf(p) || lm_n_is_zero(&p->Y,LM_SP_TYPE_NUM_192))
    {
        return 1;
    }
    {
        lm_sp_num_192 tmp;
        lm_n_copy(&tmp,&p->Y,LM_SP_TYPE_NUM_192);
        return (lm_n192_usub(&p->Y, (lm_sp_num_192*)&lm_sp_p192_field, &tmp));
    }
}



void lm_f1(struct byte16* LocRandN, struct byte16* Commitment, uint8_t Number, uint8_t Role, lm_sp_p192_comp_global_data* lm_sp_p192_dhkey_data)
{
    uint32_t ctr;
    uint32_t ctr2;
    uint32_t HMAC_SHA_256_Out[8];

    memset(lm_sp_sha_buffer,0x36,64);
    /* Step-3 EX-OR lm_sp_sha_buffer with ipad bytes                                          */
    for(ctr=0;ctr<16;ctr++)
    {
        lm_sp_sha_buffer[ctr]^= LocRandN->A[ctr];
    }
    lm_convert_u8_to_arr(lm_sp_sha_buffer,lm_sp_sha_buffer,sizeof(struct ltk));
    if (Role ==0)
    {
        lm_get_pub_key_192(lm_sp_sha_buffer+64);
        memcpy((lm_sp_sha_buffer+88),lm_sp_p192_dhkey_data->RemotePublicKey.X.Number,PUB_KEY_192_LEN/2);
    }
    else
    {
        memcpy((lm_sp_sha_buffer+ 64),lm_sp_p192_dhkey_data->RemotePublicKey.X.Number,PUB_KEY_192_LEN/2);
        lm_get_pub_key_192(lm_sp_sha_buffer+88);
    }
    lm_convert_u32_to_u8(lm_sp_sha_buffer+ 64,(uint32_t*)(lm_sp_sha_buffer+ 64),sizeof(struct pub_key_192));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+ 64,lm_sp_sha_buffer+ 64,sizeof(struct pub_key_192));

    lm_convert_u32_to_u8(lm_sp_sha_buffer+ 88,(uint32_t*)(lm_sp_sha_buffer+ 88),sizeof(struct pub_key_192));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+ 88,lm_sp_sha_buffer+ 88,sizeof(struct pub_key_192));
    lm_sp_sha_buffer[112]=Number;
    lm_sp_sha256_calculate(lm_sp_sha_buffer,HMAC_SHA_256_Out,113);

    memset(lm_sp_sha_buffer,0x5c,64);
    /* EX-OR lm_sp_sha_buffer with pad bytes                                                 */
    for(ctr=0;ctr<16;ctr++)
    {
        lm_sp_sha_buffer[ctr]^= LocRandN->A[ctr];
    }
    lm_convert_u8_to_arr(lm_sp_sha_buffer,lm_sp_sha_buffer,sizeof(struct byte16));

    for(ctr=ctr2=0;ctr<8;ctr++,ctr2+=4)
    {
        lm_sp_sha_buffer[64+ctr2+0] = (HMAC_SHA_256_Out[ctr]>>24);
        lm_sp_sha_buffer[64+ctr2+1] = (HMAC_SHA_256_Out[ctr]>>16) & 0xFF;
        lm_sp_sha_buffer[64+ctr2+2] = (HMAC_SHA_256_Out[ctr]>> 8) & 0xFF;
        lm_sp_sha_buffer[64+ctr2+3] = (HMAC_SHA_256_Out[ctr]) & 0xFF;
    }
    lm_sp_sha256_calculate(lm_sp_sha_buffer,HMAC_SHA_256_Out,96);
    for(ctr=0;ctr<4;ctr++)
    {
        Commitment->A[4*ctr+0] = (HMAC_SHA_256_Out[ctr]>>24);
        Commitment->A[4*ctr+1] = (HMAC_SHA_256_Out[ctr]>>16) & 0xFF;
        Commitment->A[4*ctr+2] = (HMAC_SHA_256_Out[ctr]>> 8) & 0xFF;
        Commitment->A[4*ctr+3] = (HMAC_SHA_256_Out[ctr]) & 0xFF;
    }

    lm_convert_u8_to_arr(Commitment->A,Commitment->A,sizeof(struct ltk));
}

void lm_f2(struct byte16* N1, struct byte16* N2,   struct bd_addr*  A,
              struct bd_addr* B, lm_sp_p192_comp_global_data* lm_sp_p192_dhkey_data, struct ltk* LinkKey)
{

    uint32_t HMAC_SHA_256_Out[8];
    int ctr,ctr2;
    uint8_t* DHKey_Ptr;

    DHKey_Ptr = (uint8_t*)(lm_sp_p192_dhkey_data->DH_Key.X.Number);

    memset(lm_sp_sha_buffer,0x36,64);
    /* Step-3 EX-OR lm_sp_sha_buffer with ipad bytes                                          */
    for(ctr=0;ctr<24;ctr++)
    {
        lm_sp_sha_buffer[ctr]^= DHKey_Ptr[ctr];
    }
    lm_convert_u32_to_u8(lm_sp_sha_buffer,(uint32_t*)(lm_sp_sha_buffer),sizeof(struct pub_key_192));
    lm_convert_u8_to_arr(lm_sp_sha_buffer,lm_sp_sha_buffer,sizeof(struct pub_key_192));

    memcpy((lm_sp_sha_buffer + 64),N1    ,16*sizeof(uint8_t));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+64,lm_sp_sha_buffer+64,sizeof(struct ltk));

    memcpy((lm_sp_sha_buffer + 80),N2    ,16*sizeof(uint8_t));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+80,lm_sp_sha_buffer+80,sizeof(struct ltk));

    memcpy((lm_sp_sha_buffer + 96),"btlk", 4*sizeof(uint8_t));

    memcpy((lm_sp_sha_buffer +100),A     , 6*sizeof(uint8_t));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+100,lm_sp_sha_buffer+100,6);
    memcpy((lm_sp_sha_buffer +106),B     , 6*sizeof(uint8_t));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+106,lm_sp_sha_buffer+106,6);

    lm_sp_sha256_calculate(lm_sp_sha_buffer,HMAC_SHA_256_Out,112);

    memset(lm_sp_sha_buffer,0x5c,64);
    /* EX-OR lm_sp_sha_buffer with opad bytes                                                 */
    for(ctr=0;ctr<24;ctr++)
    {
        lm_sp_sha_buffer[ctr]^= DHKey_Ptr[ctr];
    }
    lm_convert_u32_to_u8(lm_sp_sha_buffer,(uint32_t*)(lm_sp_sha_buffer),sizeof(struct pub_key_192));
    lm_convert_u8_to_arr(lm_sp_sha_buffer,lm_sp_sha_buffer,sizeof(struct pub_key_192));

    for(ctr=ctr2=0;ctr<8;ctr++,ctr2+=4)
    {
        lm_sp_sha_buffer[64+ctr2+0] = (HMAC_SHA_256_Out[ctr]>>24);
        lm_sp_sha_buffer[64+ctr2+1] = (HMAC_SHA_256_Out[ctr]>>16) & 0xFF;
        lm_sp_sha_buffer[64+ctr2+2] = (HMAC_SHA_256_Out[ctr]>> 8) & 0xFF;
        lm_sp_sha_buffer[64+ctr2+3] = (HMAC_SHA_256_Out[ctr]) & 0xFF;
    }
    lm_sp_sha256_calculate(lm_sp_sha_buffer,HMAC_SHA_256_Out,96);
    for(ctr=0;ctr<4;ctr++)
    {
            LinkKey->ltk[4*ctr+0] = (HMAC_SHA_256_Out[ctr]>>24);
            LinkKey->ltk[4*ctr+1] = (HMAC_SHA_256_Out[ctr]>>16) & 0xFF;
            LinkKey->ltk[4*ctr+2] = (HMAC_SHA_256_Out[ctr]>> 8) & 0xFF;
            LinkKey->ltk[4*ctr+3] = (HMAC_SHA_256_Out[ctr]) & 0xFF;
    }
    lm_convert_u8_to_arr(LinkKey->ltk,LinkKey->ltk,sizeof(struct ltk));
}

void lm_oob_f1(struct byte16* Nonce,     struct byte16* Commitment, uint8_t Number,
                  uint8_t IsPublicKeyLocal, lm_sp_p192_comp_global_data* lm_sp_p192_dhkey_data)
{
    uint32_t ctr;
    uint32_t ctr2;
    uint32_t HMAC_SHA_256_Out[8];

    memset(lm_sp_sha_buffer,0x36,64);
    /* Step-3 EX-OR lm_sp_sha_buffer with pad bytes                                          */
    for(ctr=0;ctr<16;ctr++)
    {
        lm_sp_sha_buffer[ctr]^= Nonce->A[ctr];
    }
    lm_convert_u8_to_arr(lm_sp_sha_buffer,lm_sp_sha_buffer,sizeof(struct ltk));
    if (IsPublicKeyLocal == 1)
    {
        lm_get_pub_key_192(lm_sp_sha_buffer+64);
        memcpy((lm_sp_sha_buffer+88),(lm_sp_sha_buffer+64),24*sizeof(uint8_t));
    }
    else
    {
        uint32_t* tmp;
        tmp = lm_sp_p192_dhkey_data->RemotePublicKey.X.Number;
        memcpy((lm_sp_sha_buffer+ 64),tmp,24*sizeof(uint8_t));
        memcpy((lm_sp_sha_buffer+ 88),tmp,24*sizeof(uint8_t));
    }
    lm_convert_u32_to_u8(lm_sp_sha_buffer+ 64,(uint32_t*)(lm_sp_sha_buffer+ 64),sizeof(struct pub_key_192));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+ 64,lm_sp_sha_buffer+ 64,sizeof(struct pub_key_192));

    lm_convert_u32_to_u8(lm_sp_sha_buffer+ 88,(uint32_t*)(lm_sp_sha_buffer+ 88),sizeof(struct pub_key_192));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+ 88,lm_sp_sha_buffer+ 88,sizeof(struct pub_key_192));
    lm_sp_sha_buffer[112]=Number;
    lm_sp_sha256_calculate(lm_sp_sha_buffer,HMAC_SHA_256_Out,113);

    memset(lm_sp_sha_buffer,0x5c,64);
    /* EX-OR lm_sp_sha_buffer with pad bytes                                                 */
    for(ctr=0;ctr<16;ctr++)
    {
        lm_sp_sha_buffer[ctr]^= Nonce->A[ctr];
    }

    lm_convert_u8_to_arr(lm_sp_sha_buffer,lm_sp_sha_buffer,sizeof(struct ltk));
    for(ctr=ctr2=0;ctr<8;ctr++,ctr2+=4)
    {
        lm_sp_sha_buffer[64+ctr2+0] = (HMAC_SHA_256_Out[ctr]>>24);
        lm_sp_sha_buffer[64+ctr2+1] = (HMAC_SHA_256_Out[ctr]>>16) & 0xFF;
        lm_sp_sha_buffer[64+ctr2+2] = (HMAC_SHA_256_Out[ctr]>> 8) & 0xFF;
        lm_sp_sha_buffer[64+ctr2+3] = (HMAC_SHA_256_Out[ctr]) & 0xFF;
    }
    lm_sp_sha256_calculate(lm_sp_sha_buffer,HMAC_SHA_256_Out,96);
    for(ctr=0;ctr<4;ctr++)
    {
            Commitment->A[4*ctr+0] = (HMAC_SHA_256_Out[ctr]>>24);
            Commitment->A[4*ctr+1] = (HMAC_SHA_256_Out[ctr]>>16) & 0xFF;
            Commitment->A[4*ctr+2] = (HMAC_SHA_256_Out[ctr]>> 8) & 0xFF;
            Commitment->A[4*ctr+3] = (HMAC_SHA_256_Out[ctr]) & 0xFF;
    }
    lm_convert_u8_to_arr(Commitment->A,Commitment->A,sizeof(struct ltk));
}

void lm_g(struct byte16* Na, struct byte16* Nb, uint8_t Role, lm_sp_p192_comp_global_data* lm_sp_p192_dhkey_data, uint32_t* UserConfirmNum)
{
    uint32_t SHA_256_Hash[8];

    /*Format input Message to SHA_256*/
    if (Role == MASTER_ROLE)
    {
        lm_get_pub_key_192(lm_sp_sha_buffer);
        memcpy((lm_sp_sha_buffer+24), lm_sp_p192_dhkey_data->RemotePublicKey.X.Number, PUB_KEY_192_LEN/2);
    }
    else
    {
        memcpy(lm_sp_sha_buffer, lm_sp_p192_dhkey_data->RemotePublicKey.X.Number, PUB_KEY_192_LEN/2);
        lm_get_pub_key_192(lm_sp_sha_buffer+24);
    }
    lm_convert_u32_to_u8(lm_sp_sha_buffer,(uint32_t*)(lm_sp_sha_buffer),sizeof(struct pub_key_192));
    lm_convert_u8_to_arr(lm_sp_sha_buffer,lm_sp_sha_buffer,sizeof(struct pub_key_192));
    lm_convert_u32_to_u8(lm_sp_sha_buffer+24,(uint32_t*)(lm_sp_sha_buffer+ 24),sizeof(struct pub_key_192));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+ 24,lm_sp_sha_buffer+ 24,sizeof(struct pub_key_192));

    memcpy((lm_sp_sha_buffer+48),Na,sizeof(uint8_t)*16);
    lm_convert_u8_to_arr(lm_sp_sha_buffer+48,lm_sp_sha_buffer+48,sizeof(struct ltk));

    memcpy((lm_sp_sha_buffer+64),Nb,sizeof(uint8_t)*16);
    lm_convert_u8_to_arr(lm_sp_sha_buffer+64,lm_sp_sha_buffer+64,sizeof(struct ltk));

    lm_sp_sha256_calculate(lm_sp_sha_buffer,SHA_256_Hash,80);

    *UserConfirmNum = CO_MOD(SHA_256_Hash[7], 1000000);
}

void lm_f3(struct byte16* N1,          struct byte16* N2, struct randomizer* R,
              struct io_capability IOCAP, struct bd_addr* A, struct bd_addr* B,
              lm_sp_p192_comp_global_data* lm_sp_p192_dhkey_data,   struct byte16* CheckValue)
{

    uint32_t HMAC_SHA_256_Out[8];
    int ctr,ctr2;
    uint8_t* DHKey_Ptr;

    DHKey_Ptr = (uint8_t*)(lm_sp_p192_dhkey_data->DH_Key.X.Number);
    memset(lm_sp_sha_buffer,0x36,64);
    /* Step-3 EX-OR lm_sp_sha_buffer with ipad bytes                                          */
    for(ctr=0;ctr<24;ctr++)
    {
        lm_sp_sha_buffer[ctr]^= DHKey_Ptr[ctr];
    }
    lm_convert_u32_to_u8(lm_sp_sha_buffer,(uint32_t*)(lm_sp_sha_buffer),sizeof(struct pub_key_192));
    lm_convert_u8_to_arr(lm_sp_sha_buffer,lm_sp_sha_buffer,sizeof(struct pub_key_192));

    memcpy((lm_sp_sha_buffer + 64),N1   ,16*sizeof(uint8_t));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+64,lm_sp_sha_buffer+64,sizeof(struct ltk));

    memcpy((lm_sp_sha_buffer + 80),N2   ,16*sizeof(uint8_t));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+80,lm_sp_sha_buffer+80,sizeof(struct ltk));

    memcpy((lm_sp_sha_buffer + 96),R    ,16*sizeof(uint8_t));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+96,lm_sp_sha_buffer+96,sizeof(struct ltk));

    memcpy((lm_sp_sha_buffer +112),&IOCAP,3*sizeof(uint8_t));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+112,lm_sp_sha_buffer+112,3);

    memcpy((lm_sp_sha_buffer +115),A    , 6*sizeof(uint8_t));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+115,lm_sp_sha_buffer+115,6);

    memcpy((lm_sp_sha_buffer +121),B    , 6*sizeof(uint8_t));
    lm_convert_u8_to_arr(lm_sp_sha_buffer+121,lm_sp_sha_buffer+121,6);

    lm_sp_sha256_calculate(lm_sp_sha_buffer,HMAC_SHA_256_Out,127);


    memset(lm_sp_sha_buffer,0x5c,64);
    /* EX-OR lm_sp_sha_buffer with opad bytes                                                 */
    for(ctr=0;ctr<24;ctr++)
    {
        lm_sp_sha_buffer[ctr]^= DHKey_Ptr[ctr];
    }
    lm_convert_u32_to_u8(lm_sp_sha_buffer,(uint32_t*)(lm_sp_sha_buffer),sizeof(struct pub_key_192));
    lm_convert_u8_to_arr(lm_sp_sha_buffer,lm_sp_sha_buffer,sizeof(struct pub_key_192));

    for(ctr=ctr2=0;ctr<8;ctr++,ctr2+=4)
    {
        lm_sp_sha_buffer[64+ctr2+0] = (HMAC_SHA_256_Out[ctr]>>24);
        lm_sp_sha_buffer[64+ctr2+1] = (HMAC_SHA_256_Out[ctr]>>16) & 0xFF;
        lm_sp_sha_buffer[64+ctr2+2] = (HMAC_SHA_256_Out[ctr]>> 8) & 0xFF;
        lm_sp_sha_buffer[64+ctr2+3] = (HMAC_SHA_256_Out[ctr]) & 0xFF;
    }
    lm_sp_sha256_calculate(lm_sp_sha_buffer,HMAC_SHA_256_Out,96);
    for(ctr=0;ctr<4;ctr++)
    {
            CheckValue->A[4*ctr+0] = (HMAC_SHA_256_Out[ctr]>>24);
            CheckValue->A[4*ctr+1] = (HMAC_SHA_256_Out[ctr]>>16) & 0xFF;
            CheckValue->A[4*ctr+2] = (HMAC_SHA_256_Out[ctr]>> 8) & 0xFF;
            CheckValue->A[4*ctr+3] = (HMAC_SHA_256_Out[ctr]) & 0xFF;
    }
    lm_convert_u8_to_arr(CheckValue->A,CheckValue->A,sizeof(struct byte16));
}

void lm_generate_rand_16bytes(struct byte16* number)
{
    uint32_t Result_SHA_256[8];
    uint32_t* ptr = (uint32_t*)(&lm_sp_sha_buffer[4]);

    // Fill buffer with random bytes
    *(ptr++) = co_rand_word();  // 4:7
    *(ptr++) = ld_read_clock(); // 8:11
    *(ptr++) = co_rand_word();  // 12:15
    *(ptr++) = co_rand_word();  // 16:19
    *(ptr++) = co_rand_word();  // 20:23
    *(ptr++) = co_rand_word();  // 24:27
    ld_bd_addr_get((struct bd_addr*)lm_sp_sha_buffer); // 0:5

    /* Calculate the Hash value of it and return                                        */
    lm_sp_sha256_calculate(lm_sp_sha_buffer,Result_SHA_256,7*sizeof(uint32_t));
    memcpy(number,Result_SHA_256,sizeof(struct byte16));
}


uint8_t lm_dhkey_calc_init(lm_sp_p192_comp_global_data* lm_sp_p192_dhkey_data, bool public_key_valid)
{
    lm_sp_p192_point* G;
    lm_sp_num_192 PrivateKey;

    PrivateKey.Neg=0;
    lm_get_priv_key_192((uint8_t*)&PrivateKey.Number[0]);

    if (lm_n_is_zero(&PrivateKey,LM_SP_TYPE_NUM_192))
    {
        return LM_OPER_FAILED;
    }
    if (lm_n_is_zero(&(lm_sp_p192_dhkey_data->RemotePublicKey.X), LM_SP_TYPE_NUM_192))
    {
        return LM_OPER_FAILED;
    }
    if (lm_n_is_zero(&(lm_sp_p192_dhkey_data->RemotePublicKey.Y), LM_SP_TYPE_NUM_192))
    {
        return LM_OPER_FAILED;
    }
    if(!public_key_valid && !lm_p192_is_point_valid(&lm_sp_p192_dhkey_data->RemotePublicKey))
    {
        return LM_OPER_FAILED;
    }
    if(!lm_sp_n192_convert_wnaf(lm_sp_p192_dhkey_data->wnaf, &PrivateKey, &(lm_sp_p192_dhkey_data->wnaf_len)))
    {
        return LM_OPER_FAILED;
    }

    G = lm_sp_p192_dhkey_data->Pre_comp;
    memcpy(G, &(lm_sp_p192_dhkey_data->RemotePublicKey), sizeof(lm_sp_p192_point));
    if(!lm_sp_pre_compute_points(G))
    {
        return LM_OPER_FAILED;
    }
    if(!lm_sp_p192_points_jacobian_to_affine(G))
    {
        return LM_OPER_FAILED;
    }

    /*Initialize the loop counter*/
    lm_sp_p192_dhkey_data->Loop_ctr = lm_sp_p192_dhkey_data->wnaf_len -1;
    lm_sp_p192_dhkey_data->Result_at_infinity  = 1;
    lm_sp_p192_dhkey_data->Result_inverted  = 0;
    return LM_OPER_PENDING;
}

uint8_t lm_dhkey_compare(lm_sp_p192_comp_global_data* lm_sp_p192_dhkey_data)
{
    lm_sp_p192_point* r;
    int k;
    uint8_t r_is_at_infinity;
    uint8_t r_is_inverted;
    uint8_t LoopCtr;

    r = &(lm_sp_p192_dhkey_data->DH_Key);
    k = lm_sp_p192_dhkey_data->Loop_ctr;
    r_is_at_infinity = lm_sp_p192_dhkey_data->Result_at_infinity;
    r_is_inverted =  lm_sp_p192_dhkey_data->Result_inverted;
    LoopCtr = LM_SP_DHKEY_CALC_NUM_BITS_PER_CALL;

    for (;LoopCtr>0;LoopCtr--)
    {
        int digit = (int)lm_sp_p192_dhkey_data->wnaf[k];
        int is_neg;

        if (!r_is_at_infinity)
        {
            if (!lm_sp_p192_dbl(r, r))
            {
                return LM_OPER_FAILED;
            }
        }

        if (digit)
        {
            is_neg = digit < 0;

            if (is_neg)
            {
                digit = -digit;
            }

            if (is_neg != r_is_inverted)
            {
                if (!r_is_at_infinity)
                {
                    if (!lm_sp_p192_invert(r))
                    {
                        return LM_OPER_FAILED;
                    }
                }
                r_is_inverted = !r_is_inverted;
            }

            if (r_is_at_infinity)
            {
                memcpy(r, &(lm_sp_p192_dhkey_data->Pre_comp[digit>>1]), sizeof(lm_sp_p192_point));
                r_is_at_infinity = 0;
            }
            else
            {
                if (!lm_sp_p192_add(r, r, &(lm_sp_p192_dhkey_data->Pre_comp[digit>>1])))
                {
                    return LM_OPER_FAILED;
                }
            }
        }
        k--;
        if (k<0)
        {
            break;
        }
    }
    if (k==-1)
    {
        if (r_is_at_infinity)
        {
            if (!lm_sp_p192_point_to_inf(r))
            {
                return LM_OPER_FAILED;
            }
        }
        else
        {
            if (r_is_inverted)
            {
                if (!lm_sp_p192_invert(r))
                {
                    return LM_OPER_FAILED;
                }
            }
        }
        if(!lm_sp_p192_point_jacobian_to_affine(r))
        {
            return LM_OPER_FAILED;
        }

        return LM_OPER_SUCCESS;
    }
    lm_sp_p192_dhkey_data->Result_at_infinity = r_is_at_infinity;
    lm_sp_p192_dhkey_data->Result_inverted = r_is_inverted;
    lm_sp_p192_dhkey_data->Loop_ctr = k;
    return LM_OPER_PENDING;
}


void F1_256(const u_int8 *U,const u_int8 *V,const u_int8 *X,const u_int8 *Z,u_int8* OutPut)
{
    u_int8 *tempPtr;
	int i;
	// U is 256 bits = 32 Bytes = 6 Words
	// V is 256 bits = 32 Bytes = 6 Words
	// X is 128 bits = 16 Bytes = 4 Words  -- The KEY
	// Z is   8 bits =  1 Byte
	//

	u_int8 Message[65];

#ifdef INV_INPUTS
	u_int8 U_inv[32];
	u_int8 V_inv[32];
	u_int8 X_inv[16];

	for(i=0;i<32;i++)
	{
		U_inv[i] = U[31-i];
		V_inv[i] = V[31-i];
	}

	for(i=0;i<16;i++)
	{
		X_inv[i] = X[15-i];
	}
	memcpy(&Message[0],U_inv,32);
	memcpy(&Message[32],V_inv,32);

	Message[64]= Z[0];

	tempPtr = HMAC(X_inv,128,Message,(65*8));

#else
	memcpy(&Message[0],U,32);
	memcpy(&Message[32],V,32);

	Message[64]= Z[0];

	tempPtr = HMAC(X,128,Message,(65*8));
#endif

#ifdef INV_OUTPUT
	for (i=0;i<16;i++)
		OutPut[i] = tempPtr[15-i];
#else
	for (i=0;i<16;i++)
		OutPut[i] = tempPtr[i];
#endif
}


void G_256(const u_int8 *U,const u_int8 *V,const u_int8 *X,const u_int8 *Y,u_int32* OutPut)
{
	int i;
	// U is 256 bits = 32 Bytes = 6 Words
	// V is 256 bits = 32 Bytes = 6 Words
	// X is 128 bits = 16 Bytes = 4 Words
	// Y is 128 bits = 16 Bytes = 4 Words
	//
	// g(U, V, X, Y) = SHA-256 (U || V || X || Y) / 2e32


	u_int8 Message[96];
	u_int8 HashG[32];

	for (i=0;i<32;i++)
		HashG[i] = 0;

#ifdef INV_INPUTS
	u_int8 U_inv[32];
	u_int8 V_inv[32];
	u_int8 X_inv[16];
	u_int8 Y_inv[16];

	for(i=0;i<32;i++)
	{
		U_inv[i] = U[31-i];
		V_inv[i] = V[31-i];
	}

	for(i=0;i<16;i++)
	{
		X_inv[i] = X[15-i];
		Y_inv[i] = Y[15-i];
	}

	memcpy(&Message[0],U_inv,32);
	memcpy(&Message[32],V_inv,32);
	memcpy(&Message[64],X_inv,16);
	memcpy(&Message[80],Y_inv,16);
#else
	memcpy(&Message[0],U,32);
	memcpy(&Message[32],V,32);
	memcpy(&Message[64],X,16);
	memcpy(&Message[80],Y,16);
#endif
	SHA_256(Message,(96*8),HashG);

	*OutPut = (HashG[28] * 0x01000000) + (HashG[29] * 0x010000) + (HashG[30] * 0x0100) + (HashG[31] * 0x01);
    *OutPut = CO_MOD(*OutPut, 0xF4240);
}


void F2_256(const u_int8 *W,const u_int8 *N1, const u_int8 *N2, const u_int8 *KeyId, const u_int8 *A1, const u_int8 *A2,u_int8* OutPut)
{
	// W is 256 bits = 32 Bytes = 8 Words
	// N1 is 128 bits = 16 Bytes = 4 Words
    // N2 is 128 bits = 16 Bytes = 4 Words
	// keyID is 32 bits = 4 Bytes = 1 Word
	// A1 is 48 bits = 6 Bytes
	// A2 is 48 bits = 6 Bytes
	u_int8 Message[48];
	u_int8 *tempPtr;
	int i;

#ifdef INV_INPUTS
	u_int8 N1_inv[16];
	u_int8 N2_inv[16];
	u_int8 A1_inv[6];
	u_int8 A2_inv[6];
	u_int8 KeyId_inv[4];
	u_int8 W_inv[32];

	for(i=0;i<16;i++)
	{
		N1_inv[i] = N1[15-i];
		N2_inv[i] = N2[15-i];
	}

	for(i=0;i<6;i++)
	{
		A1_inv[i] = A1[5-i];
		A2_inv[i] = A2[5-i];
	}

	for(i=0;i<4;i++)
	{
		KeyId_inv[i] = KeyId[3-i];
	}

	for(i=0;i<32;i++)
	{
		W_inv[i] = W[31-i];
	}

	memcpy(&Message[0],N1_inv,16);
	memcpy(&Message[16],N2_inv,16);
	memcpy(&Message[32],KeyId_inv,4);
	memcpy(&Message[36],A1_inv,6);
	memcpy(&Message[42],A2_inv,6);

	tempPtr = HMAC(W_inv,256,Message,(48*8));
#else
	memcpy(&Message[0],N1,16);
	memcpy(&Message[16],N2,16);
	memcpy(&Message[32],KeyId,4);
	memcpy(&Message[36],A1,6);
	memcpy(&Message[42],A2,6);

	tempPtr = HMAC(W,256,Message,(48*8));
#endif

#ifdef INV_OUTPUT
	for (i=0;i<16;i++)
		OutPut[i] = tempPtr[15-i];
#else
	for (i=0;i<16;i++)
		OutPut[i] = tempPtr[i];
#endif

}

void F3_256(const u_int8 *W,const u_int8 *N1,const u_int8 *N2, const u_int8 *R,const u_int8 *IOcap,const u_int8 *A1,const u_int8 *A2, u_int8* OutPut)
{
	// W is 256 bits = 32 Bytes = 8 Words
	// N1 is 128 bits = 16 Bytes = 4 Words
    // N2 is 128 bits = 16 Bytes = 4 Words
	// R is  128 bits = 16 Bytes = 4 Words
	// IOcap is 24 bits = 4 Bytes = 1 Word
	// A1 is 48 bits = 6 Bytes
	// A2 is 48 bits = 6 Bytes

	u_int8 Message[63];
	u_int8 *tempPtr;
	int i;

#ifdef INV_INPUTS
	u_int8 N1_inv[16];
	u_int8 N2_inv[16];
	u_int8 R_inv[16];
	u_int8 A1_inv[6];
	u_int8 A2_inv[6];
	u_int8 IOcap_inv[3];
	u_int8 W_inv[32];

	for(i=0;i<16;i++)
	{
		N1_inv[i] = N1[15-i];
		N2_inv[i] = N2[15-i];
		R_inv[i] = R[15-i];
	}

	for(i=0;i<6;i++)
	{
		A1_inv[i] = A1[5-i];
		A2_inv[i] = A2[5-i];
	}

	for(i=0;i<3;i++)
	{
		IOcap_inv[i] = IOcap[2-i];
	}

	for(i=0;i<32;i++)
	{
		W_inv[i] = W[31-i];
	}
	memcpy(&Message[0],N1_inv,16);
	memcpy(&Message[16],N2_inv,16);
	memcpy(&Message[32],R_inv,16);
	memcpy(&Message[48],IOcap_inv,3);
	memcpy(&Message[51],A1_inv,6);
	memcpy(&Message[57],A2_inv,6);

    tempPtr = HMAC(W_inv,256,Message,(63*8));
#else
	memcpy(&Message[0],N1,16);
	memcpy(&Message[16],N2,16);
	memcpy(&Message[32],R,16);
	memcpy(&Message[48],IOcap,3);
	memcpy(&Message[51],A1,6);
	memcpy(&Message[57],A2,6);

    tempPtr = HMAC(W,256,Message,(63*8));
#endif

#ifdef INV_OUTPUT
	for (i=0;i<16;i++)
		OutPut[i] = tempPtr[15-i];
#else
	for (i=0;i<16;i++)
		OutPut[i] = tempPtr[i];
#endif
}

u_int8* H3(const u_int8* T,const u_int8* A1,const u_int8* A2,const u_int8* ACO, u_int8* pResult)
{
	// T = 16 Bytes.
	// KeyId = 4 Bytes
	// A1 = 6 Bytes
	// A2 = 6 Bytes
	// ACO = 8 Bytes
	// h3(W, keyID, A1, A2, ACO) = HMAC-SHA-256T(KeyID || A1 || A2 || ACO) / 2^128

	u_int8 KeyID[4] = {0x62, 0x74, 0x61, 0x6b};
	u_int8* pResult256;
	u_int8 i;
	u_int8 Message[24];

#ifdef INV_INPUTS
	u_int8 A1_inv[6];
	u_int8 A2_inv[6];
	u_int8 ACO_inv[8];
	u_int8 T_inv[16];

	for(i=0;i<6;i++)
	{
		A1_inv[i] = A1[5-i];
		A2_inv[i] = A2[5-i];
	}

	for(i=0;i<8;i++)
	{
		ACO_inv[i] = ACO[7-i];
	}

	for(i=0;i<16;i++)
	{
		T_inv[i] = T[15-i];
	}

	memcpy(&Message[0],KeyID,4);
	memcpy(&Message[4],A1_inv,6);
	memcpy(&Message[10],A2_inv,6);
	memcpy(&Message[16],ACO_inv,8);


	pResult256 = HMAC(T_inv,(16*8),Message,(24*8));
#else
	memcpy(&Message[0],KeyID,4);
	memcpy(&Message[4],A1,6);
	memcpy(&Message[10],A2,6);
	memcpy(&Message[16],ACO,8);

	pResult256 = HMAC(T,(16*8),Message,(24*8));
#endif
	for (i=0;i<16;i++)
#ifdef INV_OUTPUT
		pResult[i] = pResult256[15-i];
#else
		pResult[i] = pResult256[i];
#endif

	return pResult;
}


u_int8* H4(const u_int8* T,const u_int8* A1,const u_int8* A2, u_int8* pResult)
{
	// T = 16 Bytes.
	// KeyId = 4 Bytes
	// A1 = 6 Bytes
	// A2 = 6 Bytes
	// h4(W, keyID, A1, A2) = HMAC-SHA-256T(KeyID || A1 || A2) / 2^128

	u_int8 KeyID[4] = {0x62, 0x74, 0x64, 0x6b};

	u_int8* pResult256;
	u_int8 i;
	u_int8 Message[16];

#ifdef INV_INPUTS // invert the Link Key - and Addresses.
	u_int8 A1_inv[6];
	u_int8 A2_inv[6];
	u_int8 T_inv[16];

	{
		for (i=0;i<16;i++)
			T_inv[i] = T[15- i];

		for (i=0;i<6;i++)
		{
			A1_inv[i] = A1[5-i];
			A2_inv[i] = A2[5-i];
		}
	}

	memcpy(&Message[0],KeyID,4);
	memcpy(&Message[4],A1_inv,6);
	memcpy(&Message[10],A2_inv,6);

	pResult256 = HMAC(T_inv,(16*8), Message,(16*8));
#else
	memcpy(&Message[0],KeyID,4);
	memcpy(&Message[4],A1,6);
	memcpy(&Message[10],A2,6);

	pResult256 = HMAC(T,(16*8), Message,(16*8));
#endif

	for (i=0;i<16;i++)
#ifdef INV_OUTPUT
		pResult[i] = pResult256[15-i];
#else
		pResult[i] = pResult256[i];
#endif
	return pResult;
}

/*
 * H5 if used for the SRES and ACO calculation
 *
 * NOTE :- The R1 and R2 are the AU_RANDs of the Master and Slave (AU_RANDs and AU_RANDm)
 *
 * However, as both of the AU_RANDs are transmitted with Least Significant Octet on the Left
 * and the most significant octet on the Right - they have to be inverted for HMAC
 */

u_int8* H5(const u_int8* W,const u_int8* R_1, const u_int8* R_2, u_int8* pResult)
{
	// W = 16 Bytes.
	// R1 = 16 Bytes
	// R2 = 16 Bytes
	// h5(W, R1, R2) = HMAC-SHA-256T( R1 || R2) / 2^128

	u_int8 Message[32];
	u_int8* pResult256;
	u_int8 i;

#ifdef INV_INPUTS // Invert the random numbers

	u_int8 R1_Inv[16];
	u_int8 R2_Inv[16];
	u_int8 W_Inv[16];
	for(i=0;i<16;i++)
	{
		R1_Inv[i] = R_1[15-i];
		R2_Inv[i] = R_2[15-i];
		W_Inv[i] = W[15-i];
	}

	memcpy(&Message[0],R1_Inv,16);
	memcpy(&Message[16],R2_Inv,16);

	pResult256 = HMAC(W_Inv,(16*8),Message,(32*8));
#else
	memcpy(&Message[0],R_1,16);
	memcpy(&Message[16],R_2,16);

	pResult256 = HMAC(W,(16*8),Message,(32*8));
#endif

	for (i=0;i<16;i++)
#ifdef INV_OUTPUT
		pResult[i] = pResult256[15-i];
#else
		pResult[i] = pResult256[i];
#endif

	return pResult;
}


u_int8* HMAC(const u_int8* Key,const int Key_Len,const u_int8 *message,const int message_len)
{
	// HMACk(m) = h((K|opad)||h((K|ipad)||m))
	// where h is a cryptographic hash function, K is a secret key padded to the right with extra zeros to the block size of a
	// the hash function.
	//

	u_int8 opad[SHA_256_BlockSize_In_Bytes]; // Outer Pad
	u_int8 ipad[SHA_256_BlockSize_In_Bytes]; // Inner Pad
	u_int8 concatIpadAndMessage[SHA_256_BlockSize_In_Bytes*3];
	u_int8 concatOpadAndHash1[SHA_256_BlockSize_In_Bytes*3];
	u_int32 concatIpadAndMessageLength;
	u_int32 concatOpadAndHash1_len;
	u_int32 opad_len;
	u_int32 ipad_len;
//	u_int32* OutPut_Hash2=0;
	u_int8 Hash1[32];
	u_int8 Hash2[32];
	u_int32 OutPut_Hash1_Len;

	int i;

	for(i=0;i<SHA_256_BlockSize_In_Bytes;i++)
	{
 		opad[i] = 0x5c;
		ipad[i] = 0x36;
	}

	ipad_len = SHA_256_BlockSize_In_Bytes;
	opad_len = SHA_256_BlockSize_In_Bytes;


	for(i=0;i<(Key_Len/8);i++)
	{
		ipad[i] = ipad[i] ^ Key[i];
		opad[i] = opad[i] ^ Key[i];
	}

	concatIpadAndMessageLength = hashConcat(ipad,(ipad_len*8),message,message_len,concatIpadAndMessage);

	OutPut_Hash1_Len = SHA_256(concatIpadAndMessage,concatIpadAndMessageLength,Hash1);

	concatOpadAndHash1_len = hashConcat(opad,(opad_len*8),Hash1,OutPut_Hash1_Len,concatOpadAndHash1);

    SHA_256(concatOpadAndHash1,concatOpadAndHash1_len,Hash2);

	for (i=0;i<32;i++)
       GenericHashOutput[i] = Hash2[i];

	return GenericHashOutput; // OutPut_Hash2;

}


u_int32 hashConcat(const u_int8* Message1,u_int32 Message1_Len,const u_int8* Message2, u_int32 Message2_Len,u_int8* newConcatBuffer)
{

	u_int32 i;

	for(i=0; i < (Message1_Len/8); i++)
	{
		newConcatBuffer[i] = Message1[i];
	}

	for (i=0; i < (Message2_Len/8);i++)
	{
		newConcatBuffer[i+(Message1_Len/8)] = Message2[i];
	}

	return (Message1_Len + Message2_Len);
}




// First test - lets assume Message < 512 bytes


u_int32 SHA_256(u_int8* Message,u_int32 MessageLengthInBits,u_int8* Hash)
{
	u_int8 M[64];
//	u_int32* M1;
	u_int32 S[8];
	u_int8* pMessage;
	u_int32 W[64];
	u_int32  t0, t1, t;
    u_int32 i;
	u_int32 h0,h1,h2,h3,h4,h5,h6,h7;
	u_int32 NumFullChunks;
	u_int32 RemainingBits;
	u_int8 SeperateChunkForLength;
	u_int32 N;

#define Ch(x,y,z)       (z ^ (x & (y ^ z)))
#define Maj(x,y,z)      (((x | y) & z) | (x & y))
#define S(x, n)         RORc((x),(n))
#define R(x, n)         (((x)&0xFFFFFFFFUL)>>(n))
#define Sigma0(x)       (S(x, 2) ^ S(x, 13) ^ S(x, 22))
#define Sigma1(x)       (S(x, 6) ^ S(x, 11) ^ S(x, 25))
#define Gamma0(x)       (S(x, 7) ^ S(x, 18) ^ R(x, 3))
#define Gamma1(x)       (S(x, 17) ^ S(x, 19) ^ R(x, 10))

#define RND(a,b,c,d,e,f,g,h,i)                         \
     t0 = h + Sigma1(e) + Ch(e, f, g) + lm_sp_sha256k[i] + W[i];   \
     t1 = Sigma0(a) + Maj(a, b, c);                    \
     d += t0;                                          \
     h  = t0 + t1;

//Initialize variables
//(first 32 bits of the fractional parts of the square roots of the first 8 primes 2..19):

	for(i=0;i<64;i++)
	{
		M[i] = 0x00;
		W[i] = 0x00;
	}

	h0 = 0x6a09e667;
	h1 = 0xbb67ae85;
	h2 = 0x3c6ef372;
	h3 = 0xa54ff53a;
	h4 = 0x510e527f;
	h5 = 0x9b05688c;
	h6 = 0x1f83d9ab;
	h7 = 0x5be0cd19;


// append the bit '1' to the message
// append k bits '0', where k is the minimum number >= 0 such that the resulting message
//    length (in bits) is congruent to 448 (mod 512)
// append length of message (before pre-processing), in bits, as 64-bit big-endian integer

	// Set up a pointer so we can access the message as a Byte array
	pMessage = (u_int8*)Message;

	// First Determine how many chunks N are going to be in the message.

	NumFullChunks = MessageLengthInBits/512;
	RemainingBits = MessageLengthInBits - (NumFullChunks*512);

	if (RemainingBits < 448)
	{
		// Need to append 1, Zero Pad and add the length
		NumFullChunks++;
		SeperateChunkForLength = 0;
	}
	else
	{
		// Need to add two chunks. One for the last bit of message and one for the length
		NumFullChunks += 2;
		SeperateChunkForLength = 1;
	}

	/*********************************************************************************
	 * STEP 1 - PreProcessing
	 *
	 * Padding the message. A 1 is added after the last bit of the message and the
	 * remainder of the block is padded with zeros. The length of the message is then
	 * inserted in the last 64 bits of the block.
	 *
	 * Actually we only need to do this for the last chunk of the message
	 *
	 *
	 *********************************************************************************/

	/*********************************************************************************
	 * STEP 2 - PreProcessing
	 *
	 * Break the message into N * 512 bit blocks. ( 16 * 32bit words)
	 *
	 * This may occur before Step 1 in our implementation.
	 *
	 *
	 *********************************************************************************/

	//M1 = (u_int32*)M;

	N= 0;

	/*********************************************************************************/

    RemainingBits = MessageLengthInBits;
	// Start of loop through Chunks

	while(NumFullChunks)
	{
		// Firstly is this the last chunk.
		if (((NumFullChunks == 2) && (SeperateChunkForLength == 1)) ||
			((NumFullChunks == 1) && (SeperateChunkForLength == 0)) )
		{
			// Need to Add 1 and Pad with Zero.
			//
			for(i=0;i<(RemainingBits/8);i++)
			{
				//M[i] = pMessage[i];
				M[i] = pMessage[(N*64)+i];
			}
			M[(RemainingBits/8)] = 0x80;

			for(i=((RemainingBits/8)+1);i<64;i++)
			{
				M[i] = 0x00;
			}
			RemainingBits = 0;


			if((NumFullChunks == 1) && (SeperateChunkForLength == 0))
			{
		M[60] = ((MessageLengthInBits & 0xFF000000) >> 24);
		M[61] = ((MessageLengthInBits & 0xFF0000) >> 16);
		M[62] = ((MessageLengthInBits & 0xFF00) >> 8);
		M[63] =  (MessageLengthInBits & 0xFF);
			}

		}
		else if ((NumFullChunks == 1) && (SeperateChunkForLength == 1))
		{
			// Zero Pad and insert the length field
			for(i=0;i<64;i++)
			{
				M[i] = 0x00;
			}
		M[60] = ((MessageLengthInBits & 0xFF000000) >> 24);
		M[61] = ((MessageLengthInBits & 0xFF0000) >> 16);
		M[62] = ((MessageLengthInBits & 0xFF00) >> 8);
		M[63] =  (MessageLengthInBits & 0xFF);

		}
		else // Normal 512 bit chunk
		{
			for(i=0;i<64;i++)
			{
				M[i] = pMessage[(N*64)+i];
			}
			RemainingBits -= 512;
		}
        N++;
		NumFullChunks--;

		// Now the actual HASH function
		// copy the first 16 words into an array of 64 Words

		for(i=0;i<16;i++)
		{
            W[i] = ((M[i*4] << 24) & 0xFF000000) + ((M[(i*4)+1] << 16) & 0x00FF0000) + ((M[(i*4)+2] << 8) & 0x00FF00) + (M[(i*4)+3] & 0xFF);
		}
		//Extend the sixteen 32-bit words into sixty-four 32-bit words


		for (i = 16; i < 64; i++)
		{
			W[i] = Gamma1(W[i - 2]) + W[i - 7] + Gamma0(W[i - 15]) + W[i - 16];
		}

		// compress

		S[0] = h0;
		S[1] = h1;
		S[2] = h2;
		S[3] = h3;
		S[4] = h4;
		S[5] = h5;
		S[6] = h6;
		S[7] = h7;

		for (i = 0; i < 64; ++i)
		{
			RND(S[0],S[1],S[2],S[3],S[4],S[5],S[6],S[7],i);
			t = S[7];
			S[7] = S[6];
			S[6] = S[5];
			S[5] = S[4];
			S[4] = S[3];
			S[3] = S[2];
			S[2] = S[1];
			S[1] = S[0];
			S[0] = t;
		}

		h0 += S[0];
		h1 += S[1];
		h2 += S[2];
		h3 += S[3];
		h4 += S[4];
		h5 += S[5];
		h6 += S[6];
		h7 += S[7];

	}
	//Start of loop through Chunks

	// Lets assume one block only so return here

	Hash[3] = h0 & 0x000000FF;
	Hash[2] = (h0 & 0x0000FF00) >> 8;
	Hash[1] = (h0 & 0x00FF0000) >> 16;
	Hash[0] = (h0 & 0xFF000000) >> 24;

	Hash[7] = h1 & 0x000000FF;
	Hash[6] = (h1 & 0x0000FF00) >> 8;
	Hash[5] = (h1 & 0x00FF0000) >> 16;
	Hash[4] = (h1 & 0xFF000000) >> 24;

	Hash[11] = h2 & 0x000000FF;
	Hash[10] = (h2 & 0x0000FF00) >> 8;
	Hash[9] = (h2 & 0x00FF0000) >> 16;
	Hash[8] = (h2 & 0xFF000000) >> 24;

	Hash[15] = h3 & 0x000000FF;
	Hash[14] = (h3 & 0x0000FF00) >> 8;
	Hash[13] = (h3 & 0x00FF0000) >> 16;
	Hash[12] = (h3 & 0xFF000000) >> 24;

	Hash[19] = h4 & 0x000000FF;
	Hash[18] = (h4 & 0x0000FF00) >> 8;
	Hash[17] = (h4 & 0x00FF0000) >> 16;
	Hash[16] = (h4 & 0xFF000000) >> 24;

	Hash[23] = h5 & 0x000000FF;
	Hash[22] = (h5 & 0x0000FF00) >> 8;
	Hash[21] = (h5 & 0x00FF0000) >> 16;
	Hash[20] = (h5 & 0xFF000000) >> 24;

	Hash[27] = h6 & 0x000000FF;
	Hash[26] = (h6 & 0x0000FF00) >> 8;
	Hash[25] = (h6 & 0x00FF0000) >> 16;
	Hash[24] = (h6 & 0xFF000000) >> 24;

	Hash[31] = h7 & 0x000000FF;
	Hash[30] = (h7 & 0x0000FF00) >> 8;
	Hash[29] = (h7 & 0x00FF0000) >> 16;
	Hash[28] = (h7 & 0xFF000000) >> 24;

	// Return length in Bits
	return 32*8;
}

///@} LMSPCOMPUTATION
