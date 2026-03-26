#include "raycast.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>


#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif


Vec3 vec3_add(Vec3 a, Vec3 b) 
{
    return Vec3((a.x + b.x), (a.y + b.y), (a.z + b.z));
}

Vec3 vec3_sub(Vec3 a, Vec3 b) 
{
    return Vec3((a.x - b.x), (a.y - b.y), (a.z - b.z));
}

Vec3 vec3_scale(Vec3 a, double s) 
{
    return Vec3((a.x * s), (a.y * s), (a.z * s));
}

double vec3_dot(Vec3 a, Vec3 b) 
{
    return ((a.x * b.x) + (a.y * b.y) + (a.z * b.z));
}

Vec3 vec3_cross(Vec3 a, Vec3 b) 
{
    return Vec3(((a.y * b.z) - (a.z * b.y)), ((a.z * b.x) - (a.x * b.z)), ((a.x * b.y) - a.y * b.x));
}

double vec3_len(Vec3 a) 
{
    return sqrt(vec3_dot(a, a));
}

Vec3 vec3_norm(Vec3 a) 
{
    double len = vec3_len(a);

    if (len < 1e-12) 
    {
        return Vec3(0, 0, 0);
    }

    return vec3_scale(a, (1.0 / len));
}

Vec3 vec3_reflect(Vec3 d, Vec3 n) 
{
    return vec3_sub(d, vec3_scale(n, (2.0 * vec3_dot(d, n))));
}

double Sphere::intersect(const Ray &ray) const 
{
    Vec3 oc = vec3_sub(ray.origin, center);
    double a = vec3_dot(ray.dir, ray.dir);
    double b = (2.0 * vec3_dot(oc, ray.dir));
    double c = (vec3_dot(oc, oc) - (radius * radius));
    double discriminant = ((b * b) - (4.0 * a * c));

    if (discriminant < 0.0) 
    {
        return -1.0;
    }

    double sq = sqrt(discriminant);
    double t0 = ((-b - sq) / (2.0 * a));
    double t1 = ((-b + sq) / (2.0 * a));
    double tmin = 1e-6;

    if (t0 > tmin) 
    {
        return t0;
    }

    if (t1 > tmin) 
    {
        return t1;
    }

    return -1.0;
}

Vec3 Sphere::normal(Vec3 p) const 
{
    return vec3_norm(vec3_sub(p, center));
}

void Sphere::uv(Vec3 n, double &u, double &v) 
{
    double phi = atan2(n.x, n.z);
    double theta = acos(n.y);

    u = 1.0 - (phi / (2.0 * M_PI) + 0.5);
    v = (theta / M_PI);
}

Vec3 Sphere::diffuse_at(Vec3 p) const 
{
    if (texture) 
    {
        Vec3 n = normal(p);
        double u;
        double v;

        uv(n, u, v);

        double rgb[3];

        texture->sample(u, v, rgb);

        return Vec3(rgb[0], rgb[1], rgb[2]);
    }

    return mat.c_diff;
}

double Plane::intersect(const Ray &ray) const 
{
    double denom = vec3_dot(normal_dir, ray.dir);

    if (fabs(denom) < 1e-12) 
    {
        return -1.0;
    }

    double t = (vec3_dot(vec3_sub(position, ray.origin), normal_dir) / denom);
    
    return ((t > 1e-6) ? t : -1.0);
}

Vec3 Plane::diffuse_at(Vec3 p) const 
{
    if (!texture) 
    {
        return mat.c_diff;
    }

    double u_raw = (p.x / (double)texture->width  + 0.5);
    double v_raw = (p.y / (double)texture->height + 0.5);
    double u = (u_raw - floor(u_raw));
    double v = (v_raw - floor(v_raw));
    double rgb[3];

    texture->sample(u, v, rgb);

    return Vec3(rgb[0], rgb[1], rgb[2]);
}

Scene::Scene() : num_spheres(0), num_planes(0), num_lights(0) 
{
    memset(spheres, 0, sizeof(spheres));
    memset(planes, 0, sizeof(planes));
}


Scene::~Scene() 
{
    for (int i = 0; i < num_spheres; i++) 
    {
        delete spheres[i];
    }

    for (int i = 0; i < num_planes;  i++) 
    {
        delete planes[i];
    }
}

