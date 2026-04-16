#include "md5_crc.h"

#if 0
#define ROTATELEFT(value, bits) (((value) << (bits)) | ((value) >> (32 - (bits))))

/**
 * @desc: convert message and mes_bkp string into integer array and store them in w
 */
static void md5_process_part1(uint32_t *w, unsigned char *message, uint32_t *pos, uint32_t mes_len, const unsigned char *mes_bkp)
{
    uint32_t i; // used in for loop

    for(i = 0; i <= 15; i++)
    {
        int32_t count = 0;
        while(*pos < mes_len && count <= 24)
        {
            w[i] += (((uint32_t)message[*pos]) << count);
            (*pos)++;
            count += 8;
        }
        while(count <= 24)
        {
            w[i] += (((uint32_t)mes_bkp[*pos - mes_len]) << count);
            (*pos)++;
            count += 8;
        }
    }
}

/**
 * @desc: start encryption based on w
 */
static void md5_process_part2(uint32_t abcd[4], uint32_t *w, const uint32_t k[64], const uint32_t s[64])
{
    uint32_t i; // used in for loop

    uint32_t a = abcd[0];
    uint32_t b = abcd[1];
    uint32_t c = abcd[2];
    uint32_t d = abcd[3];
    uint32_t f = 0;
    uint32_t g = 0;

    for(i = 0; i < 64; i++)
    {
        if(i >= 0 && i <= 15)
        {
            f = (b & c) | ((~b) & d);
            g = i;
        }else if(i >= 16 && i <= 31)
        {
            f = (d & b) | ((~d) & c);
            g = (5 * i + 1) % 16;
        }else if(i >= 32 && i <= 47)
        {
            f = b ^ c ^ d;
            g = (3 * i + 5) % 16;
        }else if(i >= 48 && i <= 63)
        {
            f = c ^ (b | (~d));
            g = (7 * i) % 16;
        }
        uint32_t temp = d;
        d = c;
        c = b;
        b = ROTATELEFT((a + f + k[i] + w[g]), s[i]) + b;
        a = temp;
    }

    abcd[0] += a;
    abcd[1] += b;
    abcd[2] += c;
    abcd[3] += d;
}

static const uint32_t k_table[]={
    0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,
    0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,0x698098d8,
    0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,
    0xa679438e,0x49b40821,0xf61e2562,0xc040b340,0x265e5a51,
    0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
    0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,
    0xfcefa3f8,0x676f02d9,0x8d2a4c8a,0xfffa3942,0x8771f681,
    0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,
    0xbebfbc70,0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,
    0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,0xf4292244,
    0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,
    0xffeff47d,0x85845dd1,0x6fa87e4f,0xfe2ce6e0,0xa3014314,
    0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391
};

static const uint32_t s_table[]={
    7,12,17,22,7,12,17,22,7,12,17,22,7,
    12,17,22,5,9,14,20,5,9,14,20,5,9,14,20,5,9,14,20,
    4,11,16,23,4,11,16,23,4,11,16,23,4,11,16,23,6,10,
    15,21,6,10,15,21,6,10,15,21,6,10,15,21
};

int32_t cal_md5(unsigned char *result, unsigned char *data, int length)
{
    if (result == NULL)
    {
        return 1;
    }

    uint32_t w[16];

    uint32_t i; // used in for loop

    uint32_t mes_len = length;
    uint32_t looptimes = (mes_len + 8) / 64 + 1;
    uint32_t abcd[] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476};

    uint32_t pos = 0; // position pointer for message
    uint32_t bkp_len = 64 * looptimes - mes_len; // 经过计算发现不超过72

    unsigned char bkp_mes[80];
    for(int i = 0; i < 80; i++) //初始化
    {
        bkp_mes[i] = 0;
    }

    bkp_mes[0] = (unsigned char)(0x80);
    uint64_t mes_bit_len = ((uint64_t)mes_len) * 8;
    for(i = 0; i < 8; i++)
    {
        bkp_mes[bkp_len-i-1] = (unsigned char)((mes_bit_len & (0x00000000000000FF << (8 * (7 - i)))) >> (8 * (7 - i)));
    }

    for(i = 0; i < looptimes; i++)
    {
        for(int j = 0; j < 16; j++) //初始化
        {
            w[j] = 0x00000000;
        }

        md5_process_part1(w, data, &pos, mes_len, bkp_mes); // compute w

        md5_process_part2(abcd, w, k_table, s_table); // calculate md5 and store the result in abcd
    }

    for(int i = 0; i < 16; i++)
    {
        result[i] = ((unsigned char*)abcd)[i];
    }

    return 0;
}
#endif

