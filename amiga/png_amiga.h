#pragma once
/* the picture as red, green, blue bytes (free it), or NULL when it can't be read */
unsigned char *am_png(const unsigned char *file, long size, int *w, int *h);
/* unpacks raw deflate; the number of bytes, or -1 */
long am_inflate(const unsigned char *p, long n, unsigned char *out, long room);