static void strip_quotes(char *s) 
{
    size_t len = strlen(s);

    if ((len >= 2) && (s[0] == '"') && (s[len-1] == '"')) 
    {
        s[len-1] = '\0';
        
        memmove(s, (s + 1), (len - 1));
    }
}

Scene *parse_scene(const char *filename) 
{
    FILE *f = fopen(filename, "r");

    if (!f) 
    {
        fprintf(stderr, "ERROR: cannot open scene file '%s'\n", filename);
        
        return NULL;
    }

    Scene *scene = new Scene();
    char token[256];

    fscanf(f, "%255s", token);

    while (fscanf(f, "%255s", token) == 1) 
    {
        if (strcmp(token, "camera") == 0) 
        {
            while (fscanf(f, "%255s", token) == 1 && strcmp(token, ";") != 0) 
            {
                if (strcmp(token, "width:") == 0)
                {
                    fscanf(f, "%lf", &scene->camera.view_width);
                }

                else if (strcmp(token, "height:") == 0)
                {
                    fscanf(f, "%lf", &scene->camera.view_height);
                }
            }
        }

        else if (strcmp(token, "sphere") == 0) 
        {
            if (scene->num_spheres >= MAX_SPHERES) 
            {
                fprintf(stderr, "WARNING: max spheres reached, skipping\n");

                while (fscanf(f, "%255s", token) == 1 && strcmp(token, ";") != 0) 
                {

                }
                
                continue;
            }

            Sphere *sp = new Sphere();

            while (fscanf(f, "%255s", token) == 1 && strcmp(token, ";") != 0) 
            {
                if (strcmp(token, "position:") == 0)
                {
                    fscanf(f, "%lf %lf %lf", &sp->center.x, &sp->center.y, &sp->center.z);
                }

                else if (strcmp(token, "radius:") == 0)
                {
                    fscanf(f, "%lf", &sp->radius);
                }

                else if (strcmp(token, "c_diff:") == 0)
                {
                    fscanf(f, "%lf %lf %lf", &sp->mat.c_diff.x, &sp->mat.c_diff.y, &sp->mat.c_diff.z);
                }

                else if (strcmp(token, "c_spec:") == 0)
                {
                    fscanf(f, "%lf %lf %lf", &sp->mat.c_spec.x, &sp->mat.c_spec.y, &sp->mat.c_spec.z);
                }

                else if (strcmp(token, "c_ambi:") == 0)
                {
                    fscanf(f, "%lf %lf %lf", &sp->mat.c_ambi.x, &sp->mat.c_ambi.y, &sp->mat.c_ambi.z);
                }

                else if (strcmp(token, "ns:") == 0)
                {
                    fscanf(f, "%lf", &sp->mat.ns);
                }

                else if (strcmp(token, "texture:") == 0) 
                {
                    char fname[65];

                    fscanf(f, "%64s", fname);

                    strip_quotes(fname);

                    sp->texture = new Texture();

                    if (!sp->texture->load(fname)) 
                    {
                        delete sp->texture;

                        sp->texture = NULL;
                    }
                }
            }

            scene->spheres[scene->num_spheres++] = sp;
        }

        else if (strcmp(token, "plane") == 0) 
        {
            if (scene->num_planes >= MAX_PLANES) 
            {
                fprintf(stderr, "WARNING: max planes reached, skipping\n");
                
                while (fscanf(f, "%255s", token) == 1 && strcmp(token, ";") != 0) 
                {

                }
                
                continue;
            }

            Plane *pl = new Plane();

            while (fscanf(f, "%255s", token) == 1 && strcmp(token, ";") != 0) 
            {
                if (strcmp(token, "position:") == 0)
                {
                    fscanf(f, "%lf %lf %lf", &pl->position.x, &pl->position.y, &pl->position.z);
                }

                else if (strcmp(token, "normal:") == 0) 
                {
                    fscanf(f, "%lf %lf %lf", &pl->normal_dir.x, &pl->normal_dir.y, &pl->normal_dir.z);

                    pl->normal_dir = vec3_norm(pl->normal_dir);
                }

                else if (strcmp(token, "c_diff:") == 0)
                {
                    fscanf(f, "%lf %lf %lf", &pl->mat.c_diff.x, &pl->mat.c_diff.y, &pl->mat.c_diff.z);
                }

                else if (strcmp(token, "c_spec:") == 0)
                {
                    fscanf(f, "%lf %lf %lf", &pl->mat.c_spec.x, &pl->mat.c_spec.y, &pl->mat.c_spec.z);
                }

                else if (strcmp(token, "c_ambi:") == 0)
                {
                    fscanf(f, "%lf %lf %lf", &pl->mat.c_ambi.x, &pl->mat.c_ambi.y, &pl->mat.c_ambi.z);
                }
                
                else if (strcmp(token, "ns:") == 0)
                {
                    fscanf(f, "%lf", &pl->mat.ns);
                }

                /* Load optional texture for the plane */
                else if (strcmp(token, "texture:") == 0)
                {
                    char fname[65];

                    fscanf(f, "%64s", fname);

                    strip_quotes(fname);

                    pl->texture = new Texture();

                    if (!pl->texture->load(fname))
                    {
                        delete pl->texture;

                        pl->texture = NULL;
                    }
                }
            }

            scene->planes[scene->num_planes++] = pl;
        }

        else if (strcmp(token, "light") == 0) 
        {
            if (scene->num_lights >= MAX_LIGHTS) 
            {
                fprintf(stderr, "WARNING: max lights reached, skipping\n");
                
                while (fscanf(f, "%255s", token) == 1 && strcmp(token, ";") != 0) 
                {

                }
                
                continue;
            }

            Light &lt = scene->lights[scene->num_lights];

            while (fscanf(f, "%255s", token) == 1 && strcmp(token, ";") != 0) 
            {
                if (strcmp(token, "color:") == 0)
                {
                    fscanf(f, "%lf %lf %lf", &lt.color.x, &lt.color.y, &lt.color.z);
                }

                else if (strcmp(token, "position:") == 0)
                {
                    fscanf(f, "%lf %lf %lf", &lt.position.x, &lt.position.y, &lt.position.z);
                }

                else if (strcmp(token, "radial_a2:") == 0)
                {
                    fscanf(f, "%lf", &lt.radial_a2);
                }

                else if (strcmp(token, "radial_a1:") == 0)
                {
                    fscanf(f, "%lf", &lt.radial_a1);
                }

                else if (strcmp(token, "radial_a0:") == 0)
                {
                    fscanf(f, "%lf", &lt.radial_a0);
                }
            }

            scene->num_lights++;
        }

        else if (strcmp(token, "end") == 0) 
        {
            break;
        }
    }

    fclose(f);

    return scene;
}


