// Forward declarations required by ArduinoDroid's .ino prototype generator.
enum PairState : unsigned char;
enum PairErr : unsigned char;
struct RxMsg;

// SHARD OS — single-file ESP32-S3 firmware, rebuilt from the original ZIP.

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ArduinoJson.h>
#include <NimBLEDevice.h>

#include <Preferences.h>
#include <WiFi.h>
#if __has_include(<NimBLECppVersion.h>)
  #include <NimBLECppVersion.h>
#endif
#include <mbedtls/md.h>
#if __has_include(<esp_random.h>)
#include <esp_random.h>
#endif


// ===== EMBEDDED QR ENCODER =====
// Based on QRCode by Richard Moore (MIT, github.com/ricmoo/QRCode), embedded and
// namespaced so it can't clash with the qrcode.h that ESP32 core 3.x/4.x ships.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define SQR_LOCK_VERSION 3
namespace shardqr {
// QR Code Format Encoding
#define SQR_MODE_NUMERIC        0
#define SQR_MODE_ALPHANUMERIC   1
#define SQR_MODE_BYTE           2


// Error Correction Code Levels
#define SQR_ECC_LOW            0
#define SQR_ECC_MEDIUM         1
#define SQR_ECC_QUARTILE       2
#define SQR_ECC_HIGH           3


// If set to non-zero, this library can ONLY produce QR codes at that version
// This saves a lot of dynamic memory, as the codeword tables are skipped
#ifndef SQR_LOCK_VERSION
#define SQR_LOCK_VERSION       0
#endif


typedef struct ShardQR {
    uint8_t version;
    uint8_t size;
    uint8_t ecc;
    uint8_t mode;
    uint8_t mask;
    uint8_t *modules;
} ShardQR;




#pragma mark - Error Correction Lookup tables

#if SQR_LOCK_VERSION == 0

static const uint16_t NUM_ERROR_CORRECTION_CODEWORDS[4][40] = {
    // 1,  2,  3,  4,  5,   6,   7,   8,   9,  10,  11,  12,  13,  14,  15,  16,  17,  18,  19,  20,  21,  22,  23,  24,   25,   26,   27,   28,   29,   30,   31,   32,   33,   34,   35,   36,   37,   38,   39,   40    Error correction level
    { 10, 16, 26, 36, 48,  64,  72,  88, 110, 130, 150, 176, 198, 216, 240, 280, 308, 338, 364, 416, 442, 476, 504, 560,  588,  644,  700,  728,  784,  812,  868,  924,  980, 1036, 1064, 1120, 1204, 1260, 1316, 1372},  // Medium
    {  7, 10, 15, 20, 26,  36,  40,  48,  60,  72,  80,  96, 104, 120, 132, 144, 168, 180, 196, 224, 224, 252, 270, 300,  312,  336,  360,  390,  420,  450,  480,  510,  540,  570,  570,  600,  630,  660,  720,  750},  // Low
    { 17, 28, 44, 64, 88, 112, 130, 156, 192, 224, 264, 308, 352, 384, 432, 480, 532, 588, 650, 700, 750, 816, 900, 960, 1050, 1110, 1200, 1260, 1350, 1440, 1530, 1620, 1710, 1800, 1890, 1980, 2100, 2220, 2310, 2430},  // High
    { 13, 22, 36, 52, 72,  96, 108, 132, 160, 192, 224, 260, 288, 320, 360, 408, 448, 504, 546, 600, 644, 690, 750, 810,  870,  952, 1020, 1050, 1140, 1200, 1290, 1350, 1440, 1530, 1590, 1680, 1770, 1860, 1950, 2040},  // Quartile
};

static const uint8_t NUM_ERROR_CORRECTION_BLOCKS[4][40] = {
    // Version: (note that index 0 is for padding, and is set to an illegal value)
    // 1, 2, 3, 4, 5, 6, 7, 8, 9,10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40    Error correction level
    {  1, 1, 1, 2, 2, 4, 4, 4, 5, 5,  5,  8,  9,  9, 10, 10, 11, 13, 14, 16, 17, 17, 18, 20, 21, 23, 25, 26, 28, 29, 31, 33, 35, 37, 38, 40, 43, 45, 47, 49},  // Medium
    {  1, 1, 1, 1, 1, 2, 2, 2, 2, 4,  4,  4,  4,  4,  6,  6,  6,  6,  7,  8,  8,  9,  9, 10, 12, 12, 12, 13, 14, 15, 16, 17, 18, 19, 19, 20, 21, 22, 24, 25},  // Low
    {  1, 1, 2, 4, 4, 4, 5, 6, 8, 8, 11, 11, 16, 16, 18, 16, 19, 21, 25, 25, 25, 34, 30, 32, 35, 37, 40, 42, 45, 48, 51, 54, 57, 60, 63, 66, 70, 74, 77, 81},  // High
    {  1, 1, 2, 2, 4, 4, 6, 6, 8, 8,  8, 10, 12, 16, 12, 17, 16, 18, 21, 20, 23, 23, 25, 27, 29, 34, 34, 35, 38, 40, 43, 45, 48, 51, 53, 56, 59, 62, 65, 68},  // Quartile
};

static const uint16_t NUM_RAW_DATA_MODULES[40] = {
    //  1,   2,   3,   4,    5,    6,    7,    8,    9,   10,   11,   12,   13,   14,   15,   16,   17,
      208, 359, 567, 807, 1079, 1383, 1568, 1936, 2336, 2768, 3232, 3728, 4256, 4651, 5243, 5867, 6523,
    //   18,   19,   20,   21,    22,    23,    24,    25,   26,    27,     28,    29,    30,    31,
       7211, 7931, 8683, 9252, 10068, 10916, 11796, 12708, 13652, 14628, 15371, 16411, 17483, 18587,
    //    32,    33,    34,    35,    36,    37,    38,    39,    40
       19723, 20891, 22091, 23008, 24272, 25568, 26896, 28256, 29648
};

// @TODO: Put other LOCK_VERSIONS here
#elif SQR_LOCK_VERSION == 3

static const int16_t NUM_ERROR_CORRECTION_CODEWORDS[4] = {
    26, 15, 44, 36
};

static const int8_t NUM_ERROR_CORRECTION_BLOCKS[4] = {
    1, 1, 2, 2
};

static const uint16_t NUM_RAW_DATA_MODULES = 567;

#else

#error Unsupported SQR_LOCK_VERSION (add it...)

#endif


static int max(int a, int b) {
    if (a > b) { return a; }
    return b;
}

/*
static int abs(int value) {
    if (value < 0) { return -value; }
    return value;
}
*/


#pragma mark - Mode testing and conversion

static int8_t getAlphanumeric(char c) {
    
    if (c >= '0' && c <= '9') { return (c - '0'); }
    if (c >= 'A' && c <= 'Z') { return (c - 'A' + 10); }
    
    switch (c) {
        case ' ': return 36;
        case '$': return 37;
        case '%': return 38;
        case '*': return 39;
        case '+': return 40;
        case '-': return 41;
        case '.': return 42;
        case '/': return 43;
        case ':': return 44;
    }
    
    return -1;
}

static bool isAlphanumeric(const char *text, uint16_t length) {
    while (length != 0) {
        if (getAlphanumeric(text[--length]) == -1) { return false; }
    }
    return true;
}


static bool isNumeric(const char *text, uint16_t length) {
    while (length != 0) {
        char c = text[--length];
        if (c < '0' || c > '9') { return false; }
    }
    return true;
}


#pragma mark - Counting

// We store the following tightly packed (less 8) in modeInfo
//               <=9  <=26  <= 40
// NUMERIC      ( 10,   12,    14);
// ALPHANUMERIC (  9,   11,    13);
// BYTE         (  8,   16,    16);
static char getModeBits(uint8_t version, uint8_t mode) {
    // Note: We use 15 instead of 16; since 15 doesn't exist and we cannot store 16 (8 + 8) in 3 bits
    // hex(int("".join(reversed([('00' + bin(x - 8)[2:])[-3:] for x in [10, 9, 8, 12, 11, 15, 14, 13, 15]])), 2))
    unsigned int modeInfo = 0x7bbb80a;
    
#if SQR_LOCK_VERSION == 0 || SQR_LOCK_VERSION > 9
    if (version > 9) { modeInfo >>= 9; }
#endif
    
#if SQR_LOCK_VERSION == 0 || SQR_LOCK_VERSION > 26
    if (version > 26) { modeInfo >>= 9; }
#endif
    
    char result = 8 + ((modeInfo >> (3 * mode)) & 0x07);
    if (result == 15) { result = 16; }
    
    return result;
}


#pragma mark - BitBucket

typedef struct BitBucket {
    uint32_t bitOffsetOrWidth;
    uint16_t capacityBytes;
    uint8_t *data;
} BitBucket;

/*
void bb_dump(BitBucket *bitBuffer) {
    printf("Buffer: ");
    for (uint32_t i = 0; i < bitBuffer->capacityBytes; i++) {
        printf("%02x", bitBuffer->data[i]);
        if ((i % 4) == 3) { printf(" "); }
    }
    printf("\n");
}
*/

static uint16_t bb_getGridSizeBytes(uint8_t size) {
    return (((size * size) + 7) / 8);
}

static uint16_t bb_getBufferSizeBytes(uint32_t bits) {
    return ((bits + 7) / 8);
}

static void bb_initBuffer(BitBucket *bitBuffer, uint8_t *data, int32_t capacityBytes) {
    bitBuffer->bitOffsetOrWidth = 0;
    bitBuffer->capacityBytes = capacityBytes;
    bitBuffer->data = data;
    
    memset(data, 0, bitBuffer->capacityBytes);
}

static void bb_initGrid(BitBucket *bitGrid, uint8_t *data, uint8_t size) {
    bitGrid->bitOffsetOrWidth = size;
    bitGrid->capacityBytes = bb_getGridSizeBytes(size);
    bitGrid->data = data;

    memset(data, 0, bitGrid->capacityBytes);
}

static void bb_appendBits(BitBucket *bitBuffer, uint32_t val, uint8_t length) {
    uint32_t offset = bitBuffer->bitOffsetOrWidth;
    for (int8_t i = length - 1; i >= 0; i--, offset++) {
        bitBuffer->data[offset >> 3] |= ((val >> i) & 1) << (7 - (offset & 7));
    }
    bitBuffer->bitOffsetOrWidth = offset;
}
/*
void bb_setBits(BitBucket *bitBuffer, uint32_t val, int offset, uint8_t length) {
    for (int8_t i = length - 1; i >= 0; i--, offset++) {
        bitBuffer->data[offset >> 3] |= ((val >> i) & 1) << (7 - (offset & 7));
    }
}
*/
static void bb_setBit(BitBucket *bitGrid, uint8_t x, uint8_t y, bool on) {
    uint32_t offset = y * bitGrid->bitOffsetOrWidth + x;
    uint8_t mask = 1 << (7 - (offset & 0x07));
    if (on) {
        bitGrid->data[offset >> 3] |= mask;
    } else {
        bitGrid->data[offset >> 3] &= ~mask;
    }
}

static void bb_invertBit(BitBucket *bitGrid, uint8_t x, uint8_t y, bool invert) {
    uint32_t offset = y * bitGrid->bitOffsetOrWidth + x;
    uint8_t mask = 1 << (7 - (offset & 0x07));
    bool on = ((bitGrid->data[offset >> 3] & (1 << (7 - (offset & 0x07)))) != 0);
    if (on ^ invert) {
        bitGrid->data[offset >> 3] |= mask;
    } else {
        bitGrid->data[offset >> 3] &= ~mask;
    }
}

static bool bb_getBit(BitBucket *bitGrid, uint8_t x, uint8_t y) {
    uint32_t offset = y * bitGrid->bitOffsetOrWidth + x;
    return (bitGrid->data[offset >> 3] & (1 << (7 - (offset & 0x07)))) != 0;
}


#pragma mark - Drawing Patterns

// XORs the data modules in this QR Code with the given mask pattern. Due to XOR's mathematical
// properties, calling applyMask(m) twice with the same value is equivalent to no change at all.
// This means it is possible to apply a mask, undo it, and try another mask. Note that a final
// well-formed QR Code symbol needs exactly one mask applied (not zero, not two, etc.).
static void applyMask(BitBucket *modules, BitBucket *isFunction, uint8_t mask) {
    uint8_t size = modules->bitOffsetOrWidth;
    
    for (uint8_t y = 0; y < size; y++) {
        for (uint8_t x = 0; x < size; x++) {
            if (bb_getBit(isFunction, x, y)) { continue; }
            
            bool invert = 0;
            switch (mask) {
                case 0:  invert = (x + y) % 2 == 0;                    break;
                case 1:  invert = y % 2 == 0;                          break;
                case 2:  invert = x % 3 == 0;                          break;
                case 3:  invert = (x + y) % 3 == 0;                    break;
                case 4:  invert = (x / 3 + y / 2) % 2 == 0;            break;
                case 5:  invert = x * y % 2 + x * y % 3 == 0;          break;
                case 6:  invert = (x * y % 2 + x * y % 3) % 2 == 0;    break;
                case 7:  invert = ((x + y) % 2 + x * y % 3) % 2 == 0;  break;
            }
            bb_invertBit(modules, x, y, invert);
        }
    }
}

static void setFunctionModule(BitBucket *modules, BitBucket *isFunction, uint8_t x, uint8_t y, bool on) {
    bb_setBit(modules, x, y, on);
    bb_setBit(isFunction, x, y, true);
}

// Draws a 9*9 finder pattern including the border separator, with the center module at (x, y).
static void drawFinderPattern(BitBucket *modules, BitBucket *isFunction, uint8_t x, uint8_t y) {
    uint8_t size = modules->bitOffsetOrWidth;

    for (int8_t i = -4; i <= 4; i++) {
        for (int8_t j = -4; j <= 4; j++) {
            uint8_t dist = max(abs(i), abs(j));  // Chebyshev/infinity norm
            int16_t xx = x + j, yy = y + i;
            if (0 <= xx && xx < size && 0 <= yy && yy < size) {
                setFunctionModule(modules, isFunction, xx, yy, dist != 2 && dist != 4);
            }
        }
    }
}

// Draws a 5*5 alignment pattern, with the center module at (x, y).
static void drawAlignmentPattern(BitBucket *modules, BitBucket *isFunction, uint8_t x, uint8_t y) {
    for (int8_t i = -2; i <= 2; i++) {
        for (int8_t j = -2; j <= 2; j++) {
            setFunctionModule(modules, isFunction, x + j, y + i, max(abs(i), abs(j)) != 1);
        }
    }
}

// Draws two copies of the format bits (with its own error correction code)
// based on the given mask and this object's error correction level field.
static void drawFormatBits(BitBucket *modules, BitBucket *isFunction, uint8_t ecc, uint8_t mask) {
    
    uint8_t size = modules->bitOffsetOrWidth;

    // Calculate error correction code and pack bits
    uint32_t data = ecc << 3 | mask;  // errCorrLvl is uint2, mask is uint3
    uint32_t rem = data;
    for (int i = 0; i < 10; i++) {
        rem = (rem << 1) ^ ((rem >> 9) * 0x537);
    }
    
    data = data << 10 | rem;
    data ^= 0x5412;  // uint15
    
    // Draw first copy
    for (uint8_t i = 0; i <= 5; i++) {
        setFunctionModule(modules, isFunction, 8, i, ((data >> i) & 1) != 0);
    }
    
    setFunctionModule(modules, isFunction, 8, 7, ((data >> 6) & 1) != 0);
    setFunctionModule(modules, isFunction, 8, 8, ((data >> 7) & 1) != 0);
    setFunctionModule(modules, isFunction, 7, 8, ((data >> 8) & 1) != 0);
    
    for (int8_t i = 9; i < 15; i++) {
        setFunctionModule(modules, isFunction, 14 - i, 8, ((data >> i) & 1) != 0);
    }
    
    // Draw second copy
    for (int8_t i = 0; i <= 7; i++) {
        setFunctionModule(modules, isFunction, size - 1 - i, 8, ((data >> i) & 1) != 0);
    }
    
    for (int8_t i = 8; i < 15; i++) {
        setFunctionModule(modules, isFunction, 8, size - 15 + i, ((data >> i) & 1) != 0);
    }
    
    setFunctionModule(modules, isFunction, 8, size - 8, true);
}


// Draws two copies of the version bits (with its own error correction code),
// based on this object's version field (which only has an effect for 7 <= version <= 40).
static void drawVersion(BitBucket *modules, BitBucket *isFunction, uint8_t version) {
    
    int8_t size = modules->bitOffsetOrWidth;

#if SQR_LOCK_VERSION != 0 && SQR_LOCK_VERSION < 7
    return;
    
#else
    if (version < 7) { return; }
    
    // Calculate error correction code and pack bits
    uint32_t rem = version;  // version is uint6, in the range [7, 40]
    for (uint8_t i = 0; i < 12; i++) {
        rem = (rem << 1) ^ ((rem >> 11) * 0x1F25);
    }
    
    uint32_t data = version << 12 | rem;  // uint18
    
    // Draw two copies
    for (uint8_t i = 0; i < 18; i++) {
        bool bit = ((data >> i) & 1) != 0;
        uint8_t a = size - 11 + i % 3, b = i / 3;
        setFunctionModule(modules, isFunction, a, b, bit);
        setFunctionModule(modules, isFunction, b, a, bit);
    }
    
#endif
}

static void drawFunctionPatterns(BitBucket *modules, BitBucket *isFunction, uint8_t version, uint8_t ecc) {
    
    uint8_t size = modules->bitOffsetOrWidth;

    // Draw the horizontal and vertical timing patterns
    for (uint8_t i = 0; i < size; i++) {
        setFunctionModule(modules, isFunction, 6, i, i % 2 == 0);
        setFunctionModule(modules, isFunction, i, 6, i % 2 == 0);
    }
    
    // Draw 3 finder patterns (all corners except bottom right; overwrites some timing modules)
    drawFinderPattern(modules, isFunction, 3, 3);
    drawFinderPattern(modules, isFunction, size - 4, 3);
    drawFinderPattern(modules, isFunction, 3, size - 4);
    
#if SQR_LOCK_VERSION == 0 || SQR_LOCK_VERSION > 1

    if (version > 1) {

        // Draw the numerous alignment patterns
        
        uint8_t alignCount = version / 7 + 2;
        uint8_t step;
        if (version != 32) {
            step = (version * 4 + alignCount * 2 + 1) / (2 * alignCount - 2) * 2;  // ceil((size - 13) / (2*numAlign - 2)) * 2
        } else { // C-C-C-Combo breaker!
            step = 26;
        }
        
        uint8_t alignPositionIndex = alignCount - 1;
        uint8_t alignPosition[alignCount];
        
        alignPosition[0] = 6;
        
        uint8_t size = version * 4 + 17;
        for (uint8_t i = 0, pos = size - 7; i < alignCount - 1; i++, pos -= step) {
            alignPosition[alignPositionIndex--] = pos;
        }
        
        for (uint8_t i = 0; i < alignCount; i++) {
            for (uint8_t j = 0; j < alignCount; j++) {
                if ((i == 0 && j == 0) || (i == 0 && j == alignCount - 1) || (i == alignCount - 1 && j == 0)) {
                    continue;  // Skip the three finder corners
                } else {
                    drawAlignmentPattern(modules, isFunction, alignPosition[i], alignPosition[j]);
                }
            }
        }
    }
    
#endif
    
    // Draw configuration data
    drawFormatBits(modules, isFunction, ecc, 0);  // Dummy mask value; overwritten later in the constructor
    drawVersion(modules, isFunction, version);
}


// Draws the given sequence of 8-bit codewords (data and error correction) onto the entire
// data area of this QR Code symbol. Function modules need to be marked off before this is called.
static void drawCodewords(BitBucket *modules, BitBucket *isFunction, BitBucket *codewords) {
    
    uint32_t bitLength = codewords->bitOffsetOrWidth;
    uint8_t *data = codewords->data;
    
    uint8_t size = modules->bitOffsetOrWidth;
    
    // Bit index into the data
    uint32_t i = 0;
    
    // Do the funny zigzag scan
    for (int16_t right = size - 1; right >= 1; right -= 2) {  // Index of right column in each column pair
        if (right == 6) { right = 5; }
        
        for (uint8_t vert = 0; vert < size; vert++) {  // Vertical counter
            for (int j = 0; j < 2; j++) {
                uint8_t x = right - j;  // Actual x coordinate
                bool upwards = ((right & 2) == 0) ^ (x < 6);
                uint8_t y = upwards ? size - 1 - vert : vert;  // Actual y coordinate
                if (!bb_getBit(isFunction, x, y) && i < bitLength) {
                    bb_setBit(modules, x, y, ((data[i >> 3] >> (7 - (i & 7))) & 1) != 0);
                    i++;
                }
                // If there are any remainder bits (0 to 7), they are already
                // set to 0/false/white when the grid of modules was initialized
            }
        }
    }
}



#pragma mark - Penalty Calculation

#define SQR_PENALTY_N1      3
#define SQR_PENALTY_N2      3
#define SQR_PENALTY_N3     40
#define SQR_PENALTY_N4     10

// Calculates and returns the penalty score based on state of this QR Code's current modules.
// This is used by the automatic mask choice algorithm to find the mask pattern that yields the lowest score.
// @TODO: This can be optimized by working with the bytes instead of bits.
static uint32_t getPenaltyScore(BitBucket *modules) {
    uint32_t result = 0;
    
    uint8_t size = modules->bitOffsetOrWidth;
    
    // Adjacent modules in row having same color
    for (uint8_t y = 0; y < size; y++) {
        
        bool colorX = bb_getBit(modules, 0, y);
        for (uint8_t x = 1, runX = 1; x < size; x++) {
            bool cx = bb_getBit(modules, x, y);
            if (cx != colorX) {
                colorX = cx;
                runX = 1;
                
            } else {
                runX++;
                if (runX == 5) {
                    result += SQR_PENALTY_N1;
                } else if (runX > 5) {
                    result++;
                }
            }
        }
    }
    
    // Adjacent modules in column having same color
    for (uint8_t x = 0; x < size; x++) {
        bool colorY = bb_getBit(modules, x, 0);
        for (uint8_t y = 1, runY = 1; y < size; y++) {
            bool cy = bb_getBit(modules, x, y);
            if (cy != colorY) {
                colorY = cy;
                runY = 1;
            } else {
                runY++;
                if (runY == 5) {
                    result += SQR_PENALTY_N1;
                } else if (runY > 5) {
                    result++;
                }
            }
        }
    }
    
    uint16_t black = 0;
    for (uint8_t y = 0; y < size; y++) {
        uint16_t bitsRow = 0, bitsCol = 0;
        for (uint8_t x = 0; x < size; x++) {
            bool color = bb_getBit(modules, x, y);

            // 2*2 blocks of modules having same color
            if (x > 0 && y > 0) {
                bool colorUL = bb_getBit(modules, x - 1, y - 1);
                bool colorUR = bb_getBit(modules, x, y - 1);
                bool colorL = bb_getBit(modules, x - 1, y);
                if (color == colorUL && color == colorUR && color == colorL) {
                    result += SQR_PENALTY_N2;
                }
            }

            // Finder-like pattern in rows and columns
            bitsRow = ((bitsRow << 1) & 0x7FF) | color;
            bitsCol = ((bitsCol << 1) & 0x7FF) | bb_getBit(modules, y, x);

            // Needs 11 bits accumulated
            if (x >= 10) {
                if (bitsRow == 0x05D || bitsRow == 0x5D0) {
                    result += SQR_PENALTY_N3;
                }
                if (bitsCol == 0x05D || bitsCol == 0x5D0) {
                    result += SQR_PENALTY_N3;
                }
            }

            // Balance of black and white modules
            if (color) { black++; }
        }
    }

    // Find smallest k such that (45-5k)% <= dark/total <= (55+5k)%
    uint16_t total = size * size;
    for (uint16_t k = 0; black * 20 < (9 - k) * total || black * 20 > (11 + k) * total; k++) {
        result += SQR_PENALTY_N4;
    }
    
    return result;
}


#pragma mark - Reed-Solomon Generator

static uint8_t rs_multiply(uint8_t x, uint8_t y) {
    // Russian peasant multiplication
    // See: https://en.wikipedia.org/wiki/Ancient_Egyptian_multiplication
    uint16_t z = 0;
    for (int8_t i = 7; i >= 0; i--) {
        z = (z << 1) ^ ((z >> 7) * 0x11D);
        z ^= ((y >> i) & 1) * x;
    }
    return z;
}

static void rs_init(uint8_t degree, uint8_t *coeff) {
    memset(coeff, 0, degree);
    coeff[degree - 1] = 1;
    
    // Compute the product polynomial (x - r^0) * (x - r^1) * (x - r^2) * ... * (x - r^{degree-1}),
    // drop the highest term, and store the rest of the coefficients in order of descending powers.
    // Note that r = 0x02, which is a generator element of this field GF(2^8/0x11D).
    uint16_t root = 1;
    for (uint8_t i = 0; i < degree; i++) {
        // Multiply the current product by (x - r^i)
        for (uint8_t j = 0; j < degree; j++) {
            coeff[j] = rs_multiply(coeff[j], root);
            if (j + 1 < degree) {
                coeff[j] ^= coeff[j + 1];
            }
        }
        root = (root << 1) ^ ((root >> 7) * 0x11D);  // Multiply by 0x02 mod GF(2^8/0x11D)
    }
}

static void rs_getRemainder(uint8_t degree, uint8_t *coeff, uint8_t *data, uint8_t length, uint8_t *result, uint8_t stride) {
    // Compute the remainder by performing polynomial division
    
    //for (uint8_t i = 0; i < degree; i++) { result[] = 0; }
    //memset(result, 0, degree);
    
    for (uint8_t i = 0; i < length; i++) {
        uint8_t factor = data[i] ^ result[0];
        for (uint8_t j = 1; j < degree; j++) {
            result[(j - 1) * stride] = result[j * stride];
        }
        result[(degree - 1) * stride] = 0;
        
        for (uint8_t j = 0; j < degree; j++) {
            result[j * stride] ^= rs_multiply(coeff[j], factor);
        }
    }
}



#pragma mark - QrCode

static int8_t encodeDataCodewords(BitBucket *dataCodewords, const uint8_t *text, uint16_t length, uint8_t version) {
    int8_t mode = SQR_MODE_BYTE;
    
    if (isNumeric((char*)text, length)) {
        mode = SQR_MODE_NUMERIC;
        bb_appendBits(dataCodewords, 1 << SQR_MODE_NUMERIC, 4);
        bb_appendBits(dataCodewords, length, getModeBits(version, SQR_MODE_NUMERIC));

        uint16_t accumData = 0;
        uint8_t accumCount = 0;
        for (uint16_t i = 0; i < length; i++) {
            accumData = accumData * 10 + ((char)(text[i]) - '0');
            accumCount++;
            if (accumCount == 3) {
                bb_appendBits(dataCodewords, accumData, 10);
                accumData = 0;
                accumCount = 0;
            }
        }
        
        // 1 or 2 digits remaining
        if (accumCount > 0) {
            bb_appendBits(dataCodewords, accumData, accumCount * 3 + 1);
        }
        
    } else if (isAlphanumeric((char*)text, length)) {
        mode = SQR_MODE_ALPHANUMERIC;
        bb_appendBits(dataCodewords, 1 << SQR_MODE_ALPHANUMERIC, 4);
        bb_appendBits(dataCodewords, length, getModeBits(version, SQR_MODE_ALPHANUMERIC));

        uint16_t accumData = 0;
        uint8_t accumCount = 0;
        for (uint16_t i = 0; i  < length; i++) {
            accumData = accumData * 45 + getAlphanumeric((char)(text[i]));
            accumCount++;
            if (accumCount == 2) {
                bb_appendBits(dataCodewords, accumData, 11);
                accumData = 0;
                accumCount = 0;
            }
        }
        
        // 1 character remaining
        if (accumCount > 0) {
            bb_appendBits(dataCodewords, accumData, 6);
        }
        
    } else {
        bb_appendBits(dataCodewords, 1 << SQR_MODE_BYTE, 4);
        bb_appendBits(dataCodewords, length, getModeBits(version, SQR_MODE_BYTE));
        for (uint16_t i = 0; i < length; i++) {
            bb_appendBits(dataCodewords, (char)(text[i]), 8);
        }
    }
    
    //bb_setBits(dataCodewords, length, 4, getModeBits(version, mode));
    
    return mode;
}

static void performErrorCorrection(uint8_t version, uint8_t ecc, BitBucket *data) {
    
    // See: http://www.thonky.com/qr-code-tutorial/structure-final-message
    
#if SQR_LOCK_VERSION == 0
    uint8_t numBlocks = NUM_ERROR_CORRECTION_BLOCKS[ecc][version - 1];
    uint16_t totalEcc = NUM_ERROR_CORRECTION_CODEWORDS[ecc][version - 1];
    uint16_t moduleCount = NUM_RAW_DATA_MODULES[version - 1];
#else
    uint8_t numBlocks = NUM_ERROR_CORRECTION_BLOCKS[ecc];
    uint16_t totalEcc = NUM_ERROR_CORRECTION_CODEWORDS[ecc];
    uint16_t moduleCount = NUM_RAW_DATA_MODULES;
#endif
    
    uint8_t blockEccLen = totalEcc / numBlocks;
    uint8_t numShortBlocks = numBlocks - moduleCount / 8 % numBlocks;
    uint8_t shortBlockLen = moduleCount / 8 / numBlocks;
    
    uint8_t shortDataBlockLen = shortBlockLen - blockEccLen;
    
    uint8_t result[data->capacityBytes];
    memset(result, 0, sizeof(result));
    
    uint8_t coeff[blockEccLen];
    rs_init(blockEccLen, coeff);
    
    uint16_t offset = 0;
    uint8_t *dataBytes = data->data;
    
    
    // Interleave all short blocks
    for (uint8_t i = 0; i < shortDataBlockLen; i++) {
        uint16_t index = i;
        uint8_t stride = shortDataBlockLen;
        for (uint8_t blockNum = 0; blockNum < numBlocks; blockNum++) {
            result[offset++] = dataBytes[index];
            
#if SQR_LOCK_VERSION == 0 || SQR_LOCK_VERSION >= 5
            if (blockNum == numShortBlocks) { stride++; }
#endif
            index += stride;
        }
    }
    
    // Version less than 5 only have short blocks
#if SQR_LOCK_VERSION == 0 || SQR_LOCK_VERSION >= 5
    {
        // Interleave long blocks
        uint16_t index = shortDataBlockLen * (numShortBlocks + 1);
        uint8_t stride = shortDataBlockLen;
        for (uint8_t blockNum = 0; blockNum < numBlocks - numShortBlocks; blockNum++) {
            result[offset++] = dataBytes[index];
            
            if (blockNum == 0) { stride++; }
            index += stride;
        }
    }
#endif
    
    // Add all ecc blocks, interleaved
    uint8_t blockSize = shortDataBlockLen;
    for (uint8_t blockNum = 0; blockNum < numBlocks; blockNum++) {
        
#if SQR_LOCK_VERSION == 0 || SQR_LOCK_VERSION >= 5
        if (blockNum == numShortBlocks) { blockSize++; }
#endif
        rs_getRemainder(blockEccLen, coeff, dataBytes, blockSize, &result[offset + blockNum], numBlocks);
        dataBytes += blockSize;
    }
    
    memcpy(data->data, result, data->capacityBytes);
    data->bitOffsetOrWidth = moduleCount;
}

// We store the Format bits tightly packed into a single byte (each of the 4 modes is 2 bits)
// The format bits can be determined by SQR_ECC_FORMAT_BITS >> (2 * ecc)
static const uint8_t SQR_ECC_FORMAT_BITS = (0x02 << 6) | (0x03 << 4) | (0x00 << 2) | (0x01 << 0);


#pragma mark - Public ShardQR functions

uint16_t sqr_getBufferSize(uint8_t version) {
    return bb_getGridSizeBytes(4 * version + 17);
}

// @TODO: Return error if data is too big.
int8_t sqr_initBytes(ShardQR *qrcode, uint8_t *modules, uint8_t version, uint8_t ecc, uint8_t *data, uint16_t length) {
    uint8_t size = version * 4 + 17;
    qrcode->version = version;
    qrcode->size = size;
    qrcode->ecc = ecc;
    qrcode->modules = modules;
    
    uint8_t eccFormatBits = (SQR_ECC_FORMAT_BITS >> (2 * ecc)) & 0x03;
    
#if SQR_LOCK_VERSION == 0
    uint16_t moduleCount = NUM_RAW_DATA_MODULES[version - 1];
    uint16_t dataCapacity = moduleCount / 8 - NUM_ERROR_CORRECTION_CODEWORDS[eccFormatBits][version - 1];
#else
    version = SQR_LOCK_VERSION;
    uint16_t moduleCount = NUM_RAW_DATA_MODULES;
    uint16_t dataCapacity = moduleCount / 8 - NUM_ERROR_CORRECTION_CODEWORDS[eccFormatBits];
#endif
    
    struct BitBucket codewords;
    uint8_t codewordBytes[bb_getBufferSizeBytes(moduleCount)];
    bb_initBuffer(&codewords, codewordBytes, (int32_t)sizeof(codewordBytes));
    
    // Place the data code words into the buffer
    int8_t mode = encodeDataCodewords(&codewords, data, length, version);
    
    if (mode < 0) { return -1; }
    qrcode->mode = mode;
    
    // Add terminator and pad up to a byte if applicable
    uint32_t padding = (dataCapacity * 8) - codewords.bitOffsetOrWidth;
    if (padding > 4) { padding = 4; }
    bb_appendBits(&codewords, 0, padding);
    bb_appendBits(&codewords, 0, (8 - codewords.bitOffsetOrWidth % 8) % 8);

    // Pad with alternate bytes until data capacity is reached
    for (uint8_t padByte = 0xEC; codewords.bitOffsetOrWidth < (dataCapacity * 8); padByte ^= 0xEC ^ 0x11) {
        bb_appendBits(&codewords, padByte, 8);
    }

    BitBucket modulesGrid;
    bb_initGrid(&modulesGrid, modules, size);
    
    BitBucket isFunctionGrid;
    uint8_t isFunctionGridBytes[bb_getGridSizeBytes(size)];
    bb_initGrid(&isFunctionGrid, isFunctionGridBytes, size);
    
    // Draw function patterns, draw all codewords, do masking
    drawFunctionPatterns(&modulesGrid, &isFunctionGrid, version, eccFormatBits);
    performErrorCorrection(version, eccFormatBits, &codewords);
    drawCodewords(&modulesGrid, &isFunctionGrid, &codewords);
    
    // Find the best (lowest penalty) mask
    uint8_t mask = 0;
    int32_t minPenalty = INT32_MAX;
    for (uint8_t i = 0; i < 8; i++) {
        drawFormatBits(&modulesGrid, &isFunctionGrid, eccFormatBits, i);
        applyMask(&modulesGrid, &isFunctionGrid, i);
        int penalty = getPenaltyScore(&modulesGrid);
        if (penalty < minPenalty) {
            mask = i;
            minPenalty = penalty;
        }
        applyMask(&modulesGrid, &isFunctionGrid, i);  // Undoes the mask due to XOR
    }
    
    qrcode->mask = mask;
    
    // Overwrite old format bits
    drawFormatBits(&modulesGrid, &isFunctionGrid, eccFormatBits, mask);
    
    // Apply the final choice of mask
    applyMask(&modulesGrid, &isFunctionGrid, mask);

    return 0;
}

int8_t sqr_initText(ShardQR *qrcode, uint8_t *modules, uint8_t version, uint8_t ecc, const char *data) {
    return sqr_initBytes(qrcode, modules, version, ecc, (uint8_t*)data, strlen(data));
}

bool sqr_getModule(ShardQR *qrcode, uint8_t x, uint8_t y) {
    if (x < 0 || x >= qrcode->size || y < 0 || y >= qrcode->size) {
        return false;
    }

    uint32_t offset = y * qrcode->size + x;
    return (qrcode->modules[offset >> 3] & (1 << (7 - (offset & 0x07)))) != 0;
}

/*
uint8_t sqr_getHexLength(ShardQR *qrcode) {
    return ((qrcode->size * qrcode->size) + 7) / 4;
}

void sqr_getHex(ShardQR *qrcode, char *result) {
    
}
*/

} // namespace shardqr
// ===== END EMBEDDED QR ENCODER =====


