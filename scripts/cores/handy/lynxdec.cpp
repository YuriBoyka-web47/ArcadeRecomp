/* SPDX-License-Identifier: GPL-3.0-only */
/* The start of every Atari Lynx game is locked with the console's key. This opens it, as the console does when it is
   switched on. It takes the place of a file of the engine that has no licence. The key is the public one: the number
   every Lynx checks its games with.

     in:   one byte (256 minus the number of blocks), then the blocks, 51 bytes each
     out:  50 bytes for each block

   A block is a number, lowest byte first. Its third power, divided by the key, leaves a number whose lowest 50 bytes
   are steps: every byte of the game is the byte before it plus the next step. */
#include <string.h>

enum { LENGTH = 51, WIDE = LENGTH + 1 };      /* (one byte more: twice the key and a block fit) */
static const unsigned char key[LENGTH] = {    /* highest byte first */
   0x35, 0xB5, 0xA3, 0x94, 0x28, 0x06, 0xD8, 0xA2,
   0x26, 0x95, 0xD7, 0x71, 0xB2, 0x3C, 0xFD, 0x56,
   0x1C, 0x4A, 0x19, 0xB6, 0xA3, 0xB0, 0x26, 0x00,
   0x36, 0x5A, 0x30, 0x6E, 0x3C, 0x4D, 0x63, 0x38,
   0x1B, 0xD4, 0x1C, 0x13, 0x64, 0x89, 0x36, 0x4C,
   0xF2, 0xBA, 0x2A, 0x58, 0xF4, 0xFE, 0xE1, 0xFD,
   0xAC, 0x7E, 0x79
};

/* numbers of WIDE bytes, lowest byte first */
static void add(unsigned char *a, const unsigned char *b)
{
   unsigned carry = 0;
   for (int i = 0; i < WIDE; i++) { carry += a[i] + b[i]; a[i] = (unsigned char)carry; carry >>= 8; }
}
static bool below(const unsigned char *a, const unsigned char *b)
{
   for (int i = WIDE - 1; i >= 0; i--) if (a[i] != b[i]) return a[i] < b[i];
   return false;
}
static void take_off(unsigned char *a, const unsigned char *b)   /* a -= b, for a that is not below b */
{
   int borrow = 0;
   for (int i = 0; i < WIDE; i++) { const int d = a[i] - b[i] - borrow; a[i] = (unsigned char)d; borrow = d < 0; }
}
/* r = a * b, divided by m: what is left over. a and b are below m. r may be a or b. */
static void times(unsigned char *r, const unsigned char *a, const unsigned char *b, const unsigned char *m)
{
   unsigned char sum[WIDE] = { 0 };
   for (int bit = WIDE * 8 - 1; bit >= 0; bit--) {
      add(sum, sum);
      while (!below(sum, m)) take_off(sum, m);
      if (b[bit >> 3] >> (bit & 7) & 1) {
         add(sum, a);
         while (!below(sum, m)) take_off(sum, m);
      }
   }
   memcpy(r, sum, WIDE);
}

void lynx_decrypt(unsigned char *result, const unsigned char *encrypted, const int length)
{
   if (length != LENGTH) return;
   unsigned char m[WIDE] = { 0 }, n[WIDE], cube[WIDE];
   for (int i = 0; i < LENGTH; i++) m[i] = key[LENGTH - 1 - i];
   const int blocks = 256 - encrypted[0];
   unsigned char last = 0;
   for (int b = 0; b < blocks; b++) {
      memset(n, 0, sizeof n);
      memcpy(n, encrypted + 1 + b * LENGTH, LENGTH);
      while (!below(n, m)) take_off(n, m);
      times(cube, n, n, m);
      times(cube, cube, n, m);
      for (int i = 0; i < LENGTH - 1; i++) { last = (unsigned char)(last + cube[i]); *result++ = last; }
   }
}