static double clamp01(double x) 
{
    return x < 0.0 ? 0.0 : (x > 1.0 ? 1.0 : x);
}


Vec3 shade(Vec3 obj_diff, const Material &mat, Vec3 hit, Vec3 n, const Ray &ray, const Scene &scene)
{
    Vec3 color = Vec3(mat.c_ambi.x * obj_diff.x, mat.c_ambi.y * obj_diff.y, mat.c_ambi.z * obj_diff.z);
    Vec3 view_dir = vec3_norm(vec3_scale(ray.dir, -1.0));

    for (int i = 0; i < scene.num_lights; i++) 
    {
        const Light &light = scene.lights[i];
        Vec3 L_vec = vec3_sub(light.position, hit);
        double dist = vec3_len(L_vec);
        Vec3 L = vec3_norm(L_vec);

        /* Shadow check — cast a ray from the hit point toward the light.
           Offset the origin slightly along the normal to avoid
           self-intersection with the surface we just hit. */
        Ray shadow_ray;
        shadow_ray.origin = vec3_add(hit, vec3_scale(n, 1e-4));
        shadow_ray.dir = L;

        bool in_shadow = false;

        for (int j = 0; j < scene.num_spheres && !in_shadow; j++) 
        {
            double t = scene.spheres[j]->intersect(shadow_ray);

            if (t > 1e-4 && t < dist) 
            {
                in_shadow = true;
            }
        }

        for (int j = 0; j < scene.num_planes && !in_shadow; j++) 
        {
            double t = scene.planes[j]->intersect(shadow_ray);

            if (t > 1e-4 && t < dist) 
            {
                in_shadow = true;
            }
        }

        /* Skip diffuse and specular contributions for this light
           if the hit point is in shadow */
        if (in_shadow) 
        {
            continue;
        }

        double fatt = (1.0 / (light.radial_a2 * dist * dist + light.radial_a1 * dist + light.radial_a0));
        
        if (fatt > 1.0) 
        {
            fatt = 1.0;
        }

        double NdotL = clamp01(vec3_dot(n, L));

        color.x += fatt * light.color.x * obj_diff.x * NdotL;
        color.y += fatt * light.color.y * obj_diff.y * NdotL;
        color.z += fatt * light.color.z * obj_diff.z * NdotL;

        Vec3 R = vec3_reflect(vec3_scale(L, -1.0), n);
        double RdotV = clamp01(vec3_dot(R, view_dir));
        double spec = pow(RdotV, mat.ns);

        color.x += fatt * light.color.x * mat.c_spec.x * spec;
        color.y += fatt * light.color.y * mat.c_spec.y * spec;
        color.z += fatt * light.color.z * mat.c_spec.z * spec;
    }

    return color;
}