// ===== CONFIG =====

// SHARD OS - configurare hardware si sistem (fisier ASCII, fara diacritice)

#define SHARD_FW_VERSION    "0.1.0"
#define SHARD_OS_NAME       "Shard"
#define SHARD_DEFAULT_NAME  "Shard"
#define SHARD_MAX_NAME_LEN  11      // limita data de capacitatea QR v3-L (53 octeti)

// ---- OLED SSD1306 128x64 (I2C) ----
#define SHARD_OLED_W        128
#define SHARD_OLED_H        64
#define SHARD_OLED_ADDR     0x3C
#ifndef SHARD_PIN_SDA
#define SHARD_PIN_SDA       18
#endif
#ifndef SHARD_PIN_SCL
#define SHARD_PIN_SCL       17
#endif
#define SHARD_I2C_FREQ      400000

// ---- Un singur buton fizic: GPIO 7 la GND, INPUT_PULLUP ----
#define SHARD_PIN_BTN       0   // butonul BOOT de pe placa (GPIO0)
#define SHARD_BTN_DEBOUNCE_MS 25
#define SHARD_BTN_LONG_MS     700
#define SHARD_BTN_DOUBLE_MS   350

// ---- LED onboard ----
// DevKitC-1 v1.0: WS2812 pe GPIO48; v1.1: GPIO38. Daca LED-ul tau e simplu
// (nu RGB), seteaza SHARD_LED_IS_RGB=0 (doar aprins/stins).
#ifndef SHARD_LED_PIN
#define SHARD_LED_PIN       48
#endif
#ifndef SHARD_LED_IS_RGB
#define SHARD_LED_IS_RGB    1
#endif

