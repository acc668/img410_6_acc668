#ifndef RAYCAST_HPP
#define RAYCAST_HPP


#include "texture.hpp"
#include <string>


struct Vec3 
{
    double x;
    double y;
    double z;

    Vec3() : x(0), y(0), z(0) 
    {

    }

    Vec3(double x, double y, double z) : x(x), y(y), z(z) 
    {

    }
};


Vec3 vec3_add(Vec3 a, Vec3 b);
Vec3 vec3_sub(Vec3 a, Vec3 b);
Vec3 vec3_scale(Vec3 a, double s);
double vec3_dot(Vec3 a, Vec3 b);
Vec3 vec3_cross(Vec3 a, Vec3 b);
double vec3_len(Vec3 a);
Vec3 vec3_norm(Vec3 a);
Vec3 vec3_reflect(Vec3 d, Vec3 n);


struct Ray 
{
    Vec3 origin;
    Vec3 dir;
};

struct Camera 
{
    double view_width;
    double view_height;
};

struct Light 
{
    Vec3 color;
    Vec3 position;
    double radial_a2;
    double radial_a1;
    double radial_a0;
};

struct Material 
{
    Vec3 c_diff;
    Vec3 c_spec;
    Vec3 c_ambi;
    double ns;

    Material() : c_diff(0,0,0), c_spec(0,0,0), c_ambi(0,0,0), ns(20.0) 
    {

    }
};

struct Sphere 
{
    Vec3 center;
    double radius;
    Material mat;
    Texture *texture;

    Sphere() : radius(1.0), texture(NULL) 
    {

    }

    ~Sphere() 
    { 
        delete texture; 
    }

    double intersect(const Ray &ray) const;
    Vec3 normal(Vec3 p) const;
    static void uv(Vec3 n, double &u, double &v);
    Vec3 diffuse_at(Vec3 p) const;

private:
    /* Non-copyable (owns a Texture*) */
    Sphere(const Sphere &);
    Sphere &operator=(const Sphere &);
};

struct Plane 
{
    Vec3 position;
    Vec3 normal_dir;
    Material mat;
    Texture *texture;

    Plane() : texture(NULL) 
    {

    }

    ~Plane() 
    { 
        delete texture; 
    }

    double intersect(const Ray &ray) const;

    Vec3 normal(Vec3) const 
    { 
        return normal_dir; 
    }

    Vec3 diffuse_at(Vec3 p) const;

private:
    Plane(const Plane &);
    Plane &operator=(const Plane &);
};


#define MAX_SPHERES 64
#define MAX_PLANES  64
#define MAX_LIGHTS  64


struct Scene 
{
    Camera camera;

    Sphere *spheres[MAX_SPHERES];
    int num_spheres;

    Plane *planes [MAX_PLANES];
    int num_planes;

    Light lights [MAX_LIGHTS];
    int num_lights;

    Scene();
    ~Scene();
};


Scene *parse_scene(const char *filename);
Vec3 shade(Vec3 obj_diff, const Material &obj_mat, Vec3 hit, Vec3 n, const Ray &ray, const Scene &scene);
Vec3 cast_ray(const Ray &ray, const Scene &scene);
void render(int width, int height, const Scene &scene, const char *outfile);


#endif