Vec3 cast_ray(const Ray &ray, const Scene &scene) 
{
    double t_min = 1e30;
    int hit_type = 0;
    int hit_idx = -1;

    for (int i = 0; i < scene.num_spheres; i++) 
    {
        double t = scene.spheres[i]->intersect(ray);

        if (t > 0.0 && t < t_min) 
        {
            t_min = t;
            hit_type = 1;
            hit_idx = i;
        }
    }

    for (int i = 0; i < scene.num_planes; i++) 
    {
        double t = scene.planes[i]->intersect(ray);

        if (t > 0.0 && t < t_min) 
        {
            t_min = t;
            hit_type = 2;
            hit_idx = i;
        }
    }

    if (hit_type == 0) 
    {
        return Vec3(0,0,0);
    }

    Vec3 hit_pos = vec3_add(ray.origin, vec3_scale(ray.dir, t_min));

    if (hit_type == 1) 
    {
        const Sphere *sp = scene.spheres[hit_idx];
        Vec3 n = sp->normal(hit_pos);
        Vec3 obj_diff = sp->diffuse_at(hit_pos);
        
        return shade(obj_diff, sp->mat, hit_pos, n, ray, scene);
    } 
    
    else 
    {
        const Plane *pl = scene.planes[hit_idx];
        Vec3 n = pl->normal(hit_pos);
        Vec3 obj_diff = pl->diffuse_at(hit_pos);
        
        return shade(obj_diff, pl->mat, hit_pos, n, ray, scene);
    }
}

void render(int width, int height, const Scene &scene, const char *outfile)
{
    FILE *f = fopen(outfile, "wb");

    if (!f) 
    {
        fprintf(stderr, "ERROR: cannot open output file '%s'\n", outfile);
        
        return;
    }

    fprintf(f, "P6\n%d %d\n255\n", width, height);

    double half_w = scene.camera.view_width  / 2.0;
    double half_h = scene.camera.view_height / 2.0;

    for (int row = 0; row < height; row++) 
    {
        for (int col = 0; col < width; col++) 
        {
            double px = half_w * (2.0 * (col + 0.5) / width  - 1.0);
            double py = -half_h * (2.0 * (row + 0.5) / height - 1.0);

            Ray ray;
            ray.origin = Vec3(0, 0, 0);
            ray.dir = vec3_norm(Vec3(px, py, -1.0));

            Vec3 color = cast_ray(ray, scene);
            unsigned char r = (unsigned char)(clamp01(color.x) * 255.0);
            unsigned char g = (unsigned char)(clamp01(color.y) * 255.0);
            unsigned char b = (unsigned char)(clamp01(color.z) * 255.0);

            fputc(r, f);
            fputc(g, f);
            fputc(b, f);
        }
    }

    fclose(f);
}


int main(int argc, char *argv[]) 
{
    if (argc != 5) 
    {
        fprintf(stderr, "Usage: %s width height input.scene output.ppm\n", argv[0]);
        
        return 1;
    }

    int img_width = atoi(argv[1]);
    int img_height = atoi(argv[2]);
    const char *scene_file = argv[3];
    const char *output_file = argv[4];

    if (img_width <= 0 || img_height <= 0) 
    {
        fprintf(stderr, "ERROR: width and height must be positive integers\n");
        
        return 1;
    }

    Scene *scene = parse_scene(scene_file);

    if (!scene) 
    {
        return 1;
    }

    render(img_width, img_height, *scene, output_file);
    
    printf("Rendered %dx%d image to '%s'\n", img_width, img_height, output_file);

    delete scene;

    return 0;
}