// ---- BLE (UUID-uri proprii SHARD) ----
#define SHARD_UUID_SERVICE  "5d4a0001-7c1e-4b2a-9f3d-534841524400"
#define SHARD_UUID_CMD      "5d4a0002-7c1e-4b2a-9f3d-534841524400"   // telefon -> SHARD (write)
#define SHARD_UUID_EVT      "5d4a0003-7c1e-4b2a-9f3d-534841524400"   // SHARD -> telefon (notify)
#define SHARD_MIN_MTU       100
#define SHARD_UNAUTH_TIMEOUT_MS 60000UL

// ---- Asociere ----
#define SHARD_PAIR_TTL_MS       120000UL
#define SHARD_CONFIRM_TTL_MS    30000UL
#define SHARD_PAIR_MAX_ATTEMPTS 3
#define SHARD_MAX_TRUSTED       4
#define SHARD_QR_VERSION        3
#define SHARD_QR_MAX_BYTES      53

// ---- UI ----
#define SHARD_MAX_NOTIFS    5


// ===== ORIGINAL SHARD LOGO =====
// shardlogo  128 x 64  (RGB565)
const uint16_t shardlogo[] PROGMEM = {
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF,
  0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF,
  0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF,
  0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000,
  0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF,
  0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
  0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF,
  0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000,
  0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF,
  0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000,
  0x0000, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0x0000, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF,
  0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000,
  0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
  0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
  0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000
};
const int shardlogo_width  = 128;
const int shardlogo_height = 64;


// Types/macros required before Arduino IDE auto-generated prototypes.
#define WHITE_ SSD1306_WHITE
#define BLACK_ SSD1306_BLACK
enum Screen : uint8_t { S_AOD, S_EYES, S_MENU, S_NOTIF, S_MEDIA, S_FLASH, S_PAIR, S_SYSINFO, S_SETTINGS, S_FIND };
struct WLine { uint16_t s; uint8_t l; };


// ===== DECLARATIONS: storage.h =====
#include <stddef.h>
#include <stdint.h>

void storageInit();
void storageGetName(char* out, size_t n);
bool storageSetName(const char* name);        // valideaza (ASCII, max 11)
uint8_t storageBrightnessIdx();               // 0..3
void storageSetBrightnessIdx(uint8_t i);
bool storage24h();
void storageSet24h(bool v);

struct LedSaved { bool on; uint8_t r, g, b, br; };
LedSaved storageLoadLed();
void storageSaveLed(const LedSaved& s);

int storageTrustedCount();
bool storageAddTrusted(const uint8_t key[32]);
bool storageFindTrustedByKid(const char* kidHex, uint8_t outKey[32]);
void storageRemoveTrustedByKid(const char* kidHex);
void storageClearTrusted();


// ===== DECLARATIONS: crypto_util.h =====
#include <stddef.h>
#include <stdint.h>
bool hmacSha256(const uint8_t* key, size_t keyLen, const uint8_t* msg, size_t msgLen, uint8_t out[32]);
void sha256(const uint8_t* in, size_t len, uint8_t out[32]);
bool ctEqual(const uint8_t* a, const uint8_t* b, size_t n);           // timp constant
void bytesToHex(const uint8_t* in, size_t n, char* out);              // out: 2n+1 octeti
bool hexToBytes(const char* hex, uint8_t* out, size_t n);             // exact 2n caractere hex
void shardKeyId(const uint8_t key[32], char out[9]);                  // id scurt (8 hex) al cheii


// ===== DECLARATIONS: buttons.h =====
#include <stdint.h>
enum BtnId : uint8_t { BTN_NEXT = 0, BTN_SEL = 1, BTN_BACK = 2 };
struct BtnEvent { BtnId id; bool longPress; };
void buttonsInit();
bool buttonsPoll(BtnEvent& e);   // un eveniment pe apel; false cand nu mai sunt


// ===== DECLARATIONS: platform.h =====
// Strat de portabilitate: firmware (Arduino-ESP32) sau test pe calculator.
#include <stdint.h>
#include <stddef.h>
#ifdef SHARD_HOST_TEST
uint32_t shardMillis();
void shardRandomFill(uint8_t* buf, size_t n);
#else
#include <Arduino.h>
#if __has_include(<esp_random.h>)
#include <esp_random.h>
#endif
static inline uint32_t shardMillis() { return millis(); }
static inline void shardRandomFill(uint8_t* buf, size_t n) { esp_fill_random(buf, n); }
#endif


// ===== DECLARATIONS: ui.h =====
#include <stdint.h>
bool uiInit();                                   // false daca OLED nu raspunde
void uiBootLogo();                               // logo oficial + animatie monocroma
void uiBootStatus(const char* msg, uint8_t pct); // ecran de initializare SHARD OS
void uiBootDone();                               // trecere in AOD

void uiLoop();


// ===== DECLARATIONS: text_util.h =====
#include <stddef.h>
// Converteste UTF-8 in ASCII sigur pentru OLED (diacritice romanesti -> litere simple).
void shardSanitize(const char* in, char* out, size_t outSize);
// Nume BLE: ASCII, doar litere/cifre/spatiu/-/_, max SHARD_MAX_NAME_LEN. false daca ramane gol.
bool shardSanitizeName(const char* in, char* out, size_t outSize);


// ===== DECLARATIONS: led_ctrl.h =====
#include <stdint.h>
void ledInit();
void ledSet(bool on, uint8_t r, uint8_t g, uint8_t b, uint8_t br);   // culoarea utilizatorului (LED Studio)
void ledGetUser(bool* on, uint8_t* r, uint8_t* g, uint8_t* b, uint8_t* br);
void ledPersist();                                                   // salveaza in NVS
void ledOverride(bool active, uint8_t r, uint8_t g, uint8_t b);      // lanterna / gaseste-ma


// ===== DECLARATIONS: state.h =====
#include <stdint.h>
#include <time.h>
struct Notif {
  char app[17];
  char title[30];
  char text[130];
  uint32_t epoch;
};

struct SharedState {
  // ceas (sincronizat de telefon)
  bool timeValid;
  uint32_t epochBase;
  int16_t tzMin;
  uint32_t baseMs;
  // notificari (index 0 = cea mai noua)
  Notif notifs[SHARD_MAX_NOTIFS];
  uint8_t notifCount;
  uint16_t notifSeq;
  uint8_t unread;
  // media
  bool mediaValid;
  char mediaTitle[40];
  char mediaArtist[32];
  bool mediaPlaying;
  uint32_t mediaPos;
  uint32_t mediaDur;
  uint32_t mediaBaseMs;
  // cereri venite din aplicatie (-1 = nimic)
  int8_t flashReq;
  int8_t findReq;
  uint32_t restartAtMs;   // 0 = fara restart programat
  bool authed;
  // ochi robot / ecran de repaus (setate din telefon)
  uint8_t mood;       // 0 normal 1 happy 2 relaxed 3 focus 4 coding 5 viking
  uint8_t aodStyle;   // 0 ceas, 1 ochi
  uint8_t showReq;    // 1 = arata ochii acum
  uint8_t pokeReq;    // 1 = surpriza, 2 = clipit
  uint32_t talkUntil; // gura se misca pana la acest moment
};

extern SharedState gState;
static const char* const MOOD_NAMES[6] = { "normal", "happy", "relaxed", "focus", "coding", "sleepy" };
static int8_t gSyncX = 0, gSyncY = 0;      // fata sincronizata cu telefonul
static bool gSyncBlink = false, gOpenPlayer = false, gWxOk = false;
static uint32_t gSyncAt = 0;
static int gWxTemp = 0;
static char gWxText[12] = "";

uint32_t shardNowEpoch();
bool shardLocalTime(struct tm* out);


// ===== DECLARATIONS: ble_link.h =====
#include <stdint.h>
#include <stddef.h>

struct RxMsg {
  uint16_t len;
  char data[240];
};

bool bleInit(const char* name);
bool bleReady();
bool bleIsConnected();
uint16_t blePeerMtu();
void bleMacString(char out[18]);        // "AA:BB:CC:DD:EE:FF" (adresa publica BLE)
bool bleRxPop(RxMsg& out);
bool bleSend(const char* data, size_t len);
bool bleConsumeConnectEvent();
bool bleConsumeDisconnectEvent();
void bleDisconnect();
void bleDeleteBonds();


// ===== DECLARATIONS: pairing.h =====
#include <stdint.h>
#include <stddef.h>

enum PairState : uint8_t {
  PS_IDLE = 0, PS_WAITING, PS_VERIFYING, PS_CONFIRM, PS_DONE, PS_EXPIRED, PS_CANCELLED, PS_FAILED
};
enum PairErr : uint8_t {
  PE_OK = 0, PE_NO_SESSION, PE_EXPIRED, PE_USED, PE_BAD_PROOF, PE_LOCKED, PE_STATE, PE_DENIED, PE_ARGS
};

// Sesiune de asociere: PIN aleator, QR dinamic, expirare, anulare, o singura folosinta.
bool pairingBegin(const char* mac17, const char* deviceName);   // mac17 = "AA:BB:CC:DD:EE:FF"
void pairingCancel();
void pairingTick();                                             // apel periodic (expirare)
PairState pairingState();
const char* pairingPin();                                       // "" daca sesiunea nu e activa
const char* pairingPayload();                                   // ESP32://MAC|PIN:xxxxxx|NAME:nume
uint32_t pairingRemainingMs();
const char* pairingErrCode(PairErr e);

PairErr pairingOnHello(const uint8_t appNonce[16], uint8_t devNonceOut[16]);
PairErr pairingOnProof(const uint8_t proof[32]);
PairErr pairingConfirm(bool accept, uint8_t keyOut[32], uint8_t devProofOut[32]);
void pairingConnectionLost();

// Formule de autentificare (aceleasi pe telefon si pe SHARD) - vezi docs/PROTOCOL.md
void pairingProofApp(const char* pin6, const uint8_t an[16], const uint8_t dn[16], const char* mac17, uint8_t out[32]);
void pairingProofDev(const char* pin6, const uint8_t an[16], const uint8_t dn[16], const char* mac17, const uint8_t key[32], uint8_t out[32]);
void authProofApp(const uint8_t key[32], const uint8_t an[16], const uint8_t dn[16], uint8_t out[32]);
void authProofDev(const uint8_t key[32], const uint8_t an[16], const uint8_t dn[16], uint8_t out[32]);


// ===== DECLARATIONS: protocol.h =====
#include <stdint.h>
void protocolInit();
void protocolLoop();                       // apel in loop(): proceseaza mesajele BLE
bool protocolAuthed();
void protocolPairingDecision(bool accept); // apelat de UI la confirmarea fizica
void protocolSendMediaCtl(const char* action);   // "toggle" | "next" | "prev"
void protocolSendFound();                  // utilizatorul a oprit "Gaseste dispozitivul"


// UI helper declarations (defaults appear only here).
static void textAt(int x, int y, const char* s, uint8_t size = 1, uint16_t color = WHITE_);
static void textCentered(int y, const char* s, uint8_t size = 1, int dx = 0);



// ===== IMPLEMENTATION: crypto_util.cpp =====
#include <string.h>

#ifdef SHARD_HOST_TEST
bool hmacSha256(const uint8_t* key, size_t keyLen, const uint8_t* msg, size_t msgLen, uint8_t out[32]) {
  mini::hmac_sha256(key, keyLen, msg, msgLen, out);
  return true;
}
void sha256(const uint8_t* in, size_t len, uint8_t out[32]) { mini::sha256(in, len, out); }
#else
void sha256(const uint8_t* in, size_t len, uint8_t out[32]) {
  const mbedtls_md_info_t* info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  if (info) mbedtls_md(info, in, len, out);
}
// HMAC-SHA256 (RFC 2104) built on sha256(): mbedtls_md_hmac() was removed in
// mbedtls 4 (ESP32 Arduino core 4.x), so this works on every core version.
bool hmacSha256(const uint8_t* key, size_t keyLen, const uint8_t* msg, size_t msgLen, uint8_t out[32]) {
  if (!mbedtls_md_info_from_type(MBEDTLS_MD_SHA256)) return false;
  if (msgLen > 256) return false;                 // protocol messages are short
  uint8_t k[64] = {0}, inner[32];
  if (keyLen > 64) sha256(key, keyLen, k); else memcpy(k, key, keyLen);
  uint8_t buf[64 + 256];
  for (int i = 0; i < 64; i++) buf[i] = k[i] ^ 0x36;
  memcpy(buf + 64, msg, msgLen);
  sha256(buf, 64 + msgLen, inner);
  for (int i = 0; i < 64; i++) buf[i] = k[i] ^ 0x5c;
  memcpy(buf + 64, inner, 32);
  sha256(buf, 96, out);
  memset(k, 0, sizeof(k)); memset(buf, 0, sizeof(buf)); memset(inner, 0, sizeof(inner));
  return true;
}
#endif

bool ctEqual(const uint8_t* a, const uint8_t* b, size_t n) {
  volatile uint8_t diff = 0;
  for (size_t i = 0; i < n; i++) diff |= (uint8_t)(a[i] ^ b[i]);
  return diff == 0;
}

void bytesToHex(const uint8_t* in, size_t n, char* out) {
  static const char* H = "0123456789abcdef";
  for (size_t i = 0; i < n; i++) {
    out[2 * i] = H[in[i] >> 4];
    out[2 * i + 1] = H[in[i] & 15];
  }
  out[2 * n] = 0;
}

static int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool hexToBytes(const char* hex, uint8_t* out, size_t n) {
  if (!hex || strlen(hex) != 2 * n) return false;
  for (size_t i = 0; i < n; i++) {
    int h = hexVal(hex[2 * i]), l = hexVal(hex[2 * i + 1]);
    if (h < 0 || l < 0) return false;
    out[i] = (uint8_t)((h << 4) | l);
  }
  return true;
}

void shardKeyId(const uint8_t key[32], char out[9]) {
  uint8_t buf[9 + 32];
  memcpy(buf, "SHARD-KID", 9);
  memcpy(buf + 9, key, 32);
  uint8_t h[32];
  sha256(buf, sizeof(buf), h);
  bytesToHex(h, 4, out);
}



// ===== IMPLEMENTATION: text_util.cpp =====
#include <string.h>
#include <stdint.h>

// Latin-1 0xC0..0xFF -> ASCII (32 majuscule + 32 minuscule)
static const char LATIN1_MAP[] =
    "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTs"
    "aaaaaaaceeeeiiiidnooooo/ouuuuyty";

static uint32_t decodeUtf8(const uint8_t* s, size_t remain, size_t* used) {
  uint8_t c = s[0];
  size_t need;
  uint32_t cp;
  if (c < 0x80) { *used = 1; return c; }
  if ((c & 0xE0) == 0xC0) { need = 2; cp = c & 0x1F; }
  else if ((c & 0xF0) == 0xE0) { need = 3; cp = c & 0x0F; }
  else if ((c & 0xF8) == 0xF0) { need = 4; cp = c & 0x07; }
  else { *used = 1; return 0xFFFD; }
  if (remain < need) { *used = 1; return 0xFFFD; }
  for (size_t i = 1; i < need; i++) {
    if ((s[i] & 0xC0) != 0x80) { *used = 1; return 0xFFFD; }
    cp = (cp << 6) | (s[i] & 0x3F);
  }
  *used = need;
  return cp;
}

