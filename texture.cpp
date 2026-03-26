#include "texture.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

Texture::Texture() : width(0), height(0), data(NULL) 
{

}

Texture::~Texture() 
{
    free(data);
    data = NULL;
}

bool Texture::load(const std::string &filename) 
{
    FILE *f = fopen(filename.c_str(), "rb");
    
    if (!f) 
    {
        fprintf(stderr, "ERROR: cannot open texture file '%s'\n", filename.c_str());
        
        return false;
    }

    char magic[3];
    int  maxval;

    if (fscanf(f, "%2s %d %d %d", magic, &width, &height, &maxval) != 4 || strcmp(magic, "P6") != 0) 
    {
        fprintf(stderr, "ERROR: '%s' is not a valid P6 PPM file\n", filename.c_str());
        
        fclose(f);

        return false;
    }

    fgetc(f);

    data = (unsigned char *)malloc(width * height * 3);

    if (!data) 
    {
        fprintf(stderr, "ERROR: out of memory loading texture '%s'\n", filename.c_str());
        
        fclose(f);
        
        return false;
    }

    size_t read = fread(data, 1, width * height * 3, f);
    
    fclose(f);

    if ((int)read != width * height * 3) 
    {
        fprintf(stderr, "ERROR: short read on texture '%s'\n", filename.c_str());
        
        free(data);
        
        data = NULL;
        
        return false;
    }

    return true;
}

void Texture::sample(double u, double v, double out[3]) const 
{
    if (u < 0.0) 
    {
        u = 0.0;
    }

    if (u > 1.0) 
    {
        u = 1.0;
    }

    if (v < 0.0) 
    {
        v = 0.0;
    }

    if (v > 1.0) 
    {
        v = 1.0;
    }

    int px = (int)(u * (width  - 1));
    int py = (int)(v * (height - 1));

    if (px >= width)  
    {
        px = width  - 1;
    }

    if (py >= height) 
    {
        py = height - 1;
    }

    const unsigned char *p = (data + (py * width + px) * 3);
    
    out[0] = p[0] / 255.0;
    out[1] = p[1] / 255.0;
    out[2] = p[2] / 255.0;
}