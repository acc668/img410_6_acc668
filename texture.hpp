#ifndef TEXTURE_HPP
#define TEXTURE_HPP


#include <string>


class Texture 
{
public:
    int width;
    int height;
    unsigned char *data;

    Texture();
    ~Texture();

    bool load(const std::string &filename);
    void sample(double u, double v, double out[3]) const;

private:
    Texture(const Texture &);
    Texture &operator=(const Texture &);
};

#endif