// Scrie 0..3 caractere ASCII in out; intoarce cate.
static int mapCodepoint(uint32_t cp, char* out) {
  if (cp == 0x09 || cp == 0x0A || cp == 0x0D || cp == 0xA0) { out[0] = ' '; return 1; }
  if (cp < 0x20 || cp == 0x7F) return 0;
  if (cp < 0x7F) { out[0] = (char)cp; return 1; }
  if (cp >= 0xC0 && cp <= 0xFF) { out[0] = LATIN1_MAP[cp - 0xC0]; return 1; }
  switch (cp) {
    case 0x102: out[0] = 'A'; return 1;  // (romana)
    case 0x103: out[0] = 'a'; return 1;  // (romana)
    case 0x218: case 0x15E: out[0] = 'S'; return 1;  // (romana)
    case 0x219: case 0x15F: out[0] = 's'; return 1;  // (romana)
    case 0x21A: case 0x162: out[0] = 'T'; return 1;  // (romana)
    case 0x21B: case 0x163: out[0] = 't'; return 1;  // (romana)
    case 0x2018: case 0x2019: case 0x201A: out[0] = '\''; return 1;
    case 0x201C: case 0x201D: case 0x201E: out[0] = '"'; return 1;
    case 0x2013: case 0x2014: case 0x2212: out[0] = '-'; return 1;
    case 0x2026: out[0] = '.'; out[1] = '.'; out[2] = '.'; return 3;
    case 0x20AC: out[0] = 'E'; out[1] = 'U'; out[2] = 'R'; return 3;
    default: out[0] = '?'; return 1;
  }
}

void shardSanitize(const char* in, char* out, size_t outSize) {
  if (!out || outSize == 0) return;
  size_t o = 0;
  bool lastQ = false;
  if (in) {
    size_t n = strlen(in);
    size_t i = 0;
    while (i < n && o + 1 < outSize) {
      size_t used = 1;
      uint32_t cp = decodeUtf8((const uint8_t*)in + i, n - i, &used);
      i += used;
      char tmp[3];
      int k = mapCodepoint(cp, tmp);
      if (k == 1 && tmp[0] == '?') {
        if (lastQ) continue;  // un singur '?' pentru emoji/simboluri consecutive
        lastQ = true;
      } else {
        lastQ = false;
      }
      for (int j = 0; j < k && o + 1 < outSize; j++) out[o++] = tmp[j];
    }
  }
  out[o] = 0;
}

bool shardSanitizeName(const char* in, char* out, size_t outSize) {
  if (!out || outSize == 0) return false;
  char tmp[64];
  shardSanitize(in, tmp, sizeof(tmp));
  size_t o = 0;
  for (size_t i = 0; tmp[i] && o < SHARD_MAX_NAME_LEN && o + 1 < outSize; i++) {
    char c = tmp[i];
    bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
              c == '-' || c == '_' || c == ' ';
    if (!ok) continue;
    if (c == ' ' && o == 0) continue;  // fara spatii la inceput
    out[o++] = c;
  }
  while (o > 0 && out[o - 1] == ' ') o--;  // fara spatii la final
  out[o] = 0;
  return o > 0;
}



// ===== IMPLEMENTATION: state.cpp =====
#include <Arduino.h>

SharedState gState = {};

uint32_t shardNowEpoch() {
  return gState.epochBase + (millis() - gState.baseMs) / 1000UL;
}

bool shardLocalTime(struct tm* out) {
  if (!gState.timeValid) return false;
  time_t t = (time_t)shardNowEpoch() + (time_t)gState.tzMin * 60;
  gmtime_r(&t, out);
  return true;
}



// ===== IMPLEMENTATION: storage.cpp =====
#include <Preferences.h>
#include <string.h>

static Preferences prefs;

void storageInit() { prefs.begin("shard", false); }
uint8_t storageGetMood() { uint8_t v = prefs.getUChar("mood", 0); return v > 5 ? 0 : v; }
void storageSetMood(uint8_t v) { if (v != prefs.getUChar("mood", 0)) prefs.putUChar("mood", v); }
uint8_t storageGetAodStyle() { return prefs.getUChar("aods", 0) ? 1 : 0; }
void storageSetAodStyle(uint8_t v) { if (v != prefs.getUChar("aods", 0)) prefs.putUChar("aods", v); }

void storageGetName(char* out, size_t n) {
  String s = prefs.getString("name", SHARD_DEFAULT_NAME);
  strlcpy(out, s.c_str(), n);
  if (!out[0] || strcmp(out, "SHARD") == 0) strlcpy(out, SHARD_DEFAULT_NAME, n);
}

bool storageSetName(const char* name) {
  char clean[SHARD_MAX_NAME_LEN + 1];
  if (!shardSanitizeName(name, clean, sizeof(clean))) return false;
  prefs.putString("name", clean);
  return true;
}

uint8_t storageBrightnessIdx() {
  uint8_t i = prefs.getUChar("bri", 2);
  return i > 3 ? 2 : i;
}
void storageSetBrightnessIdx(uint8_t i) { prefs.putUChar("bri", i > 3 ? 2 : i); }
bool storage24h() { return prefs.getBool("h24", true); }
void storageSet24h(bool v) { prefs.putBool("h24", v); }

LedSaved storageLoadLed() {
  LedSaved s;
  s.on = prefs.getBool("lon", false);
  s.r = prefs.getUChar("lr", 255);
  s.g = prefs.getUChar("lg", 255);
  s.b = prefs.getUChar("lb", 255);
  s.br = prefs.getUChar("lbr", 128);
  return s;
}
void storageSaveLed(const LedSaved& s) {
  prefs.putBool("lon", s.on);
  prefs.putUChar("lr", s.r);
  prefs.putUChar("lg", s.g);
  prefs.putUChar("lb", s.b);
  prefs.putUChar("lbr", s.br);
}

// ---- dispozitive de incredere: chei de 32 octeti in sloturi k0..k3 ----
static void slotName(int i, char* out) { out[0] = 'k'; out[1] = (char)('0' + i); out[2] = 0; }

int storageTrustedCount() {
  int c = 0;
  char k[3];
  for (int i = 0; i < SHARD_MAX_TRUSTED; i++) {
    slotName(i, k);
    if (prefs.isKey(k)) c++;
  }
  return c;
}

bool storageAddTrusted(const uint8_t key[32]) {
  uint8_t next = prefs.getUChar("kn", 0) % SHARD_MAX_TRUSTED;
  // prefera un slot liber
  char k[3];
  for (int i = 0; i < SHARD_MAX_TRUSTED; i++) {
    slotName(i, k);
    if (!prefs.isKey(k)) { next = (uint8_t)i; break; }
  }
  slotName(next, k);
  if (prefs.putBytes(k, key, 32) != 32) return false;
  prefs.putUChar("kn", (uint8_t)((next + 1) % SHARD_MAX_TRUSTED));
  return true;
}

bool storageFindTrustedByKid(const char* kidHex, uint8_t outKey[32]) {
  if (!kidHex) return false;
  char k[3];
  uint8_t key[32];
  char kid[9];
  for (int i = 0; i < SHARD_MAX_TRUSTED; i++) {
    slotName(i, k);
    if (!prefs.isKey(k)) continue;
    if (prefs.getBytes(k, key, 32) != 32) continue;
    shardKeyId(key, kid);
    if (strcmp(kid, kidHex) == 0) {
      memcpy(outKey, key, 32);
      memset(key, 0, sizeof(key));
      return true;
    }
  }
  memset(key, 0, sizeof(key));
  return false;
}

void storageRemoveTrustedByKid(const char* kidHex) {
  if (!kidHex) return;
  char k[3];
  uint8_t key[32];
  char kid[9];
  for (int i = 0; i < SHARD_MAX_TRUSTED; i++) {
    slotName(i, k);
    if (!prefs.isKey(k)) continue;
    if (prefs.getBytes(k, key, 32) != 32) continue;
    shardKeyId(key, kid);
    if (strcmp(kid, kidHex) == 0) prefs.remove(k);
  }
  memset(key, 0, sizeof(key));
}

void storageClearTrusted() {
  char k[3];
  for (int i = 0; i < SHARD_MAX_TRUSTED; i++) {
    slotName(i, k);
    prefs.remove(k);
  }
  prefs.remove("kn");
}



// ===== IMPLEMENTATION: buttons.cpp =====
#include <Arduino.h>

// Single-button input: short press = NEXT, long press = SELECT,
// double short press = BACK.
static const uint8_t SHARD_BUTTON_PIN = SHARD_PIN_BTN;
static BtnEvent btnQueue[6];
static uint8_t btnQHead = 0, btnQTail = 0;
static bool btnStablePressed = false;
static bool btnLastRawPressed = false;
static bool btnLongFired = false;
static uint32_t btnLastChange = 0;
static uint32_t btnPressedAt = 0;
static bool btnClickPending = false;
static uint32_t btnClickAt = 0;

static void buttonPush(BtnId id, bool longPress) {
  uint8_t next = (uint8_t)((btnQTail + 1) % 6);
  if (next == btnQHead) return;
  btnQueue[btnQTail].id = id;
  btnQueue[btnQTail].longPress = longPress;
  btnQTail = next;
}

void buttonsInit() {
  pinMode(SHARD_BUTTON_PIN, INPUT_PULLUP);
  btnStablePressed = false;
  btnLastRawPressed = false;
  btnLongFired = false;
  btnLastChange = millis();
  btnPressedAt = 0;
  btnClickPending = false;
  btnQHead = btnQTail = 0;
}

static void buttonsScan() {
  uint32_t now = millis();
  bool rawPressed = (digitalRead(SHARD_BUTTON_PIN) == LOW);

  if (rawPressed != btnLastRawPressed) {
    btnLastRawPressed = rawPressed;
    btnLastChange = now;
  }

  if ((uint32_t)(now - btnLastChange) >= SHARD_BTN_DEBOUNCE_MS &&
      rawPressed != btnStablePressed) {
    btnStablePressed = rawPressed;
    if (btnStablePressed) {
      btnPressedAt = now;
      btnLongFired = false;
    } else if (!btnLongFired) {
      if (btnClickPending && (uint32_t)(now - btnClickAt) <= SHARD_BTN_DOUBLE_MS) {
        btnClickPending = false;
        buttonPush(BTN_BACK, false);
      } else {
        btnClickPending = true;
        btnClickAt = now;
      }
    }
  }

  if (btnStablePressed && !btnLongFired &&
      (uint32_t)(now - btnPressedAt) >= SHARD_BTN_LONG_MS) {
    btnLongFired = true;
    btnClickPending = false;
    buttonPush(BTN_SEL, true);
  }

  if (btnClickPending && !btnStablePressed &&
      (uint32_t)(now - btnClickAt) > SHARD_BTN_DOUBLE_MS) {
    btnClickPending = false;
    buttonPush(BTN_NEXT, false);
  }
}

bool buttonsPoll(BtnEvent& e) {
  buttonsScan();
  if (btnQHead == btnQTail) return false;
  e = btnQueue[btnQHead];
  btnQHead = (uint8_t)((btnQHead + 1) % 6);
  return true;
}

// ===== IMPLEMENTATION: pairing.cpp =====
#include <string.h>
#include <stdio.h>

static struct {
  PairState st;
  char pin[7];
  char mac[18];
  char name[SHARD_MAX_NAME_LEN + 1];
  char payload[80];
  uint32_t deadline;
  uint32_t confirmDeadline;
  uint8_t attempts;
  uint8_t appNonce[16];
  uint8_t devNonce[16];
} S;

static void wipeSecrets() {
  memset(S.pin, 0, sizeof(S.pin));
  memset(S.payload, 0, sizeof(S.payload));
  memset(S.appNonce, 0, sizeof(S.appNonce));
  memset(S.devNonce, 0, sizeof(S.devNonce));
}

static uint32_t randomPin6() {
  // esantionare cu respingere -> distributie uniforma 000000..999999
  for (;;) {
    uint32_t r;
    shardRandomFill((uint8_t*)&r, sizeof(r));
    if (r < 4294000000UL) return r % 1000000UL;
  }
}

bool pairingBegin(const char* mac17, const char* deviceName) {
  if (!mac17 || strlen(mac17) != 17 || !deviceName || !*deviceName) return false;
  if (strlen(deviceName) > SHARD_MAX_NAME_LEN) return false;
  memset(&S, 0, sizeof(S));
  snprintf(S.pin, sizeof(S.pin), "%06lu", (unsigned long)(randomPin6() % 1000000UL));
  strncpy(S.mac, mac17, sizeof(S.mac) - 1);
  strncpy(S.name, deviceName, sizeof(S.name) - 1);
  int n = snprintf(S.payload, sizeof(S.payload), "ESP32://%s|PIN:%s|NAME:%s", S.mac, S.pin, S.name);
  if (n <= 0 || n > SHARD_QR_MAX_BYTES) {
    memset(&S, 0, sizeof(S));
    return false;
  }
  S.deadline = shardMillis() + SHARD_PAIR_TTL_MS;
  S.st = PS_WAITING;
  return true;
}

void pairingCancel() {
  if (S.st == PS_WAITING || S.st == PS_VERIFYING || S.st == PS_CONFIRM) {
    S.st = PS_CANCELLED;
    wipeSecrets();
  }
}

void pairingTick() {
  uint32_t now = shardMillis();
  if (S.st == PS_WAITING || S.st == PS_VERIFYING) {
    if ((int32_t)(now - S.deadline) >= 0) { S.st = PS_EXPIRED; wipeSecrets(); }
  } else if (S.st == PS_CONFIRM) {
    if ((int32_t)(now - S.confirmDeadline) >= 0) { S.st = PS_EXPIRED; wipeSecrets(); }
  }
}

PairState pairingState() { return S.st; }
const char* pairingPin() { return S.pin; }
const char* pairingPayload() { return S.payload; }

uint32_t pairingRemainingMs() {
  uint32_t now = shardMillis();
  uint32_t dl;
  if (S.st == PS_WAITING || S.st == PS_VERIFYING) dl = S.deadline;
  else if (S.st == PS_CONFIRM) dl = S.confirmDeadline;
  else return 0;
  int32_t d = (int32_t)(dl - now);
  return d > 0 ? (uint32_t)d : 0;
}

const char* pairingErrCode(PairErr e) {
  switch (e) {
    case PE_OK: return "ok";
    case PE_NO_SESSION: return "no_session";
    case PE_EXPIRED: return "expired";
    case PE_USED: return "used";
    case PE_BAD_PROOF: return "bad_proof";
    case PE_LOCKED: return "locked";
    case PE_STATE: return "state";
    case PE_DENIED: return "denied";
    default: return "args";
  }
}

static PairErr inactiveErr() {
  switch (S.st) {
    case PS_EXPIRED: return PE_EXPIRED;
    case PS_DONE: return PE_USED;
    case PS_FAILED: return PE_LOCKED;
    default: return PE_NO_SESSION;
  }
}

PairErr pairingOnHello(const uint8_t appNonce[16], uint8_t devNonceOut[16]) {
  pairingTick();
  if (S.st == PS_CONFIRM) return PE_STATE;
  if (S.st != PS_WAITING && S.st != PS_VERIFYING) return inactiveErr();
  memcpy(S.appNonce, appNonce, 16);
  shardRandomFill(S.devNonce, 16);
  memcpy(devNonceOut, S.devNonce, 16);
  S.st = PS_VERIFYING;
  return PE_OK;
}

PairErr pairingOnProof(const uint8_t proof[32]) {
  pairingTick();
  if (S.st != PS_VERIFYING) return (S.st == PS_WAITING || S.st == PS_CONFIRM) ? PE_STATE : inactiveErr();
  uint8_t expect[32];
  pairingProofApp(S.pin, S.appNonce, S.devNonce, S.mac, expect);
  if (!ctEqual(expect, proof, 32)) {
    S.attempts++;
    if (S.attempts >= SHARD_PAIR_MAX_ATTEMPTS) {
      S.st = PS_FAILED;
      wipeSecrets();
      return PE_LOCKED;
    }
    S.st = PS_WAITING;
    return PE_BAD_PROOF;
  }
  S.st = PS_CONFIRM;
  S.confirmDeadline = shardMillis() + SHARD_CONFIRM_TTL_MS;
  return PE_OK;
}

PairErr pairingConfirm(bool accept, uint8_t keyOut[32], uint8_t devProofOut[32]) {
  pairingTick();
  if (S.st != PS_CONFIRM) return PE_STATE;
  if (!accept) {
    S.st = PS_CANCELLED;
    wipeSecrets();
    return PE_DENIED;
  }
  shardRandomFill(keyOut, 32);
  pairingProofDev(S.pin, S.appNonce, S.devNonce, S.mac, keyOut, devProofOut);
  S.st = PS_DONE;  // sesiune consumata (o singura folosinta)
  wipeSecrets();
  return PE_OK;
}

void pairingConnectionLost() {
  if (S.st == PS_VERIFYING) {
    S.attempts++;
    if (S.attempts >= SHARD_PAIR_MAX_ATTEMPTS) { S.st = PS_FAILED; wipeSecrets(); }
    else S.st = PS_WAITING;
  } else if (S.st == PS_CONFIRM) {
    S.st = PS_CANCELLED;
    wipeSecrets();
  }
}

// ---------- formule ----------
static const char L_PAIR[] = "SHARD-PAIR-1";
static const char L_DEV[] = "SHARD-DEV-1";
static const char L_AUTH[] = "SHARD-AUTH-1";
static const char L_AUTHDEV[] = "SHARD-AUTH-DEV";

static size_t put(uint8_t* b, size_t o, const void* d, size_t n) { memcpy(b + o, d, n); return o + n; }

void pairingProofApp(const char* pin6, const uint8_t an[16], const uint8_t dn[16], const char* mac17, uint8_t out[32]) {
  uint8_t b[128];
  size_t o = 0;
  o = put(b, o, L_PAIR, sizeof(L_PAIR) - 1);
  o = put(b, o, an, 16);
  o = put(b, o, dn, 16);
  o = put(b, o, mac17, 17);
  hmacSha256((const uint8_t*)pin6, 6, b, o, out);
}