/******************** MD5  ***************************/
unsigned char PADDING[]={0x80,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
                         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
                         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
                         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

void MD5Encode(unsigned char *output,unsigned int *input,unsigned int len)
{
    unsigned int i = 0,j = 0;
    while(j < len)
    {
         output[j] = input[i] & 0xFF;  
         output[j+1] = (input[i] >> 8) & 0xFF;
         output[j+2] = (input[i] >> 16) & 0xFF;
         output[j+3] = (input[i] >> 24) & 0xFF;
         i++;
         j+=4;
    }
}

void MD5Decode(unsigned int *output,unsigned char *input,unsigned int len)
{
     unsigned int i = 0,j = 0;
     while(j < len)
     {
           output[i] = (input[j]) |
                       (input[j+1] << 8) |
                       (input[j+2] << 16) |
                       (input[j+3] << 24);
           i++;
           j+=4; 
     }
}

void MD5Transform(unsigned int state[4],unsigned char block[64])
{
     unsigned int a = state[0];
     unsigned int b = state[1];
     unsigned int c = state[2];
     unsigned int d = state[3];
     unsigned int x[64];
     MD5Decode(x,block,64);
     FF(a, b, c, d, x[ 0], 7, 0xd76aa478); /* 1 */
	 FF(d, a, b, c, x[ 1], 12, 0xe8c7b756); /* 2 */
	 FF(c, d, a, b, x[ 2], 17, 0x242070db); /* 3 */
	 FF(b, c, d, a, x[ 3], 22, 0xc1bdceee); /* 4 */
	 FF(a, b, c, d, x[ 4], 7, 0xf57c0faf); /* 5 */
	 FF(d, a, b, c, x[ 5], 12, 0x4787c62a); /* 6 */
	 FF(c, d, a, b, x[ 6], 17, 0xa8304613); /* 7 */
	 FF(b, c, d, a, x[ 7], 22, 0xfd469501); /* 8 */
	 FF(a, b, c, d, x[ 8], 7, 0x698098d8); /* 9 */
	 FF(d, a, b, c, x[ 9], 12, 0x8b44f7af); /* 10 */
	 FF(c, d, a, b, x[10], 17, 0xffff5bb1); /* 11 */
	 FF(b, c, d, a, x[11], 22, 0x895cd7be); /* 12 */
	 FF(a, b, c, d, x[12], 7, 0x6b901122); /* 13 */
	 FF(d, a, b, c, x[13], 12, 0xfd987193); /* 14 */
	 FF(c, d, a, b, x[14], 17, 0xa679438e); /* 15 */
	 FF(b, c, d, a, x[15], 22, 0x49b40821); /* 16 */
	 
	 /* Round 2 */
	 GG(a, b, c, d, x[ 1], 5, 0xf61e2562); /* 17 */
	 GG(d, a, b, c, x[ 6], 9, 0xc040b340); /* 18 */
	 GG(c, d, a, b, x[11], 14, 0x265e5a51); /* 19 */
	 GG(b, c, d, a, x[ 0], 20, 0xe9b6c7aa); /* 20 */
	 GG(a, b, c, d, x[ 5], 5, 0xd62f105d); /* 21 */
	 GG(d, a, b, c, x[10], 9,  0x2441453); /* 22 */
	 GG(c, d, a, b, x[15], 14, 0xd8a1e681); /* 23 */
	 GG(b, c, d, a, x[ 4], 20, 0xe7d3fbc8); /* 24 */
	 GG(a, b, c, d, x[ 9], 5, 0x21e1cde6); /* 25 */
	 GG(d, a, b, c, x[14], 9, 0xc33707d6); /* 26 */
	 GG(c, d, a, b, x[ 3], 14, 0xf4d50d87); /* 27 */
	 GG(b, c, d, a, x[ 8], 20, 0x455a14ed); /* 28 */
	 GG(a, b, c, d, x[13], 5, 0xa9e3e905); /* 29 */
	 GG(d, a, b, c, x[ 2], 9, 0xfcefa3f8); /* 30 */
	 GG(c, d, a, b, x[ 7], 14, 0x676f02d9); /* 31 */
	 GG(b, c, d, a, x[12], 20, 0x8d2a4c8a); /* 32 */
	 
	 /* Round 3 */
	 HH(a, b, c, d, x[ 5], 4, 0xfffa3942); /* 33 */
	 HH(d, a, b, c, x[ 8], 11, 0x8771f681); /* 34 */
	 HH(c, d, a, b, x[11], 16, 0x6d9d6122); /* 35 */
	 HH(b, c, d, a, x[14], 23, 0xfde5380c); /* 36 */
	 HH(a, b, c, d, x[ 1], 4, 0xa4beea44); /* 37 */
	 HH(d, a, b, c, x[ 4], 11, 0x4bdecfa9); /* 38 */
	 HH(c, d, a, b, x[ 7], 16, 0xf6bb4b60); /* 39 */
	 HH(b, c, d, a, x[10], 23, 0xbebfbc70); /* 40 */
	 HH(a, b, c, d, x[13], 4, 0x289b7ec6); /* 41 */
	 HH(d, a, b, c, x[ 0], 11, 0xeaa127fa); /* 42 */
	 HH(c, d, a, b, x[ 3], 16, 0xd4ef3085); /* 43 */
	 HH(b, c, d, a, x[ 6], 23,  0x4881d05); /* 44 */
	 HH(a, b, c, d, x[ 9], 4, 0xd9d4d039); /* 45 */
	 HH(d, a, b, c, x[12], 11, 0xe6db99e5); /* 46 */
	 HH(c, d, a, b, x[15], 16, 0x1fa27cf8); /* 47 */
	 HH(b, c, d, a, x[ 2], 23, 0xc4ac5665); /* 48 */
	 
	 /* Round 4 */
	 II(a, b, c, d, x[ 0], 6, 0xf4292244); /* 49 */
	 II(d, a, b, c, x[ 7], 10, 0x432aff97); /* 50 */
	 II(c, d, a, b, x[14], 15, 0xab9423a7); /* 51 */
	 II(b, c, d, a, x[ 5], 21, 0xfc93a039); /* 52 */
	 II(a, b, c, d, x[12], 6, 0x655b59c3); /* 53 */
	 II(d, a, b, c, x[ 3], 10, 0x8f0ccc92); /* 54 */
	 II(c, d, a, b, x[10], 15, 0xffeff47d); /* 55 */
	 II(b, c, d, a, x[ 1], 21, 0x85845dd1); /* 56 */
	 II(a, b, c, d, x[ 8], 6, 0x6fa87e4f); /* 57 */
	 II(d, a, b, c, x[15], 10, 0xfe2ce6e0); /* 58 */
	 II(c, d, a, b, x[ 6], 15, 0xa3014314); /* 59 */
	 II(b, c, d, a, x[13], 21, 0x4e0811a1); /* 60 */
	 II(a, b, c, d, x[ 4], 6, 0xf7537e82); /* 61 */
	 II(d, a, b, c, x[11], 10, 0xbd3af235); /* 62 */
	 II(c, d, a, b, x[ 2], 15, 0x2ad7d2bb); /* 63 */
	 II(b, c, d, a, x[ 9], 21, 0xeb86d391); /* 64 */
	 state[0] += a;
	 state[1] += b;
	 state[2] += c;
	 state[3] += d;
}

void MD5Init(MD5_CTX *context)
{
     context->count[0] = 0;
     context->count[1] = 0;
     context->state[0] = 0x67452301;
     context->state[1] = 0xEFCDAB89;
     context->state[2] = 0x98BADCFE;
     context->state[3] = 0x10325476;
}
void MD5Update(MD5_CTX *context,unsigned char *input,unsigned int inputlen)
{
    unsigned int i = 0,index = 0,partlen = 0;
    index = (context->count[0] >> 3) & 0x3F;
    partlen = 64 - index;
    context->count[0] += inputlen << 3;
    if(context->count[0] < (inputlen << 3))
       context->count[1]++;
    context->count[1] += inputlen >> 29;
    
    if(inputlen >= partlen)
    {
       memcpy(&context->buffer[index],input,partlen);
       MD5Transform(context->state,context->buffer);
       for(i = partlen;i+64 <= inputlen;i+=64)
           MD5Transform(context->state,&input[i]);
       index = 0;        
    }  
    else
    {
        i = 0;
    }
    memcpy(&context->buffer[index],&input[i],inputlen-i);
}
void MD5Final(MD5_CTX *context,unsigned char digest[16])
{
    unsigned int index = 0,padlen = 0;
    unsigned char bits[8];
    index = (context->count[0] >> 3) & 0x3F;
    padlen = (index < 56)?(56-index):(120-index);
    MD5Encode(bits,context->count,8);
    MD5Update(context,PADDING,padlen);
    MD5Update(context,bits,8);
    MD5Encode(digest,context->state,16);
}

#define LENGTH_MD5_RESULT 16
#define LENGTH_BLOCK 64

/**
*作者：			
*时间：			
*功能：			基于md5实现hmac。
*注意事项：			
*				1. 代码中多次出现64、16，应该定义为宏，便于修改。
*				2. 
*参数：
*		data(in): 需要加密的数据
*		dlen(in): 加密数据的长度
*		key(in) : 密钥
*		klen(in): 密钥长度
*		out(out): 加密之后的串
*/
void hmac_md5(unsigned char* out, unsigned char* data, int dlen, unsigned char* key, int klen)
{
	int i;
	unsigned char tempString16[LENGTH_MD5_RESULT];
	unsigned char OneEnding[LENGTH_BLOCK];
	unsigned char TwoEnding[LENGTH_BLOCK];
	unsigned char ThreeEnding[LENGTH_BLOCK + 20];
	unsigned char FourEnding[LENGTH_MD5_RESULT];	/*如下步骤四生成的结果*/
	unsigned char FiveEnding[LENGTH_BLOCK];    /*步骤五生成的结果*/
	unsigned char SixEnding[LENGTH_BLOCK+ LENGTH_MD5_RESULT];
	
	char ipad;
	char opad;
	MD5_CTX md5;
	
	ipad = 0x36;
	opad = 0x5c;
	
/*(1) 在密钥key后面添加0来创建一个长为B(64字节)的字符串(OneEnding)。如果key的长度klen大于64字节，则先进行md5运算，使其长度klen=16字节。 */
 
	for ( i = 0; i < LENGTH_BLOCK; i++)
	{
			OneEnding[i] = 0;
	}
 
	if ( klen > LENGTH_BLOCK)
	{
		MD5Init(&md5);         		
		MD5Update(&md5,key,klen);
		MD5Final(&md5,tempString16);   
		for (i = 0; i < LENGTH_MD5_RESULT; i++)
			OneEnding[i] = tempString16[i];
	}	
	else
	{
	   for (i = 0; i < klen; i++)
			OneEnding[i] = key[i] ;
	}
	
	
/*(2) 将上一步生成的字符串(OneEnding)与ipad(0x36)做异或运算，形成结果字符串(TwoEnding)。*/
	for ( i = 0; i < LENGTH_BLOCK; i++)
	{
		TwoEnding[i] = OneEnding[i] ^ ipad; 
	}
/*(3) 将数据流data附加到第二步的结果字符串(TwoEnding)的末尾。*/
	for ( i = 0; i < LENGTH_BLOCK; i++ )
	{
		ThreeEnding[i] = TwoEnding[i];
	}
	for ( ; i < dlen + LENGTH_BLOCK; i++)
	{
		ThreeEnding[i] = data[i - LENGTH_BLOCK];
	}
/*(4) 做md5运算于第三步生成的数据流(ThreeEnding)。*/
	MD5Init(&md5);         		
	MD5Update( &md5, ThreeEnding, LENGTH_BLOCK + dlen);
	MD5Final(&md5,FourEnding);
	
/*(5) 将第一步生成的字符串(OneEnding)与opad(0x5c)做异或运算，形成结果字符串(FiveEnding)。*/
	for ( i = 0 ; i < LENGTH_BLOCK; i++ )
	{
			FiveEnding[i] = OneEnding[i] ^ opad;
	}
/*(6) 再将第四步的结果(FourEnding)附加到第五步的结果字符串(FiveEnding)的末尾。*/
	for (i = 0; i < LENGTH_BLOCK; i++)
	{
		SixEnding[i] = FiveEnding[i];
	}
	for ( ; i < (LENGTH_BLOCK + LENGTH_MD5_RESULT); i++)
	{
		SixEnding[i] = FourEnding[i - LENGTH_BLOCK];
	}
/*(7) 做md5运算于第六步生成的数据流(SixEnding)，输出最终结果(out)。*/
	MD5Init(&md5);         		
	MD5Update( &md5, SixEnding, LENGTH_BLOCK + LENGTH_MD5_RESULT);
	MD5Final(&md5,out);	
}

/*******************************************************
* TEA 加密解密算法
*TEA 密钥 16 位示例，可自定义 32 位或 64 位，长度必须为 8 的倍数
*unsigned char TEA_key[16]=
*{
* 0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,
* 0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x10
*};
********************************************************/
#define MX (z>>5^y<<2)+(y>>3^z<<4)^(sum^y)+(k[p&3^e]^z)
#define DELTA 0x9e3779b9 // 算法固定值
#define S_LOOPTIME 6 // 迭代次数最多 6 次

#define  TEA_KEY_SIZE   16

typedef unsigned int uint32; // 若跨平台，uint32 需定义为 4 个字节
// 转换为网络字节序无符号整数
uint32 htoni(uint32 hostint)
{
	union
	{
		uint32 ber32;
		unsigned char mem[4];
	} data;
	data.ber32 = hostint;
	return (data.mem[0] << 24 | data.mem[1] << 16 | data.mem[2] << 8 | data.mem[3]) & 0xffffffff;
}
//byte[]转 int[], 网络字节序(Big Endian)
uint32* toIntArray(unsigned char* bytes, int size)
{
	unsigned char i;
	int n = size >> 2;
	uint32* v = (uint32*)bytes;
	for ( i = 0; i < n; i++)
	{
		v[i] = htoni(v[i]);
	}
	return v;
}

// int[]转 byte[], 网络字节序(Big Endian)
unsigned char* toByteArray(uint32* data, int length)
{
	unsigned char* p = (unsigned char*)data;
	uint32 i, n, v;
	for (i = 0; i < length; i++)
	{
		n = i << 2;
		v = data[i];
		p[n] = (unsigned char) ((v >> 24) & 0xff);
		p[n + 1] = (unsigned char) ((v >> 16) & 0xff);
		p[n + 2] = (unsigned char) ((v >> 8) & 0xff);
		p[n + 3] = (unsigned char) (v & 0xff);
	}
	return p;
}


/**
* TEA 加密函数
* @description: 数据包长度必须为 4 的倍数，最小长度为 8 字节，不足后面补 0
* @param buf 数据包
* @param key 密钥
* @param block_size 数据包长度(单位：字节)
* @return 加密包长度
*/
int btea_encrypt(unsigned char* buf, unsigned char* key, int block_size)
{
// copy key buffer
	unsigned char p, q,i;
	unsigned char n;
	unsigned char keybuf[TEA_KEY_SIZE] = { 0 };
	uint32 *v = NULL;
	uint32 *k = NULL;
	uint32 z = 0;
	uint32 y = 0;
	uint32 sum =0;
	uint32 e =0;
	for (i = 0; i < TEA_KEY_SIZE; i++)
	{
		keybuf[i] = key[i];
	}
	n = block_size >> 2;
	v = toIntArray(buf, block_size);
	k = toIntArray(keybuf, TEA_KEY_SIZE);
	z = v[n - 1];
	y = v[0];
	q = S_LOOPTIME + 52 / n;
	while (q-- > 0)
	{
		sum += DELTA;
		e = sum >> 2 & 3;
		for (p = 0; p < n - 1; p++)
			y = v[p + 1],
			z = v[p] += MX;
			y = v[0];
			z = v[n - 1] += MX;
	}
	toByteArray(v, n);
	return n << 2;
}
/**
* TEA 解密函数
* @description: 数据包长度必须为 4 的倍数，最小长度为 8 字节，不足后面补 0
* @param buf 数据包
* @param key 密钥
* @param block_size 数据包长度(单位：字节)
* @return 解密包长度
*/
int btea_decrpyt(unsigned char* buf, unsigned char* key, int block_size)
{
	// copy key buffer
	unsigned char i = 0;
	unsigned char n = 0;
	unsigned char p, q;
	uint32 *v = NULL;
	uint32 *k = NULL;
	uint32 z = 0;
	uint32 y = 0;
	uint32 sum = 0;
	uint32 e = 0;
	unsigned char keybuf[TEA_KEY_SIZE] = { 0 };
	for ( i = 0; i < TEA_KEY_SIZE; i++)
	{
		keybuf[i] = key[i];
	}
	n = block_size >> 2;
	v = toIntArray(buf, block_size);
	k = toIntArray(keybuf, TEA_KEY_SIZE);
	z = v[n - 1]; 
	y = v[0];
	q = S_LOOPTIME + 52 / n;
	sum = q * DELTA;
	while (sum != 0)
	{
		e = sum >> 2 & 3;
		for (p = n - 1; p > 0; p--)
		z = v[p - 1],
		y = v[p] -= MX;
		z = v[n - 1];
		y = v[0] -= MX;
		sum -= DELTA;
	}
	toByteArray(v, n);
	return n << 2;
}




