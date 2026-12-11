/* Smoke-test helper: copy the X root window into a PPM file. */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
  Display *d = XOpenDisplay(NULL);
  Window root;
  XImage *img;
  int w, h, x, y;
  FILE *f;
  if (!d) { fprintf(stderr, "sem display\n"); return 1; }
  root = DefaultRootWindow(d);
  img = XGetImage(d, root, 0, 0, DisplayWidth(d, 0), DisplayHeight(d, 0), AllPlanes, ZPixmap);
  if (!img) { fprintf(stderr, "XGetImage falhou\n"); return 1; }
  w = img->width; h = img->height;
  f = fopen(argc > 1 ? argv[1] : "/tmp/shot.ppm", "wb");
  if (!f) return 1;
  fprintf(f, "P6\n%d %d\n255\n", w, h);
  for (y = 0; y < h; y++) {
    for (x = 0; x < w; x++) {
      unsigned long p = XGetPixel(img, x, y);
      unsigned char rgb[3] = { (unsigned char)((p >> 16) & 0xff),
                               (unsigned char)((p >> 8) & 0xff),
                               (unsigned char)(p & 0xff) };
      fwrite(rgb, 1, 3, f);
    }
  }
  fclose(f);
  XDestroyImage(img);
  XCloseDisplay(d);
  return 0;
}