void pairingProofDev(const char* pin6, const uint8_t an[16], const uint8_t dn[16], const char* mac17, const uint8_t key[32], uint8_t out[32]) {
  uint8_t b[128];
  size_t o = 0;
  o = put(b, o, L_DEV, sizeof(L_DEV) - 1);
  o = put(b, o, dn, 16);
  o = put(b, o, an, 16);
  o = put(b, o, mac17, 17);
  o = put(b, o, key, 32);
  hmacSha256((const uint8_t*)pin6, 6, b, o, out);
}

void authProofApp(const uint8_t key[32], const uint8_t an[16], const uint8_t dn[16], uint8_t out[32]) {
  uint8_t b[64];
  size_t o = 0;
  o = put(b, o, L_AUTH, sizeof(L_AUTH) - 1);
  o = put(b, o, an, 16);
  o = put(b, o, dn, 16);
  hmacSha256(key, 32, b, o, out);
}

void authProofDev(const uint8_t key[32], const uint8_t an[16], const uint8_t dn[16], uint8_t out[32]) {
  uint8_t b[64];
  size_t o = 0;
  o = put(b, o, L_AUTHDEV, sizeof(L_AUTHDEV) - 1);
  o = put(b, o, dn, 16);
  o = put(b, o, an, 16);
  hmacSha256(key, 32, b, o, out);
}



// ===== IMPLEMENTATION: led_ctrl.cpp =====
#include <Arduino.h>

static bool uOn = false;
static uint8_t uR = 255, uG = 255, uB = 255, uBr = 128;
static bool ovActive = false;
static uint8_t ovR = 0, ovG = 0, ovB = 0;

static void apply() {
  uint8_t r, g, b;
  if (ovActive) { r = ovR; g = ovG; b = ovB; }
  else if (uOn) {
    r = (uint8_t)((uint16_t)uR * uBr / 255);
    g = (uint8_t)((uint16_t)uG * uBr / 255);
    b = (uint8_t)((uint16_t)uB * uBr / 255);
  } else { r = g = b = 0; }
#if SHARD_LED_IS_RGB
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  rgbLedWrite(SHARD_LED_PIN, r, g, b);
#else
  neopixelWrite(SHARD_LED_PIN, r, g, b);
#endif
#else
  digitalWrite(SHARD_LED_PIN, (r | g | b) ? HIGH : LOW);
#endif
}

void ledInit() {
#if !SHARD_LED_IS_RGB
  pinMode(SHARD_LED_PIN, OUTPUT);
#endif
  LedSaved s = storageLoadLed();
  uOn = s.on; uR = s.r; uG = s.g; uB = s.b; uBr = s.br;
  apply();
}

void ledSet(bool on, uint8_t r, uint8_t g, uint8_t b, uint8_t br) {
  uOn = on; uR = r; uG = g; uB = b; uBr = br;
  apply();
}

void ledGetUser(bool* on, uint8_t* r, uint8_t* g, uint8_t* b, uint8_t* br) {
  *on = uOn; *r = uR; *g = uG; *b = uB; *br = uBr;
}

void ledPersist() {
  LedSaved s = { uOn, uR, uG, uB, uBr };
  storageSaveLed(s);
}

void ledOverride(bool active, uint8_t r, uint8_t g, uint8_t b) {
  ovActive = active; ovR = r; ovG = g; ovB = b;
  apply();
}



// ===== IMPLEMENTATION: ble_link.cpp =====
#include <NimBLEDevice.h>
#include <string.h>

static NimBLEServer* gServer = nullptr;
static NimBLECharacteristic* gCmd = nullptr;
static NimBLECharacteristic* gEvt = nullptr;
static QueueHandle_t gRxQ = nullptr;
static volatile bool gReady = false;
static volatile bool gConnected = false;
static volatile uint16_t gConnHandle = 0xFFFF;
static volatile bool gEvConnect = false;
static volatile bool gEvDisconnect = false;

class ServerCB : public NimBLEServerCallbacks {
#if defined(NIMBLE_CPP_VERSION_MAJOR) && (NIMBLE_CPP_VERSION_MAJOR >= 2)
  void onConnect(NimBLEServer* s, NimBLEConnInfo& connInfo) override {
    (void)s;
    gConnHandle = connInfo.getConnHandle();
    gConnected = true;
    gEvConnect = true;
    ble_gattc_exchange_mtu(gConnHandle, nullptr, nullptr);
  }
  void onDisconnect(NimBLEServer* s, NimBLEConnInfo& connInfo, int reason) override {
    (void)s; (void)connInfo; (void)reason;
    gConnected = false;
    gConnHandle = 0xFFFF;
    gEvDisconnect = true;
    NimBLEDevice::startAdvertising();
  }
#else
  void onConnect(NimBLEServer* s, ble_gap_conn_desc* desc) override {
    (void)s;
    gConnHandle = desc->conn_handle;
    gConnected = true;
    gEvConnect = true;
    ble_gattc_exchange_mtu(gConnHandle, nullptr, nullptr);
  }
  void onDisconnect(NimBLEServer* s) override {
    (void)s;
    gConnected = false;
    gConnHandle = 0xFFFF;
    gEvDisconnect = true;
    NimBLEDevice::getAdvertising()->start();
  }
#endif
};

class CmdCB : public NimBLECharacteristicCallbacks {
#if defined(NIMBLE_CPP_VERSION_MAJOR) && (NIMBLE_CPP_VERSION_MAJOR >= 2)
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo& connInfo) override {
    (void)connInfo;
#else
  void onWrite(NimBLECharacteristic* c) override {
#endif
    auto v = c->getValue();
    RxMsg m;
    size_t n = v.length();
    if (n > sizeof(m.data) - 1) n = sizeof(m.data) - 1;
    memcpy(m.data, v.data(), n);
    m.data[n] = 0;
    m.len = (uint16_t)n;
    if (gRxQ) xQueueSend(gRxQ, &m, 0);   // fara blocare in contextul BLE
  }
};

static ServerCB serverCb;
static CmdCB cmdCb;

bool bleInit(const char* name) {
  gRxQ = xQueueCreate(6, sizeof(RxMsg));
  if (!gRxQ) return false;

  NimBLEDevice::init(name);
  NimBLEDevice::setMTU(247);
  // Legatura criptata: LE Secure Connections + bonding (Just Works).
  // Autentificarea PIN/QR + confirmarea fizica se fac peste legatura criptata (vezi PROTOCOL.md).
  NimBLEDevice::setSecurityAuth(true, false, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);

  gServer = NimBLEDevice::createServer();
#if defined(NIMBLE_CPP_VERSION_MAJOR) && (NIMBLE_CPP_VERSION_MAJOR >= 2)
  // Callback objects are static globals; tell NimBLE not to delete them.
  gServer->setCallbacks(&serverCb, false);
#else
  gServer->setCallbacks(&serverCb);
#endif

  NimBLEService* svc = gServer->createService(SHARD_UUID_SERVICE);
  gCmd = svc->createCharacteristic(
      SHARD_UUID_CMD,
      NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::WRITE_ENC);
  gCmd->setCallbacks(&cmdCb);   // 1 argument, atat in NimBLE 1.x cat si 2.x
  gEvt = svc->createCharacteristic(
      SHARD_UUID_EVT,
      NIMBLE_PROPERTY::NOTIFY | NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::READ_ENC);
#if !(defined(NIMBLE_CPP_VERSION_MAJOR) && (NIMBLE_CPP_VERSION_MAJOR >= 2))
  svc->start();   // NimBLE 1.x only; 2.x starts services with the server
#endif

  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  adv->addServiceUUID(SHARD_UUID_SERVICE);
  NimBLEAdvertisementData scan;
  scan.setName(name);
  adv->setScanResponseData(scan);
#if defined(NIMBLE_CPP_VERSION_MAJOR) && (NIMBLE_CPP_VERSION_MAJOR >= 2)
  adv->enableScanResponse(true);
#else
  adv->setScanResponse(true);
#endif
  adv->start();

  gReady = true;
  return true;
}

bool bleReady() { return gReady; }
bool bleIsConnected() { return gConnected; }

uint16_t blePeerMtu() {
  if (!gConnected || !gServer) return 23;
  return gServer->getPeerMTU(gConnHandle);
}

void bleMacString(char out[18]) {
  std::string a = NimBLEDevice::getAddress().toString();
  size_t n = a.size() < 17 ? a.size() : 17;
  for (size_t i = 0; i < n; i++) {
    char c = a[i];
    out[i] = (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
  }
  out[n] = 0;
}

bool bleRxPop(RxMsg& out) {
  if (!gRxQ) return false;
  return xQueueReceive(gRxQ, &out, 0) == pdTRUE;
}

bool bleSend(const char* data, size_t len) {
  if (!gConnected || !gEvt) return false;
  uint16_t mtu = blePeerMtu();
  if (mtu < 4 || len > (size_t)(mtu - 3)) return false;   // nu trimitem trunchiat
  gEvt->setValue((const uint8_t*)data, len);
  gEvt->notify((const uint8_t*)data, len);  // NU notify(true): in NimBLE 2.x trimite un singur octet 0x01
  return true;
}

bool bleConsumeConnectEvent() { bool v = gEvConnect; gEvConnect = false; return v; }
bool bleConsumeDisconnectEvent() { bool v = gEvDisconnect; gEvDisconnect = false; return v; }

void bleDisconnect() {
  if (gConnected && gServer) gServer->disconnect(gConnHandle);
}

void bleDeleteBonds() { NimBLEDevice::deleteAllBonds(); }



// ===== IMPLEMENTATION: protocol.cpp =====
#include <Arduino.h>
#include <ArduinoJson.h>
#include <string.h>

static bool s_authed = false;
static char s_curKid[9] = "";
static uint32_t s_connAt = 0;
static uint8_t s_authAttempts = 0;
// context auth.* (reconectare dispozitiv de incredere)
static bool s_haveAuthCtx = false;
static uint8_t s_authKey[32];
static uint8_t s_authAn[16], s_authDn[16];
static PairState s_lastPs = PS_IDLE;

static void resetConn() {
  s_authed = false;
  gState.authed = false;
  s_curKid[0] = 0;
  s_authAttempts = 0;
  s_haveAuthCtx = false;
  memset(s_authKey, 0, sizeof(s_authKey));
}

void protocolInit() { resetConn(); }
bool protocolAuthed() { return s_authed; }

static void sendDoc(const JsonDocument& d) {
  char buf[200];
  size_t n = serializeJson(d, buf, sizeof(buf));
  if (n == 0 || n >= sizeof(buf)) return;
  if (!bleSend(buf, n)) Serial.println("[BLE] mesaj netrimis (MTU/abonare)");
}

static void sendErr(const char* t, const char* code) {
  JsonDocument d;
  d["t"] = t;
  d["c"] = code;
  sendDoc(d);
}

static void sendAck(const char* what) {
  JsonDocument d;
  d["t"] = "ack";
  d["r"] = what;
  sendDoc(d);
}

static int jint(JsonVariantConst v, int def) { return v.isNull() ? def : v.as<int>(); }
static bool jbool(JsonVariantConst v) { return !v.isNull() && v.as<int>() != 0; }
static uint8_t clamp8(int v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }

void protocolSendMediaCtl(const char* action) {
  if (!s_authed) return;
  JsonDocument d;
  d["t"] = "mctl";
  d["a"] = action;
  sendDoc(d);
}

void protocolSendFound() {
  if (!s_authed) return;
  JsonDocument d;
  d["t"] = "found";
  sendDoc(d);
}

void protocolPairingDecision(bool accept) {
  uint8_t key[32], dp[32];
  PairErr e = pairingConfirm(accept, key, dp);
  if (e == PE_DENIED) {
    sendErr("pair.err", "denied");
    return;
  }
  if (e != PE_OK) return;
  if (!storageAddTrusted(key)) {
    sendErr("pair.err", "storage");
    memset(key, 0, sizeof(key));
    return;
  }
  char hk[65], hd[65];
  bytesToHex(key, 32, hk);
  bytesToHex(dp, 32, hd);
  shardKeyId(key, s_curKid);
  {
    JsonDocument d;
    d["t"] = "pair.key";
    d["k"] = hk;
    sendDoc(d);
  }
  {
    JsonDocument d;
    d["t"] = "pair.ok";
    d["d"] = hd;
    d["id"] = s_curKid;
    sendDoc(d);
  }
  s_authed = true;
  gState.authed = true;
  memset(key, 0, sizeof(key));
  memset(hk, 0, sizeof(hk));
}

// ---------------- handlere ----------------
static void handlePairHello(JsonDocument& doc) {
  uint8_t an[16], dn[16];
  if (!hexToBytes(doc["n"] | "", an, 16)) { sendErr("pair.err", "args"); return; }
  PairErr e = pairingOnHello(an, dn);
  if (e != PE_OK) { sendErr("pair.err", pairingErrCode(e)); return; }
  char hn[33];
  bytesToHex(dn, 16, hn);
  JsonDocument d;
  d["t"] = "pair.challenge";
  d["n"] = hn;
  sendDoc(d);
}

static void handlePairProof(JsonDocument& doc) {
  uint8_t p[32];
  if (!hexToBytes(doc["p"] | "", p, 32)) { sendErr("pair.err", "args"); return; }
  PairErr e = pairingOnProof(p);
  if (e == PE_OK) {
    JsonDocument d;
    d["t"] = "pair.wait";     // asteapta confirmarea fizica pe SHARD
    sendDoc(d);
  } else {
    sendErr("pair.err", pairingErrCode(e));
  }
}

static void handleAuthHello(JsonDocument& doc) {
  const char* id = doc["id"] | "";
  if (!hexToBytes(doc["n"] | "", s_authAn, 16)) { sendErr("auth.err", "args"); return; }
  if (!storageFindTrustedByKid(id, s_authKey)) { sendErr("auth.err", "unknown"); return; }
  shardRandomFill(s_authDn, 16);
  strlcpy(s_curKid, id, sizeof(s_curKid));
  s_haveAuthCtx = true;
  char hn[33];
  bytesToHex(s_authDn, 16, hn);
  JsonDocument d;
  d["t"] = "auth.challenge";
  d["n"] = hn;
  sendDoc(d);
}

static void handleAuthProof(JsonDocument& doc) {
  uint8_t p[32], expect[32], dev[32];
  if (!s_haveAuthCtx || !hexToBytes(doc["p"] | "", p, 32)) { sendErr("auth.err", "state"); return; }
  authProofApp(s_authKey, s_authAn, s_authDn, expect);
  if (!ctEqual(expect, p, 32)) {
    sendErr("auth.err", "bad_proof");
    if (++s_authAttempts >= SHARD_PAIR_MAX_ATTEMPTS) bleDisconnect();
    s_haveAuthCtx = false;
    return;
  }
  authProofDev(s_authKey, s_authAn, s_authDn, dev);
  char hd[65];
  bytesToHex(dev, 32, hd);
  s_authed = true;
  gState.authed = true;
  s_haveAuthCtx = false;
  JsonDocument d;
  d["t"] = "auth.ok";
  d["d"] = hd;
  sendDoc(d);
}

static void handleTime(JsonDocument& doc) {
  gState.epochBase = doc["ts"] | (uint32_t)0;
  gState.tzMin = (int16_t)jint(doc["tz"], 0);
  gState.baseMs = millis();
  gState.timeValid = gState.epochBase > 1600000000UL;
}

static void handleNotif(JsonDocument& doc) {
  for (int i = SHARD_MAX_NOTIFS - 1; i > 0; i--) gState.notifs[i] = gState.notifs[i - 1];
  Notif& n = gState.notifs[0];
  memset(&n, 0, sizeof(n));
  shardSanitize(doc["app"] | "", n.app, sizeof(n.app));
  shardSanitize(doc["title"] | "", n.title, sizeof(n.title));
  shardSanitize(doc["text"] | "", n.text, sizeof(n.text));
  n.epoch = shardNowEpoch();
  if (gState.notifCount < SHARD_MAX_NOTIFS) gState.notifCount++;
  if (gState.unread < 99) gState.unread++;
  gState.notifSeq++;
}

static void handleMedia(JsonDocument& doc) {
  gState.mediaValid = true;
  shardSanitize(doc["title"] | "", gState.mediaTitle, sizeof(gState.mediaTitle));
  shardSanitize(doc["artist"] | "", gState.mediaArtist, sizeof(gState.mediaArtist));
  gState.mediaPlaying = jbool(doc["playing"]);
  gState.mediaPos = (uint32_t)jint(doc["pos"], 0);
  gState.mediaDur = (uint32_t)jint(doc["dur"], 0);
  gState.mediaBaseMs = millis();
  if (gState.mediaTitle[0] == 0 && gState.mediaArtist[0] == 0) gState.mediaValid = false;
}

static void handleLed(JsonDocument& doc) {
  ledSet(jbool(doc["on"]), clamp8(jint(doc["r"], 255)), clamp8(jint(doc["g"], 255)),
         clamp8(jint(doc["b"], 255)), clamp8(jint(doc["br"], 128)));
  if (jbool(doc["sv"])) ledPersist();     // salvare doar la cerere (uzura flash)
}

static void handleName(JsonDocument& doc) {
  if (!storageSetName(doc["v"] | "")) { sendErr("err", "name"); return; }
  sendAck("name");
  gState.restartAtMs = millis() + 800;    // repornire pentru a aplica numele BLE
}

static void handleScan() {
  WiFi.mode(WIFI_STA);
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n && i < 10; i++) {
    JsonDocument d; d["t"] = "net"; d["s"] = WiFi.SSID(i); sendDoc(d); delay(40);
  }
  WiFi.scanDelete();
  JsonDocument d; d["t"] = "scan.end"; sendDoc(d);
}
static void handleWifi(JsonDocument& doc) {
  WiFi.mode(WIFI_STA);
  WiFi.begin((const char*)(doc["s"] | ""), (const char*)(doc["p"] | ""));
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 12000) delay(100);
  JsonDocument d; d["t"] = "wifi"; d["ok"] = WiFi.status() == WL_CONNECTED;
  d["ip"] = WiFi.localIP().toString(); sendDoc(d);
}

