#ifndef IMAGE_H
#define IMAGE_H

#include <cstdio>

class Image {
protected:
    int width, height, maxval;
public:
    Image(): width(0), height(0), maxval(255) {}
    virtual ~Image() {}

    int getWidth()  const { return width; }
    int getHeight() const { return height; }
    int getMaxval() const { return maxval; }

    virtual void load(const char* filename) = 0;
    virtual void save(const char* filename) const = 0;

    virtual void loadWithMagic(FILE* f, const char* magic) = 0;
    virtual void applyFilter(const int kernel[3][3], int factor, int offset) = 0;

    virtual int*       data()       = 0;
    virtual const int* data() const = 0;

    // <-- NUEVO: setter del buffer para reasignar datos de salida
    virtual void setData(int* newbuf) = 0;
};

#endif