static void handleInfo() {
  char name[SHARD_MAX_NAME_LEN + 1];
  storageGetName(name, sizeof(name));
  JsonDocument d;
  d["t"] = "info";
  d["fw"] = SHARD_FW_VERSION;
  d["name"] = name;
  d["heap"] = (uint32_t)ESP.getFreeHeap();
  d["up"] = (uint32_t)(millis() / 1000UL);
  d["mtu"] = blePeerMtu();
  d["trusted"] = storageTrustedCount();
  sendDoc(d);
}

static void handleMood(JsonDocument& doc) {
  const char* v = doc["v"] | "";
  int idx = -1;
  for (int i = 0; i < 6; i++) if (strcmp(v, MOOD_NAMES[i]) == 0) idx = i;
  if (idx < 0) { sendErr("err", "mood"); return; }
  gState.mood = (uint8_t)idx;
  storageSetMood((uint8_t)idx);
  gState.showReq = 1;
  sendAck("mood");
}
static void handleAod(JsonDocument& doc) {
  const char* v = doc["v"] | "clock";
  gState.aodStyle = (strcmp(v, "eyes") == 0) ? 1 : 0;
  storageSetAodStyle(gState.aodStyle);
  sendAck("aod");
}

static void handleMessage(const RxMsg& m) {
  JsonDocument doc;
  if (deserializeJson(doc, m.data, m.len)) { sendErr("err", "json"); return; }
  const char* t = doc["t"] | "";

  bool isAuthType = (strcmp(t, "pair.hello") == 0 || strcmp(t, "pair.proof") == 0 ||
                     strcmp(t, "auth.hello") == 0 || strcmp(t, "auth.proof") == 0);
  if (isAuthType && blePeerMtu() < SHARD_MIN_MTU) {
    const char e[] = "{\"e\":\"mtu\"}";
    bleSend(e, sizeof(e) - 1);
    return;
  }

  if (strcmp(t, "pair.hello") == 0) return handlePairHello(doc);
  if (strcmp(t, "pair.proof") == 0) return handlePairProof(doc);
  if (strcmp(t, "auth.hello") == 0) return handleAuthHello(doc);
  if (strcmp(t, "auth.proof") == 0) return handleAuthProof(doc);

  if (!s_authed) { sendErr("err", "auth"); return; }

  if (strcmp(t, "ping") == 0) { JsonDocument d; d["t"] = "pong"; sendDoc(d); }
  else if (strcmp(t, "time") == 0) handleTime(doc);
  else if (strcmp(t, "notif") == 0) handleNotif(doc);
  else if (strcmp(t, "media") == 0) handleMedia(doc);
  else if (strcmp(t, "led") == 0) handleLed(doc);
  else if (strcmp(t, "flash") == 0) { gState.flashReq = jbool(doc["on"]) ? 1 : 0; sendAck("flash"); }
  else if (strcmp(t, "find") == 0) { gState.findReq = jbool(doc["on"]) ? 1 : 0; sendAck("find"); }
  else if (strcmp(t, "name") == 0) handleName(doc);
  else if (strcmp(t, "mood") == 0) handleMood(doc);
  else if (strcmp(t, "aod") == 0) handleAod(doc);
  else if (strcmp(t, "talk") == 0) { int ms = (int)jint(doc["ms"], 2000); if (ms < 200) ms = 200; if (ms > 15000) ms = 15000; gState.talkUntil = millis() + (uint32_t)ms; gState.showReq = 1; sendAck("talk"); }
  else if (strcmp(t, "poke") == 0) { gState.pokeReq = 1; sendAck("poke"); }
  else if (strcmp(t, "info") == 0) handleInfo();
  else if (strcmp(t, "sync") == 0) { gSyncX = (int8_t)jint(doc["x"], 0); gSyncY = (int8_t)jint(doc["y"], 0); if (jbool(doc["b"])) gSyncBlink = true; gSyncAt = millis(); }
  else if (strcmp(t, "player") == 0) gOpenPlayer = true;
  else if (strcmp(t, "wx") == 0) { gWxTemp = (int)jint(doc["temp"], 0); strlcpy(gWxText, doc["s"] | "", sizeof(gWxText)); gWxOk = true; }
  else if (strcmp(t, "scan") == 0) handleScan();
  else if (strcmp(t, "wifi") == 0) handleWifi(doc);
  else if (strcmp(t, "unpair") == 0) {
    storageRemoveTrustedByKid(s_curKid);
    sendAck("unpair");
    bleDisconnect();
  }
  else sendErr("err", "unknown");
}

void protocolLoop() {
  if (bleConsumeConnectEvent()) { resetConn(); s_connAt = millis(); }
  if (bleConsumeDisconnectEvent()) { resetConn(); pairingConnectionLost(); }

  RxMsg m;
  int guard = 0;
  while (guard++ < 8 && bleRxPop(m)) handleMessage(m);

  pairingTick();

  // informeaza aplicatia daca sesiunea s-a incheiat fara succes
  PairState ps = pairingState();
  if (ps != s_lastPs) {
    s_lastPs = ps;
    if (bleIsConnected() && !s_authed) {
      if (ps == PS_EXPIRED) sendErr("pair.err", "expired");
      else if (ps == PS_CANCELLED) sendErr("pair.err", "cancelled");
      else if (ps == PS_FAILED) sendErr("pair.err", "locked");
    }
  }

  // conexiuni neautentificate nu raman deschise
  if (bleIsConnected() && !s_authed && (millis() - s_connAt) > SHARD_UNAUTH_TIMEOUT_MS) {
    bleDisconnect();
    s_connAt = millis();
  }
}



// ===== IMPLEMENTATION: ui.cpp =====
// SHARD OS - interfata OLED 128x64, monocroma 1 bit. Text fara diacritice.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>
#include <string.h>
#include <stdio.h>
// Logo data is declared once near the top of this single-file sketch.



static Adafruit_SSD1306 display(SHARD_OLED_W, SHARD_OLED_H, &Wire, -1);
static bool s_oledOk = false;

static Screen s_screen = S_AOD;
static uint32_t s_lastInput = 0;
static uint32_t s_nextFrame = 0;

// ---------------------------------------------------------------- utilitare
static const uint8_t CONTRAST_LEVELS[4] = { 20, 80, 160, 255 };
static bool s_use24 = true;

static void setContrast(uint8_t v) {
  if (!s_oledOk) return;
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(v);
}

static uint8_t userContrast() { return CONTRAST_LEVELS[storageBrightnessIdx()]; }

static void applyContrastFor(Screen s) {
  uint8_t u = userContrast();
  if (s == S_FLASH || s == S_PAIR) setContrast(255);             // QR mai usor de scanat
  else if (s == S_AOD) setContrast(u / 3 < 8 ? 8 : u / 3);       // AOD estompat
  else setContrast(u);
}

static void go(Screen s) {
  s_screen = s;
  s_lastInput = millis();
  s_nextFrame = 0;
  applyContrastFor(s);
}

static void textAt(int x, int y, const char* s, uint8_t size, uint16_t color) {
  display.setTextSize(size);
  display.setTextColor(color);
  display.setCursor(x, y);
  display.print(s);
}

static void textCentered(int y, const char* s, uint8_t size, int dx) {
  int w = (int)strlen(s) * 6 * size;
  textAt((SHARD_OLED_W - w) / 2 + dx, y, s, size);
}

static void header(const char* title) {
  textAt(2, 0, title, 1);
  if (gState.authed) display.fillCircle(SHARD_OLED_W - 5, 3, 3, WHITE_);
  else display.drawCircle(SHARD_OLED_W - 5, 3, 3, WHITE_);
  display.drawFastHLine(0, 10, SHARD_OLED_W, WHITE_);
  display.setTextColor(WHITE_);
}

static void fmtMmSs(uint32_t sec, char* out, size_t n) {
  snprintf(out, n, "%02lu:%02lu", (unsigned long)(sec / 60), (unsigned long)(sec % 60));
}

// ---------------------------------------------------------------- logo + boot
static bool logoPixelOn(int x, int y) {
  uint16_t v = pgm_read_word(&shardlogo[y * shardlogo_width + x]);
  uint16_t r = (v >> 11) & 0x1F, g = (v >> 5) & 0x3F, b = v & 0x1F;
  uint16_t lum = (r * 8 * 30 + g * 4 * 59 + b * 8 * 11) / 100;   // 0..255
  return lum >= 128;
}

// Deseneaza logo-ul 1:1 (fara redimensionare) cu dizolvare ordonata (2x2).
static void drawLogo(uint8_t step) {
  static const uint8_t bayer[2][2] = { { 0, 2 }, { 3, 1 } };
  int ox = (SHARD_OLED_W - shardlogo_width) / 2;
  int oy = (SHARD_OLED_H - shardlogo_height) / 2;
  for (int y = 0; y < shardlogo_height; y++)
    for (int x = 0; x < shardlogo_width; x++)
      if (bayer[y & 1][x & 1] <= step && logoPixelOn(x, y)) display.drawPixel(ox + x, oy + y, WHITE_);
}

bool uiInit() {
  Wire.begin(SHARD_PIN_SDA, SHARD_PIN_SCL);
  Wire.setClock(SHARD_I2C_FREQ);
  s_oledOk = display.begin(SSD1306_SWITCHCAPVCC, SHARD_OLED_ADDR);
  if (!s_oledOk) return false;
  display.setTextWrap(false);
  display.clearDisplay();
  display.display();
  s_use24 = storage24h();
  setContrast(userContrast());
  return true;
}

// ---------------------------------------------------------------- boot
// Logo (dizolvare + fade) -> cristalul gliseaza spre stanga -> apare "Shard" litera cu litera
// -> linie de progres legata de verificarile reale -> fade out -> ecranul de repaus.
static uint32_t s_bootT0 = 0;
static float s_bootPct = 0, s_bootTgt = 0;

static void drawLogoAt(int dx, uint8_t step) {
  static const uint8_t bayer[2][2] = { { 0, 2 }, { 3, 1 } };
  int ox = (SHARD_OLED_W - shardlogo_width) / 2 + dx;
  for (int y = 0; y < shardlogo_height; y++)
    for (int x = 0; x < shardlogo_width; x++) {
      int px = ox + x;
      if (px < 0 || px >= SHARD_OLED_W) continue;
      if (bayer[y & 1][x & 1] <= step && logoPixelOn(x, y)) display.drawPixel(px, y, WHITE_);
    }
}

static void setBootContrast(uint8_t v) {
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(v);
}

static void sparkle(int cx, int cy, int r) {
  display.drawFastHLine(cx - r, cy, 2 * r + 1, WHITE_);
  display.drawFastVLine(cx, cy - r, 2 * r + 1, WHITE_);
}

// deseneaza un cadru; fadeOut = 0..255 (255 = inca vizibil)
static void bootFrame(int fadeOut) {
  if (!s_oledOk) return;
  uint32_t t = millis() - s_bootT0;
  s_bootPct += (s_bootTgt - s_bootPct) * 0.15f;

  uint8_t step = t >= 800 ? 3 : (uint8_t)(t * 4 / 800);
  int contrast = t >= 800 ? 255 : (int)(t * 255 / 800);
  if (fadeOut < 255) contrast = fadeOut;

  int dx = 0;
  if (t > 1300) {
    float u = (t - 1300) / 800.0f; if (u > 1) u = 1;
    float e = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);   // ease-out
    dx = -(int)(30.0f * e);
  }

  display.clearDisplay();
  drawLogoAt(dx, step);

  if (t > 1500) {                                              // "Shard" litera cu litera
    int n = (int)((t - 1500) / 110); if (n > 5) n = 5;
    char w[6] = "Shard";
    w[n] = 0;
    display.setTextSize(2);
    display.setTextColor(WHITE_);
    display.setCursor(57, 22);
    display.print(w);
  }
  if (t > 2100) {                                              // progres
    for (int x = 57; x < 115; x += 3) display.drawPixel(x, 44, WHITE_);   // pista punctata
    int pw = (int)(s_bootPct * 58.0f / 100.0f); if (pw > 58) pw = 58;
    display.fillRect(57, 43, pw, 3, WHITE_);
  }
  if (t > 600) {                                               // sclipiri pe cristal
    uint32_t ph = (t / 180) % 14;
    int cxs = 76 + dx, cys = 15;
    if (ph == 1) sparkle(cxs, cys, 1); else if (ph == 2) sparkle(cxs, cys, 3); else if (ph == 3) sparkle(cxs, cys, 1);
    if (ph == 8) sparkle(50 + dx, 30, 1); else if (ph == 9) sparkle(50 + dx, 30, 2); else if (ph == 10) sparkle(50 + dx, 30, 1);
  }
  display.display();
  setBootContrast((uint8_t)(contrast < 0 ? 0 : (contrast > 255 ? 255 : contrast)));
}

static void bootWait(uint32_t ms) {
  uint32_t t = millis();
  while (millis() - t < ms) { bootFrame(255); delay(5); }
}

void uiBootLogo() {                       // porneste animatia
  s_bootT0 = millis();
  s_bootPct = 0; s_bootTgt = 0;
  if (!s_oledOk) return;
  setBootContrast(0);
  bootFrame(255);
}

void uiBootStatus(const char* msg, uint8_t pct) {   // fara text: doar avanseaza progresul
  (void)msg;
  s_bootTgt = (float)pct;
  bootWait(230);
}

void uiBootDone() {
  if (!s_oledOk) return;
  s_bootTgt = 100;
  while (millis() - s_bootT0 < 3600UL) { bootFrame(255); delay(5); }   // lasa animatia sa se termine
  for (int f = 255; f >= 0; f -= 15) { bootFrame(f); delay(12); }
  display.clearDisplay();
  display.display();
  go(S_AOD);
}

// ---------------------------------------------------------------- AOD
static int8_t s_aodDx = 0, s_aodDy = 0;
static uint8_t s_aodStep = 0;
static uint32_t s_aodShiftAt = 0;

static void drawAod() {
  static const int8_t DX[6] = { 0, 2, -2, 1, -1, 0 };
  static const int8_t DY[6] = { 0, 1, -1, -1, 1, 0 };
  uint32_t now = millis();
  if (now - s_aodShiftAt > 60000UL) {           // protectie burn-in
    s_aodShiftAt = now;
    s_aodStep = (uint8_t)((s_aodStep + 1) % 6);
    s_aodDx = DX[s_aodStep];
    s_aodDy = DY[s_aodStep];
  }
  display.clearDisplay();

  struct tm t;
  char buf[24];
  bool ok = shardLocalTime(&t);
  if (ok) {
    int h = t.tm_hour;
    if (!s_use24) { h %= 12; if (h == 0) h = 12; }
    bool colon = ((now / 500UL) % 2UL) == 0;
    snprintf(buf, sizeof(buf), "%02d%c%02d", h, colon ? ':' : ' ', t.tm_min);
  } else {
    strcpy(buf, "--:--");
  }
  textCentered(6 + s_aodDy, buf, 4, s_aodDx);
  display.drawRoundRect(0, 42, 128, 22, 7, WHITE_);
  if (ok) {
    static const char* DAYS[7] = { "Dum", "Lun", "Mar", "Mie", "Joi", "Vin", "Sam" };
    snprintf(buf, sizeof(buf), "%s %02d.%02d", DAYS[t.tm_wday], t.tm_mday, t.tm_mon + 1);
  } else strcpy(buf, "Sync...");
  textAt(6, 50, buf, 1);
  if (gState.unread > 0) snprintf(buf, sizeof(buf), "%d noi", gState.unread);
  else if (gWxOk) snprintf(buf, sizeof(buf), "%d%cC %s", gWxTemp, 247, gWxText);
  else strcpy(buf, gState.authed ? "BT" : "--");
  textAt(122 - (int)strlen(buf) * 6, 50, buf, 1);
  display.display();
}

// ---------------------------------------------------------------- ochi robot
struct EyeP { float w, h, gap, cy, top, slant, cheek, amp, bob, mw, mc; };
static const EyeP EYE_T[6] = {
  { 28, 26, 54, 21, 0.00f,  0.0f, 0.00f, 1.00f, 0.0f,  9,  2 },   // normal
  { 28, 22, 54, 21, 0.00f,  0.0f, 0.62f, 0.60f, 1.2f, 15,  7 },   // happy
  { 30, 24, 56, 22, 0.42f,  0.0f, 0.00f, 0.50f, 1.0f,  8,  3 },   // relaxed
  { 30, 22, 54, 22, 0.10f,  8.0f, 0.00f, 0.25f, 0.0f,  9,  0 },   // focus
  { 24, 20, 52, 23, 0.10f,  2.0f, 0.00f, 0.00f, 0.0f,  6,  0 },   // coding
  { 28, 24, 54, 24, 0.45f,  0.0f, 0.00f, 0.20f, 1.5f,  6,  1 },   // sleepy
};
static const EyeP EYE_SURPRISE = { 30, 32, 58, 20, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 5, 0 };
static const uint16_t BL_LO[6] = { 2000, 2500, 3500, 5000, 1500, 3000 };
static const uint16_t BL_HI[6] = { 6000, 5000, 8000, 10000, 4000, 7000 };
static EyeP eCur = { 28, 26, 54, 21, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 9, 2 };
static float eMo = 0;
static float eLx = 0, eLy = 0, eTx = 0, eTy = 0;
static uint32_t eNextLook = 0, eNextBlink = 0, eBlinkStart = 0, ePokeUntil = 0, eLastMs = 0;
static bool eBlinking = false;
static uint8_t eBlinkMask = 3;

static void drawMusicExtras(uint32_t now) {
  for (int i = 0; i < 4; i++) {                                        // note plutitoare
    int p = (int)((now / 32 + i * 25) % 100);
    int x = (i % 2 ? 112 : 8) + (int)(sinf(p / 10.0f + i) * 4), y = 62 - p / 2;
    display.fillCircle(x, y, 2, WHITE_);
    display.drawFastVLine(x + 2, y - 9, 9, WHITE_);
    display.drawLine(x + 2, y - 9, x + 6, y - 6, WHITE_);
  }
}

static void onEyesButton(const BtnEvent& e) {
  if (e.id == BTN_NEXT) {                       // apasare scurta: urmatoarea stare
    gState.mood = (uint8_t)((gState.mood + 1) % 6);
    storageSetMood(gState.mood);
    gState.pokeReq = 2;
  } else if (e.id == BTN_SEL) {                 // apasare lunga: meniu
    go(S_MENU);
  } else {                                      // dubla: inapoi / gadilat
    if (s_screen == S_EYES) go(S_AOD);
    else gState.pokeReq = 1;
  }
}

static void drawEyes() {
  uint32_t now = millis();
  float dt = (eLastMs && now > eLastMs) ? (float)(now - eLastMs) : 25.0f;
  if (dt > 100.0f) dt = 100.0f;
  eLastMs = now;
  uint8_t m = gState.mood > 5 ? 0 : gState.mood;

  if (gState.pokeReq == 1) ePokeUntil = now + 1100;
  else if (gState.pokeReq == 2 && !eBlinking) { eBlinking = true; eBlinkStart = now; eBlinkMask = 3; }
  gState.pokeReq = 0;
  bool poke = (int32_t)(ePokeUntil - now) > 0;

  bool music = !poke && bleIsConnected() && gState.mediaValid && gState.mediaPlaying;
  static bool wasMusic = false;
  if (music != wasMusic) { wasMusic = music; eBlinking = true; eBlinkStart = now; eBlinkMask = 3; }  // tranzitie
  bool sleepy = !poke && !music && m == 5;
  bool yawn = sleepy && (now % 6000UL) > 4600UL;

  // forma tinta + morphing fluid
  const EyeP& t = poke ? EYE_SURPRISE : EYE_T[music ? 1 : m];      // muzica: fata zambitoare
  float k = dt / 110.0f; if (k > 0.6f) k = 0.6f;
  eCur.w += (t.w - eCur.w) * k;       eCur.h += (t.h - eCur.h) * k;
  eCur.gap += (t.gap - eCur.gap) * k; eCur.cy += (t.cy - eCur.cy) * k;
  eCur.top += (t.top - eCur.top) * k; eCur.slant += (t.slant - eCur.slant) * k;
  eCur.cheek += (t.cheek - eCur.cheek) * k; eCur.amp += (t.amp - eCur.amp) * k;
  eCur.bob += (t.bob - eCur.bob) * k;
  eCur.mw += (t.mw - eCur.mw) * k;    eCur.mc += (t.mc - eCur.mc) * k;

  // privire
  if (m == 4 && !poke) {                         // coding: citeste randuri de cod
    uint32_t ph = now % 4200UL;
    uint8_t row = (uint8_t)(ph / 1400UL);
    float fx = (float)(ph % 1400UL) / 1400.0f;
    eTx = -11.0f + 22.0f * fx;
    eTy = -4.0f + 4.0f * (float)row;
  } else if (now >= eNextLook) {
    eTx = (float)random(-12, 13) * eCur.amp;
    eTy = (float)random(-4, 5) * eCur.amp;
    uint32_t lo = (m == 2 || m == 3) ? 2500 : 900;
    uint32_t hi = (m == 2) ? 5000 : (m == 3 ? 6000 : 3200);
    eNextLook = now + (uint32_t)random((long)lo, (long)hi);
  }
  if (now - gSyncAt < 4000UL) {                 // urmeaza fata din telefon
    eTx = gSyncX; eTy = gSyncY; eNextBlink = now + 5000;
    if (gSyncBlink) { gSyncBlink = false; eBlinking = true; eBlinkStart = now; eBlinkMask = 3; }
  }
  if (poke) { eTx = 0; eTy = 0; }
  float gk = dt / (m == 4 ? 45.0f : 70.0f); if (gk > 0.6f) gk = 0.6f;
  eLx += (eTx - eLx) * gk;
  eLy += (eTy - eLy) * gk;

  // clipit (happy: uneori iti face cu ochiul)
  float open[2] = { 1.0f, 1.0f };
  if (!eBlinking && !poke && now >= eNextBlink) {
    eBlinking = true; eBlinkStart = now; eBlinkMask = 3;
    if (m == 1 && random(5) == 0) eBlinkMask = 2;
  }
  if (eBlinking) {
    uint32_t D = (m == 2) ? 300 : 180, d = now - eBlinkStart;
    float o = 1.0f;
    if (d < D / 2) o = 1.0f - (float)d / (float)(D / 2);
    else if (d < D) o = (float)(d - D / 2) / (float)(D / 2);
    else {
      eBlinking = false;
      uint32_t gapMs = (uint32_t)random((long)BL_LO[m], (long)BL_HI[m]);
      if (m == 4 && random(10) < 4) gapMs = 260;           // dublu clipit
      eNextBlink = now + gapMs;
    }
    if (o < 0.08f) o = 0.08f;
    for (int i = 0; i < 2; i++) if (eBlinkMask & (1 << i)) open[i] = o;
  }

  if (sleepy) for (int i = 0; i < 2; i++) open[i] *= yawn ? 0.15f : 0.65f + 0.3f * sinf((float)now / 900.0f);

  int shake = poke ? (int)(sinf((float)now / 22.0f) * 3.0f * ((float)(int32_t)(ePokeUntil - now) / 1100.0f)) : 0;
  float bob = music ? 3.0f * sinf((float)now / 240.0f) : eCur.bob * sinf((float)now / (m == 2 ? 700.0f : 420.0f));

  display.clearDisplay();
  for (int i = 0; i < 2; i++) {
    int hh = (int)(eCur.h * open[i]); if (hh < 3) hh = 3;
    int w = (int)eCur.w;
    int cx = 64 + (i == 0 ? -1 : 1) * (int)(eCur.gap / 2) + (int)eLx + shake;
    int cy = (int)(eCur.cy + eLy + bob);
    int x0 = cx - w / 2, y0 = cy - hh / 2;
    int r = hh / 2 < 10 ? hh / 2 : 10;
    if (music) {                                                       // ochi inchisi, fericiti
      for (int k = 0; k < 4; k++) {
        display.drawLine(cx - 11, cy + 5 + k, cx, cy - 5 + k, WHITE_);
        display.drawLine(cx, cy - 5 + k, cx + 11, cy + 5 + k, WHITE_);
      }
      continue;
    }
    display.fillRoundRect(x0, y0, w, hh, r, WHITE_);
    int topH = (int)(eCur.top * hh);
    if (topH > 0) display.fillRect(x0 - 1, y0 - 1, w + 2, topH + 1, BLACK_);
    int sl = (int)eCur.slant;
    if (sl != 0) {
      int a = sl > 0 ? sl : -sl;
      bool dropRight = (i == 0) ? (sl > 0) : (sl < 0);     // marginea interioara
      if (dropRight) display.fillTriangle(x0 - 1, y0 - 1, x0 + w + 1, y0 - 1, x0 + w + 1, y0 + a, BLACK_);
      else display.fillTriangle(x0 - 1, y0 - 1, x0 + w + 1, y0 - 1, x0 - 1, y0 + a, BLACK_);
    }
    if (eCur.cheek > 0.02f) {                               // obraji (happy)
      int R = 16;
      display.fillCircle(cx, y0 + hh + R - (int)(eCur.cheek * (float)hh * 0.8f), R, BLACK_);
    }
  }
  // nas
  {
    int nx = 61 + (int)(eLx * 0.35f) + shake / 2;
    int ny = 37 + (poke ? (int)(sinf((float)now / 30.0f) * 1.5f) : 0);
    display.fillRoundRect(nx, ny, 6, 5, 2, WHITE_);
  }
  // gura
  bool talking = (int32_t)(gState.talkUntil - now) > 0;
  float moT = poke ? 10.0f : (talking ? 2.0f + 7.0f * fabsf(sinf((float)now / 85.0f) * sinf((float)now / 230.0f + 1.0f)) : 0.0f);
  if (yawn) moT = 10.0f;
  if (music) drawMusicExtras(now);
  if (sleepy) {
    display.setTextColor(WHITE_); display.setTextSize(1);
    for (int i = 0; i < 3; i++) {
      int p = (int)((now / 45 + i * 33) % 100);
      display.setCursor(104 + p / 7, 40 - p * 2 / 5); display.print('z');
    }
  }
  eMo += (moT - eMo) * 0.5f;
  int mcx = 64 + (int)(eLx * 0.25f), mcy = 51, mw = (int)eCur.mw;
  if (mw < 2) mw = 2;
  if (eMo > 1.5f) {
    int mh = (int)eMo, ow = poke ? mh : (int)(eCur.mw * 1.1f);
    display.fillRoundRect(mcx - ow / 2, mcy - mh / 2 + 2, ow, mh, (mh < ow ? mh : ow) / 2, WHITE_);
  } else {
    for (int dx = -mw; dx <= mw; dx++) {
      int y = mcy + (int)(eCur.mc * (1.0f - (float)(dx * dx) / (float)(mw * mw)));
      display.drawPixel(mcx + dx, y, WHITE_);
      display.drawPixel(mcx + dx, y + 1, WHITE_);
    }
  }
  if (m == 4 && !poke && !talking && ((now / 450UL) & 1UL)) display.fillRect(100, 58, 6, 3, WHITE_);   // cursor
  display.display();
}

// ---------------------------------------------------------------- meniu
static const char* MENU_ITEMS[7] = { "Notifications", "Media", "Flashlight", "Robot face", "Pairing", "System", "Settings" };
static uint8_t s_menuSel = 0;

static void drawMenu() {
  display.clearDisplay();
  header("MENIU");
  static const char* ICONS = "!>*oQiS";
  display.fillRoundRect(46, 14, 36, 32, 9, WHITE_);
  char ic[2] = { ICONS[s_menuSel], 0 };
  textAt(57, 19, ic, 3, BLACK_);
  textAt(8, 26, "<", 1); textAt(116, 26, ">", 1);
  textCentered(49, MENU_ITEMS[s_menuSel], 1, 0);
  for (int i = 0; i < 7; i++) {
    if (i == s_menuSel) display.fillRect(41 + i * 7, 60, 5, 3, WHITE_);
    else display.drawPixel(43 + i * 7, 61, WHITE_);
  }
  display.display();
}

// ---------------------------------------------------------------- notificari
static uint8_t s_notifIdx = 0;
static uint8_t s_notifPage = 0;
static bool s_popup = false;
static Screen s_popupReturn = S_AOD;
static uint32_t s_popupUntil = 0;
static uint16_t s_seenSeq = 0;

static int wrapText(const char* s, int cols, WLine* out, int maxLines) {
  size_t n = strlen(s), pos = 0;
  int cnt = 0;
  while (pos < n && cnt < maxLines) {
    while (pos < n && s[pos] == ' ') pos++;
    if (pos >= n) break;
    size_t len = n - pos;
    if (len > (size_t)cols) {
      len = (size_t)cols;
      if (s[pos + cols] != ' ') {
        size_t k = len;
        while (k > 0 && s[pos + k - 1] != ' ') k--;
        if (k > 0) len = k;
      }
    }
    size_t l = len;
    while (l > 0 && s[pos + l - 1] == ' ') l--;
    out[cnt].s = (uint16_t)pos;
    out[cnt].l = (uint8_t)l;
    cnt++;
    pos += len;
  }
  return cnt;
}

static void printN(int x, int y, const char* s, size_t n) {
  char tmp[24];
  if (n > 21) n = 21;
  memcpy(tmp, s, n);
  tmp[n] = 0;
  textAt(x, y, tmp);
}

static void drawNotif() {
  display.clearDisplay();
  if (gState.notifCount == 0) {
    header("NOTIFICATIONS");
    textCentered(26, "No notifications", 1);
    display.display();
    return;
  }
  if (s_notifIdx >= gState.notifCount) s_notifIdx = 0;
  const Notif& n = gState.notifs[s_notifIdx];
  char h[24];
  snprintf(h, sizeof(h), "NOTIF %d/%d", s_notifIdx + 1, gState.notifCount);
  header(h);
  printN(2, 12, n.app, strlen(n.app));
  printN(2, 21, n.title, strlen(n.title));
  WLine lines[16];
  int cnt = wrapText(n.text, 21, lines, 16);
  int pages = (cnt + 2) / 3;
  if (pages < 1) pages = 1;
  if (s_notifPage >= pages) s_notifPage = 0;
  for (int i = 0; i < 3; i++) {
    int li = s_notifPage * 3 + i;
    if (li < cnt) printN(2, 31 + i * 9, n.text + lines[li].s, lines[li].l);
  }
  if (s_popup) textAt(2, 57, "BACK=close", 1);
  else textAt(2, 57, pages > 1 ? "NEXT=next SEL=page" : "NEXT=next", 1);
  display.display();
}

// ---------------------------------------------------------------- media
static void drawMarquee(int x, int y, const char* s, uint32_t now) {
  size_t n = strlen(s);
  char tmp[24];
  if (n <= 21) { textAt(x, y, s); return; }
  size_t period = n + 4;
  size_t off = (now / 300UL) % period;
  for (int i = 0; i < 21; i++) {
    size_t idx = (off + (size_t)i) % period;
    tmp[i] = idx < n ? s[idx] : ' ';
  }
  tmp[21] = 0;
  textAt(x, y, tmp);
}

static void drawMedia() {
  uint32_t now = millis();
  display.clearDisplay();
  header("PLAYER");
  if (!gState.authed || !gState.mediaValid) {
    textCentered(30, gState.authed ? "Porneste o melodie" : "Telefon deconectat", 1, 0);
    display.display();
    return;
  }
  drawMarquee(2, 14, gState.mediaTitle, now);
  char a[22];
  strlcpy(a, gState.mediaArtist, sizeof(a));
  textCentered(25, a, 1, 0);
  uint32_t pos = gState.mediaPos;
  if (gState.mediaPlaying) pos += (now - gState.mediaBaseMs) / 1000UL;
  if (gState.mediaDur > 0 && pos > gState.mediaDur) pos = gState.mediaDur;
  int w = gState.mediaDur ? (int)((uint64_t)pos * 118 / gState.mediaDur) : 0;
  display.drawFastHLine(5, 39, 118, WHITE_);
  display.fillRect(5, 38, w, 3, WHITE_);
  display.fillCircle(5 + w, 39, 3, WHITE_);
  display.fillCircle(64, 54, 9, WHITE_);
  if (gState.mediaPlaying) { display.fillRect(60, 50, 3, 9, BLACK_); display.fillRect(66, 50, 3, 9, BLACK_); }
  else display.fillTriangle(61, 49, 61, 59, 69, 54, BLACK_);
  display.fillTriangle(38, 54, 46, 49, 46, 59, WHITE_); display.fillRect(36, 49, 2, 11, WHITE_);
  display.fillTriangle(90, 54, 82, 49, 82, 59, WHITE_); display.fillRect(90, 49, 2, 11, WHITE_);
  display.display();
}

// ---------------------------------------------------------------- lanterna / gaseste
static Screen s_flashPrev = S_AOD;
static Screen s_findPrev = S_AOD;

static void enterFlash() {
  if (s_screen == S_FLASH) return;
  s_flashPrev = s_screen;
  go(S_FLASH);
  { bool on; uint8_t r, g, b, br; ledGetUser(&on, &r, &g, &b, &br); if (!(r | g | b)) r = g = b = 255; ledOverride(true, r, g, b); }
  if (s_oledOk) {
    display.fillScreen(WHITE_);
    display.display();
  }
}

static void exitFlash() {
  ledOverride(false, 0, 0, 0);
  go(s_flashPrev == S_FLASH ? S_AOD : s_flashPrev);   // revine la ecranul anterior
}

static void enterFind() {
  if (s_screen == S_FIND) return;
  s_findPrev = s_screen;
  go(S_FIND);
}

static void exitFind(bool notifyApp) {
  ledOverride(false, 0, 0, 0);
  go(s_findPrev == S_FIND ? S_AOD : s_findPrev);
  if (notifyApp) protocolSendFound();
}

static void drawFind() {
  bool on = ((millis() / 300UL) % 2UL) == 0;
  display.clearDisplay();
  if (on) display.fillScreen(WHITE_);
  display.setTextColor(on ? BLACK_ : WHITE_);
  display.setTextSize(2);
  display.setCursor(16, 14);
  display.print("Shard");
  display.setTextSize(1);
  display.setCursor(28, 36);
  display.print("I'm here!");
  display.setCursor(16, 54);
  display.print("Press a button");
  display.setTextColor(WHITE_);
  display.display();
  ledOverride(true, on ? 255 : 0, 0, 0);
}

// ---------------------------------------------------------------- asociere
static shardqr::ShardQR s_qr;
static uint8_t s_qrData[160];
static bool s_qrOk = false;
static bool s_pairShowPin = false;
static uint32_t s_pairResultAt = 0;
static PairState s_pairLastState = PS_IDLE;

static void enterPair() {
  s_qrOk = false;
  s_pairShowPin = false;
  s_pairResultAt = 0;
  if (bleReady()) {
    char mac[18], name[SHARD_MAX_NAME_LEN + 1];
    bleMacString(mac);
    storageGetName(name, sizeof(name));
    if (pairingBegin(mac, name)) {
      // QR nou pentru fiecare sesiune; v3, ECC L, mod octeti (53 octeti max)
      if (shardqr::sqr_getBufferSize(SHARD_QR_VERSION) <= sizeof(s_qrData))
        s_qrOk = shardqr::sqr_initText(&s_qr, s_qrData, SHARD_QR_VERSION, SQR_ECC_LOW, pairingPayload()) == 0;
    }
  }
  s_pairLastState = pairingState();
  go(S_PAIR);
}

static void drawQr() {
  // zona alba 64x64 (liniste QR) + module negre 2x2 px: 29 module x 2 = 58 px
  display.fillRect(0, 0, 64, 64, WHITE_);
  int scale = 2;
  int off = (64 - s_qr.size * scale) / 2;
  for (uint8_t y = 0; y < s_qr.size; y++)
    for (uint8_t x = 0; x < s_qr.size; x++)
      if (shardqr::sqr_getModule(&s_qr, x, y)) display.fillRect(off + x * scale, off + y * scale, scale, scale, BLACK_);
}

static const char* pairStatusShort(PairState st) {
  switch (st) {
    case PS_WAITING: return "Asteptare";
    case PS_VERIFYING: return "Verificare";
    case PS_CONFIRM: return "Confirma";
    case PS_DONE: return "Asociat!";
    case PS_EXPIRED: return "Expirat";
    case PS_CANCELLED: return "Anulat";
    case PS_FAILED: return "Blocat";
    default: return "-";
  }
}

static void drawPair() {
  PairState st = pairingState();
  char buf[24];
  display.clearDisplay();

  if (!s_qrOk && (st == PS_WAITING || st == PS_VERIFYING)) {
    header("PAIRING");
    textCentered(24, "QR/BLE error", 1);
    textCentered(40, "BACK=exit", 1);
    display.display();
    return;
  }

  if (st == PS_CONFIRM) {
    textCentered(4, "Confirm pairing?", 1);
    textCentered(18, "A phone requests", 1);
    textCentered(28, "access to Shard", 1);
    textCentered(42, "SEL=YES  BACK=NO", 1);
    snprintf(buf, sizeof(buf), "(%lus)", (unsigned long)(pairingRemainingMs() / 1000UL));
    textCentered(54, buf, 1);
  } else if (st == PS_WAITING || st == PS_VERIFYING) {
    uint32_t sec = pairingRemainingMs() / 1000UL;
    if (s_pairShowPin) {
      textCentered(4, "PAIRING PIN", 1);
      textCentered(22, pairingPin(), 3);
      snprintf(buf, sizeof(buf), "Expires %02lu:%02lu", (unsigned long)(sec / 60), (unsigned long)(sec % 60));
      textCentered(52, buf, 1);
    } else {
      drawQr();
      char name[SHARD_MAX_NAME_LEN + 1];
      storageGetName(name, sizeof(name));
      name[10] = 0;                       // 10 caractere incap in panoul din dreapta
      textAt(66, 0, name);
      textAt(66, 11, pairStatusShort(st));
      snprintf(buf, sizeof(buf), "%02lu:%02lu", (unsigned long)(sec / 60), (unsigned long)(sec % 60));
      textAt(66, 24, buf, 2);
      textAt(66, 46, "SEL=PIN");
      textAt(66, 56, "BACK=exit");
    }
  } else {
    header("PAIRING");
    const char* l1 = "Anulat";
    if (st == PS_DONE) l1 = "ASOCIAT!";
    else if (st == PS_EXPIRED) l1 = "Sesiune expirata";
    else if (st == PS_FAILED) l1 = "Prea multe incercari";
    textCentered(22, l1, 1);
    if (st == PS_DONE) textCentered(36, "Device saved", 1);
    else textCentered(40, "SEL=Retry", 1);
  }
  display.display();
}

// ---------------------------------------------------------------- sistem / setari
static void drawSysinfo() {
  char b[26];
  display.clearDisplay();
  header("SYSTEM");
  snprintf(b, sizeof(b), "%s v%s", SHARD_OS_NAME, SHARD_FW_VERSION);
  textAt(2, 11, b);
  snprintf(b, sizeof(b), "Heap: %luKB free", (unsigned long)(ESP.getFreeHeap() / 1024));
  textAt(2, 20, b);
  uint32_t up = millis() / 1000UL;
  snprintf(b, sizeof(b), "Uptime %02lu:%02lu:%02lu", (unsigned long)(up / 3600), (unsigned long)((up / 60) % 60), (unsigned long)(up % 60));
  textAt(2, 29, b);
  snprintf(b, sizeof(b), "%s %luMHz", ESP.getChipModel(), (unsigned long)ESP.getCpuFreqMHz());
  textAt(2, 38, b);
  textAt(2, 47, gState.authed ? "BT: connected" : (bleIsConnected() ? "BT: unauthenticated" : "BT: waiting"));
  snprintf(b, sizeof(b), "Paired: %d", storageTrustedCount());
  textAt(2, 56, b);
  display.display();
}

static uint8_t s_setSel = 0;
static uint32_t s_clearConfirmUntil = 0;
static char s_toast[22] = "";
static uint32_t s_toastUntil = 0;

static void toast(const char* m) {
  strlcpy(s_toast, m, sizeof(s_toast));
  s_toastUntil = millis() + 2000;
}

static void drawSettings() {
  static const char* ITEMS[6] = { "Brightness", "Time format", "Clear pairings", "Reset name", "Idle screen", "Eye mood" };
  display.clearDisplay();
  header("SETTINGS");
  uint8_t top = s_setSel < 4 ? 0 : (uint8_t)(s_setSel - 3);
  for (uint8_t i = 0; i < 4 && (top + i) < 6; i++) {
    uint8_t idx = (uint8_t)(top + i);
    int y = 13 + i * 12;
    bool sel = idx == s_setSel;
    if (sel) display.fillRect(0, y - 1, SHARD_OLED_W, 11, WHITE_);
    uint16_t col = sel ? BLACK_ : WHITE_;
    textAt(4, y + 1, ITEMS[idx], 1, col);
    char val[8] = "";
    if (idx == 0) snprintf(val, sizeof(val), "%d/4", storageBrightnessIdx() + 1);
    else if (idx == 1) strcpy(val, s_use24 ? "24h" : "12h");
    else if (idx == 4) strcpy(val, gState.aodStyle ? "Eyes" : "Clock");
    else if (idx == 5) strlcpy(val, MOOD_NAMES[gState.mood > 5 ? 0 : gState.mood], sizeof(val));
    if (val[0]) textAt(SHARD_OLED_W - 4 - (int)strlen(val) * 6, y + 1, val, 1, col);
  }
  if (millis() < s_toastUntil) {
    display.fillRect(0, 54, SHARD_OLED_W, 10, WHITE_);
    int w = (int)strlen(s_toast) * 6;
    textAt((SHARD_OLED_W - w) / 2, 55, s_toast, 1, BLACK_);
  }
  display.display();
}

// ---------------------------------------------------------------- butoane
static void onButton(const BtnEvent& e) {
  s_lastInput = millis();
  switch (s_screen) {
    case S_AOD:
      if (gState.aodStyle == 1) onEyesButton(e);
      else if (e.id == BTN_SEL && e.longPress) enterFlash();
      else if (e.id == BTN_NEXT) {
        if (storageTrustedCount() == 0 && bleReady()) enterPair();
        else go(S_MENU);
      }
      break;
    case S_EYES:
      onEyesButton(e);
      break;
    case S_MENU:
      if (e.id == BTN_NEXT) s_menuSel = e.longPress ? (uint8_t)((s_menuSel + 6) % 7) : (uint8_t)((s_menuSel + 1) % 7);
      else if (e.id == BTN_BACK) go(S_AOD);
      else if (e.id == BTN_SEL) {
        switch (s_menuSel) {
          case 0: s_notifIdx = 0; s_notifPage = 0; s_popup = false; gState.unread = 0; go(S_NOTIF); break;
          case 1: go(S_MEDIA); break;
          case 2: enterFlash(); break;
          case 3: go(S_EYES); break;
          case 4: enterPair(); break;
          case 5: go(S_SYSINFO); break;
          case 6: go(S_SETTINGS); break;
        }
      }
      break;
    case S_NOTIF:
      if (e.id == BTN_BACK) { if (s_popup) { s_popup = false; go(s_popupReturn); } else go(S_MENU); }
      else if (e.id == BTN_NEXT) { if (gState.notifCount) s_notifIdx = (uint8_t)((s_notifIdx + 1) % gState.notifCount); s_notifPage = 0; s_popup = false; }
      else if (e.id == BTN_SEL) { s_notifPage++; s_popup = false; }
      break;
    case S_MEDIA:
      if (e.id == BTN_BACK) go(S_MENU);
      else if (e.id == BTN_SEL) { protocolSendMediaCtl("toggle"); gState.mediaPos += gState.mediaPlaying ? (millis() - gState.mediaBaseMs) / 1000UL : 0; gState.mediaBaseMs = millis(); gState.mediaPlaying = !gState.mediaPlaying; }
      else if (e.id == BTN_NEXT) protocolSendMediaCtl(e.longPress ? "prev" : "next");
      break;
    case S_FLASH:
      exitFlash();
      break;
    case S_FIND:
      exitFind(true);
      break;
    case S_PAIR: {
      PairState st = pairingState();
      if (st == PS_CONFIRM) {
        if (e.id == BTN_SEL) protocolPairingDecision(true);
        else if (e.id == BTN_BACK) protocolPairingDecision(false);
      } else if (st == PS_WAITING || st == PS_VERIFYING) {
        if (e.id == BTN_SEL) s_pairShowPin = !s_pairShowPin;
        else if (e.id == BTN_BACK) { pairingCancel(); go(S_MENU); }
      } else {
        if (e.id == BTN_SEL && st != PS_DONE) enterPair();
        else go(st == PS_DONE ? S_AOD : S_MENU);
      }
      break;
    }
    case S_SYSINFO:
      if (e.id == BTN_BACK) go(S_MENU);
      break;
    case S_SETTINGS:
      if (e.id == BTN_BACK) go(S_MENU);
      else if (e.id == BTN_NEXT) s_setSel = (uint8_t)((s_setSel + 1) % 6);
      else if (e.id == BTN_SEL) {
        if (s_setSel == 0) {
          storageSetBrightnessIdx((uint8_t)((storageBrightnessIdx() + 1) % 4));
          applyContrastFor(S_SETTINGS);
        } else if (s_setSel == 1) {
          s_use24 = !s_use24;
          storageSet24h(s_use24);
        } else if (s_setSel == 2) {
          if (millis() < s_clearConfirmUntil) {
            storageClearTrusted();
            bleDeleteBonds();
            s_clearConfirmUntil = 0;
            toast("Pairings cleared");
          } else {
            s_clearConfirmUntil = millis() + 4000;
            toast("SEL again: confirm");
          }
        } else if (s_setSel == 3) {
          if (storageSetName(SHARD_DEFAULT_NAME)) {
            toast("Restarting...");
            gState.restartAtMs = millis() + 1200;
          }
        } else if (s_setSel == 4) {
          gState.aodStyle = gState.aodStyle ? 0 : 1;
          storageSetAodStyle(gState.aodStyle);
        } else {
          gState.mood = (uint8_t)((gState.mood + 1) % 6);
          storageSetMood(gState.mood);
        }
      }
      break;
  }
}

// ---------------------------------------------------------------- bucla principala UI
void uiLoop() {
  uint32_t now = millis();

  BtnEvent e;
  while (buttonsPoll(e)) onButton(e);

  // cereri venite din aplicatie
  if (gState.flashReq >= 0) {
    int8_t r = gState.flashReq;
    gState.flashReq = -1;
    if (s_screen != S_PAIR) {
      if (r == 1) enterFlash();
      else if (s_screen == S_FLASH) exitFlash();
    }
  }
  if (gState.findReq >= 0) {
    int8_t r = gState.findReq;
    gState.findReq = -1;
    if (s_screen != S_PAIR) {
      if (r == 1) enterFind();
      else if (s_screen == S_FIND) exitFind(false);
    }
  }

  // notificare noua -> popup peste AOD / ochi
  if (gState.notifSeq != s_seenSeq) {
    s_seenSeq = gState.notifSeq;
    if (s_screen == S_AOD || s_screen == S_EYES) {
      s_popupReturn = s_screen;
      s_popup = true;
      s_popupUntil = now + 6000;
      s_notifIdx = 0;
      s_notifPage = 0;
      gState.unread = 0;
      go(S_NOTIF);
    } else if (s_screen == S_NOTIF) {
      s_notifIdx = 0;
      s_notifPage = 0;
    }
  }
  if (s_screen == S_NOTIF && s_popup && (int32_t)(now - s_popupUntil) >= 0) {
    s_popup = false;
    go(s_popupReturn);
  }

  // asociere: tranzitii de stare
  if (s_screen == S_PAIR) {
    PairState st = pairingState();
    if (st != s_pairLastState) {
      s_pairLastState = st;
      if (st == PS_DONE || st == PS_EXPIRED || st == PS_CANCELLED || st == PS_FAILED) s_pairResultAt = now;
      if (st == PS_CONFIRM) setContrast(userContrast());
    }
    if (st == PS_DONE && s_pairResultAt && (now - s_pairResultAt) > 2500) go(S_AOD);
  }

  // revenire automata la AOD dupa inactivitate
  if ((s_screen == S_MENU || s_screen == S_SETTINGS || s_screen == S_SYSINFO || s_screen == S_MEDIA ||
       (s_screen == S_NOTIF && !s_popup)) && (now - s_lastInput) > 30000UL) {
    go(S_AOD);
  }

  if (gState.showReq) {
    gState.showReq = 0;
    if (s_screen == S_AOD || s_screen == S_MENU || s_screen == S_MEDIA || s_screen == S_SYSINFO || s_screen == S_SETTINGS) go(S_EYES);
  }

  if (gOpenPlayer) { gOpenPlayer = false; if (s_screen != S_PAIR) go(S_MEDIA); }

  if (!s_oledOk) return;
  if ((int32_t)(now - s_nextFrame) < 0) return;

  switch (s_screen) {
    case S_AOD:
      if (gState.aodStyle == 1 || (bleIsConnected() && gState.mediaValid && gState.mediaPlaying)) { drawEyes(); s_nextFrame = now + 20; }
      else { drawAod(); s_nextFrame = now + 250; }
      break;
    case S_EYES: drawEyes(); s_nextFrame = now + 20; break;
    case S_MENU: drawMenu(); s_nextFrame = now + 100; break;
    case S_NOTIF: drawNotif(); s_nextFrame = now + 150; break;
    case S_MEDIA: drawMedia(); s_nextFrame = now + 150; break;
    case S_FLASH: s_nextFrame = now + 1000; break;      // ecran alb static
    case S_PAIR: drawPair(); s_nextFrame = now + 200; break;
    case S_SYSINFO: drawSysinfo(); s_nextFrame = now + 500; break;
    case S_SETTINGS: drawSettings(); s_nextFrame = now + 100; break;
    case S_FIND: drawFind(); s_nextFrame = now + 100; break;
  }
}



// ===== IMPLEMENTATION: main.cpp =====
// SHARD OS - firmware ESP32-S3
#include <Arduino.h>
SET_LOOP_TASK_STACK_SIZE(16 * 1024);   // stack mai mare pentru initializarea BLE

static bool selfTestRng() {
  uint8_t a[32], b[32];
  esp_fill_random(a, sizeof(a));
  esp_fill_random(b, sizeof(b));
  return memcmp(a, b, sizeof(a)) != 0;
}

static bool selfTestHmac() {          // RFC 4231, test case 1
  uint8_t key[20]; memset(key, 0x0b, sizeof(key));
  static const uint8_t exp[32] = {
    0xb0, 0x34, 0x4c, 0x61, 0xd8, 0xdb, 0x38, 0x53, 0x5c, 0xa8, 0xaf, 0xce, 0xaf, 0x0b, 0xf1, 0x2b,
    0x88, 0x1d, 0xc2, 0x00, 0xc9, 0x83, 0x3d, 0xa7, 0x26, 0xe9, 0x37, 0x6c, 0x2e, 0x32, 0xcf, 0xf7 };
  uint8_t out[32];
  if (!hmacSha256(key, sizeof(key), (const uint8_t*)"Hi There", 8, out)) return false;
  return memcmp(out, exp, sizeof(exp)) == 0;
}

void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println();
  Serial.println("Shard v" SHARD_FW_VERSION);
  Serial.printf("[BOOT] reset_reason=%d\n", (int)esp_reset_reason());
  Serial.printf("[BOOT] SDA=%d SCL=%d BUTTON=%d\n", SHARD_PIN_SDA, SHARD_PIN_SCL, SHARD_PIN_BTN);

  buttonsInit();
  Serial.println("[BOOT] button ready");
  storageInit();
  Serial.println("[BOOT] storage ready");

  if (!uiInit()) Serial.println("[OLED] nu raspunde pe I2C - rulez fara ecran");
  else Serial.println("[BOOT] OLED ready");
  uiBootLogo();
  bootWait(1000);

  // verificari reale, fiecare avanseaza linia de progres
  uiBootStatus("", 10);
  Serial.printf("[BOOT] heap liber: %u B\n", (unsigned)ESP.getFreeHeap());

  Serial.printf("[BOOT] rng test: %s\n", selfTestRng() ? "ok" : "FAIL");
  uiBootStatus("", 24);

  Serial.printf("[BOOT] hmac-sha256 test: %s\n", selfTestHmac() ? "ok" : "FAIL");
  uiBootStatus("", 38);

  gState.mood = storageGetMood();
  gState.aodStyle = storageGetAodStyle();
  Serial.printf("[BOOT] asocieri salvate: %d, mood=%s, repaus=%s\n", storageTrustedCount(),
                MOOD_NAMES[gState.mood], gState.aodStyle ? "eyes" : "clock");
  uiBootStatus("", 52);

  ledInit();
  uiBootStatus("", 64);
  protocolInit();
  Serial.println("[BOOT] protocol ready");
  uiBootStatus("", 76);

  char name[SHARD_MAX_NAME_LEN + 1];
  storageGetName(name, sizeof(name));
  if (bleInit(name)) {
    Serial.println("[BOOT] BLE ready");
    char mac[18];
    bleMacString(mac);
    Serial.printf("[BLE] %s  %s\n", name, mac);
  } else {
    Serial.println("[BLE] initializare esuata");
  }
  uiBootStatus("", 94);

  uiBootDone();
  Serial.println("[BOOT] setup complete");
}

void loop() {
  protocolLoop();
  uiLoop();
  if (gState.restartAtMs && (int32_t)(millis() - gState.restartAtMs) >= 0) ESP.restart();
  delay(1);
}

