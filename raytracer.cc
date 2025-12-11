#include "math.h"
#include "geometry.h"
#include <iostream>
#include <vector>
#include <algorithm>
#include <fstream>
#include <limits>
#include <cmath>

// Alias-Typen für 3D-Vektoren, Strahlen, Kugeln und Dreiecke
using Vec3 = Vector<float, 3u>;
using Ray3df = Ray<float, 3u>;
using Sphere3df = Sphere<float, 3u>;
using Triangle3df = Triangle<float, 3u>;

// RGB Farbe als 3D-Vektor

class Color {
public:
    Color() : rgb(Vec3{0.0f,0.0f,0.0f}) {}
    Color(float r, float g, float b) : rgb(Vec3{r,g,b}) {}
    Color(const Vec3& v) : rgb(v) {}

    float r() const { return rgb[0]; }
    float g() const { return rgb[1]; }
    float b() const { return rgb[2]; }

    const Vec3& vec() const { return rgb; }

    Color operator+(const Color& other) const {
        return Color(rgb + other.rgb);
    }

    Color operator*(float s) const {
        return Color( s * rgb );
    }

    Color operator*(const Color& other) const {
        return Color(
            Vec3{ rgb[0]*other.rgb[0],
                  rgb[1]*other.rgb[1],
                  rgb[2]*other.rgb[2] }
        );
    }

private:
    Vec3 rgb;
};

// Pixel-Buffer und PPM-Ausgabe

class Screen {
public:
    Screen(int width, int height)
        : width(width), height(height),
          pixels(width * height, Color(0,0,0)) {}

    void set_pixel(int x, int y, const Color& c) {
        pixels[y * width + x] = c;
    }

    void write_ppm(const std::string& filename) const {
        std::ofstream file(filename);
        file << "P3\n" << width << " " << height << "\n255\n";

        for (const auto& c : pixels) {
            float rr = std::clamp(c.r(), 0.0f, 1.0f);
            float gg = std::clamp(c.g(), 0.0f, 1.0f);
            float bb = std::clamp(c.b(), 0.0f, 1.0f);
            file << int(rr*255) << " " << int(gg*255) << " " << int(bb*255) << "\n";
        }
    }

private:
    int width, height;
    std::vector<Color> pixels;
};

//Erzeugt strahlen für Pixel

class Camera {
public:
    Camera(const Vec3& eye,
           const Vec3& look_at,
           const Vec3& up,
           float d,
           float l, float r,
           float b, float t,
           int nx, int ny)
        : eye(eye), u(Vec3{0,0,0}), v(Vec3{0,0,0}), w(Vec3{0,0,0}),
          d(d), l(l), r(r), b(b), t(t), nx(nx), ny(ny)
    {
        w = eye - look_at;
        w.normalize();
        u = up.cross_product(w);
        u.normalize();
        v = w.cross_product(u);
    }

    Ray3df get_ray(int i, int j) const {
        float pu = l + (r - l)*((i + 0.5f)/nx);
        float pv = b + (t - b)*((j + 0.5f)/ny);
        Vec3 direction = (-d)*w + pu*u + pv*v;
        direction.normalize();
        return Ray3df{eye, direction};
    }

private:
    Vec3 eye, u, v, w;
    float d, l, r, b, t;
    int nx, ny;
};

// Enthält ambient, diffuse, Relflektion und Brechung

class Material {
public:
    Material(const Color& ambient, const Color& diffuse,
             float reflection = 0.0f, float refraction = 0.0f)
        : ambient(ambient), diffuse(diffuse),
          reflection(reflection), refraction(refraction) {}

    Vec3 get_ambient() const { return ambient.vec(); }
    Vec3 get_diffuse() const { return diffuse.vec(); }

    float get_reflection() const { return reflection; }
    float get_refraction() const { return refraction; }

private:
    Color ambient;
    Color diffuse;
    float reflection;
    float refraction;
};

// Hüllklasse für Sphere oder Triangle

class Object {
public:
    Object(const Sphere3df& s, const Material& m)
      : is_sphere(true), sphere(s), triangle(Vec3{0,0,0},Vec3{0,0,0},Vec3{0,0,0}), mat(m) {}

    Object(const Triangle3df& tri, const Material& m)
      : is_sphere(false), sphere(Vec3{0,0,0},0.0f), triangle(tri), mat(m) {}

    bool isSphere() const { return is_sphere; }
    const Sphere3df& get_sphere() const { return sphere; }
    const Triangle3df& get_triangle() const { return triangle; }
    const Material& get_material() const { return mat; }

private:
    bool is_sphere;
    Sphere3df sphere;
    Triangle3df triangle;
    Material mat;
};

// Verschiedene Materialdefinitionen

Material matteBlack(Color(0,0,0), Color(0.01f,0.01f,0.01f));
Material matteRed(Color(0.1f,0,0), Color(0.8f,0,0));
Material matteGreen(Color(0,0.1f,0), Color(0,0.8f,0));
Material reflectiveWhite(Color(0.1f,0.1f,0.1f), Color(0.9f,0.9f,0.9f), 0.8f);
Material glass(Color(0.05f,0.05f,0.05f), Color(0,0,0), 0.1f, 0.9f);
Material matteWhite(Color(0.1f,0.1f,0.1f), Color(0.9f,0.9f,0.9f));

// Hilfsstruktur für Trefferinformationen

struct HitContext {
    const Object* object = nullptr;
    Vec3 intersection = Vec3{0,0,0};
    Vec3 normal = Vec3{0,0,0};
    float t = 0.0f;
};

// Lichtquelle

struct Light { Vec3 position; Vec3 color; float intensity; };

// enthält objekte und lichtquellen

class Scene {
public:
    void add_object(const Object& o) { objects.push_back(o); }
    void add_light(const Vec3& pos, const Vec3& color = Vec3{1.0f,1.0f,1.0f}, float intensity = 1.0f) {
        lights.push_back(Light{pos, color, intensity});
    }
    const std::vector<Light>& get_lights() const { return lights; }

    HitContext find_nearest_object(const Ray3df& ray, const Object* ignore=nullptr) const {
    HitContext hit;
    float closest = std::numeric_limits<float>::max();

    for (const auto& obj : objects) {
        if(&obj == ignore) continue;

        Intersection_Context<float,3> ctx;
        bool inter = false;
        if (obj.isSphere()) {
            inter = obj.get_sphere().intersects(ray, ctx);
        } else {
            inter = obj.get_triangle().intersects(ray, ctx);
        }
        if (inter && ctx.t > 1e-4f && ctx.t < closest) {
            closest = ctx.t;
            hit.object = &obj;
            hit.intersection = ctx.intersection;
            hit.normal = ctx.normal;
            hit.normal.normalize();
            hit.t = ctx.t;
        }
    }
    return hit;
}

private:
    std::vector<Object> objects;
    std::vector<Light> lights;
};

//diffuses Shading

Vec3 lambertian_shading(const HitContext& hit, const Scene& scene) {
    const Vec3& P = hit.intersection;
    const Vec3& N = hit.normal;
    const Material& mat = hit.object->get_material();
    const auto& lights = scene.get_lights();

    Vec3 color = mat.get_ambient();

    const Vec3 scene_ambient = Vec3{0.25f,0.25f,0.25f};
    color = color + Vec3{
        scene_ambient[0] * mat.get_diffuse()[0],
        scene_ambient[1] * mat.get_diffuse()[1],
        scene_ambient[2] * mat.get_diffuse()[2]
    };

    Vec3 diffuse_sum{0,0,0};

    for(const Light& light : lights) {
        Vec3 L = light.position - P;
        float dist = L.length();
        L.normalize();

        Ray3df shadow_ray{ P + 1e-4f * N, L };
        HitContext shadow = scene.find_nearest_object(shadow_ray, hit.object);

        if(!shadow.object || shadow.t >= dist) {
            float NdotL = std::max(0.0f, N*L);
            float attenuation = 1.0f / (1.0f + 0.05f * dist * dist);
            diffuse_sum = diffuse_sum + (NdotL * light.intensity * attenuation) * light.color;
        }
    }

    Vec3 diffuse_color{
        diffuse_sum[0] * mat.get_diffuse()[0],
        diffuse_sum[1] * mat.get_diffuse()[1],
        diffuse_sum[2] * mat.get_diffuse()[2]
    };

    color = color + diffuse_color;

    for(int i=0;i<3;i++)
        color[i] = std::clamp(color[i],0.0f,1.0f);

    return color;
}

// rekursive Strahlenverfolgung

Vec3 trace_ray(const Ray3df& ray, const Scene& scene, int depth) {
    if (depth <= 0) return Vec3{0,0,0};

    HitContext hit = scene.find_nearest_object(ray);
    if (!hit.object) {
        float t = 0.5f*(ray.direction[1] + 1.0f);
        return (1.0f - t)*Vec3{1,1,1} + t*Vec3{0.5f,0.7f,1.0f};
    }

    Vec3 color = lambertian_shading(hit, scene);
    const Material& mat = hit.object->get_material();

    if (mat.get_reflection() > 0.0f) {
        Vec3 R = ray.direction.get_reflective(hit.normal);
        Ray3df rr{ hit.intersection + 1e-4f * hit.normal, R };
        color = color + mat.get_reflection() * trace_ray(rr, scene, depth-1);
    }

    if (mat.get_refraction() > 0.0f) {
        float eta = 1.0f / 1.5f;
        Vec3 n = hit.normal;
        if (ray.direction * n > 0) n = (-1.0f) * n;

        Vec3 T = Vec3{0,0,0};
        if (refract(eta, n, ray.direction, T)) {
            T.normalize();
            Ray3df tr{ hit.intersection - (1e-4f * n), T };
            color = color + mat.get_refraction() * trace_ray(tr, scene, depth-1);
        }
    }

    return color;
}

// Rechteck als zwei Dreiecke

void add_rectangle_as_two_triangles(Scene& scene, const Vec3& v0, const Vec3& v1, const Vec3& v2, const Vec3& v3, const Material& m) {
    Triangle3df t1(v0, v1, v2);
    Triangle3df t2(v0, v2, v3);
    scene.add_object(Object(t1, m));
    scene.add_object(Object(t2, m));
}

// Cornell Box rendern

int main() {
    const int WIDTH=800, HEIGHT=600;
    Screen screen(WIDTH, HEIGHT);

    Camera camera(Vec3{0,0,5}, Vec3{0,0,0}, Vec3{0,1,0}, 1.0f, -1.0f,1.0f,-0.75f,0.75f, WIDTH, HEIGHT);
    Scene scene;
    const float room=3.0f;

    add_rectangle_as_two_triangles(scene,
        Vec3{-room,-room,-room}, Vec3{room,-room,-room}, Vec3{room,room,-room}, Vec3{-room,room,-room}, matteWhite);

    add_rectangle_as_two_triangles(scene,
        Vec3{-room,-room,-room}, Vec3{room,-room,-room}, Vec3{room,-room,room}, Vec3{-room,-room,room}, matteWhite);

    add_rectangle_as_two_triangles(scene,
        Vec3{-room,room,room}, Vec3{room,room,room}, Vec3{room,room,-room}, Vec3{-room,room,-room}, matteWhite);

    add_rectangle_as_two_triangles(scene, Vec3{-room,-room,room}, Vec3{-room,-room,-room}, Vec3{-room,room,-room}, Vec3{-room,room,room}, matteRed);
    add_rectangle_as_two_triangles(scene, Vec3{room,-room,-room}, Vec3{room,-room,room}, Vec3{room,room,room}, Vec3{room,room,-room}, matteGreen);

    scene.add_object(Object(Sphere3df(Vec3{-0.5f,-1.0f,0.5f},0.5f), matteRed));
    scene.add_object(Object(Sphere3df(Vec3{0.5f,-1.0f,-0.5f},0.5f), reflectiveWhite));
    scene.add_object(Object(Sphere3df(Vec3{0.0f,-0.5f,0.0f},0.5f), glass));

    scene.add_light(Vec3{0.0f, 2.8f, 0.0f}, Vec3{1.0f,1.0f,1.0f}, 1.0f);
    scene.add_light(Vec3{-1.0f, 2.8f, 1.0f}, Vec3{1.0f,1.0f,1.0f}, 1.0f);

    for(int y=0; y<HEIGHT; ++y){
        for(int x=0; x<WIDTH; ++x){
            Ray3df ray = camera.get_ray(x,y);
            Vec3 col = trace_ray(ray, scene, 4);
            screen.set_pixel(x,y, Color(col));
        }
    }

    screen.write_ppm("cornell_box.ppm");
    std::cout << "Cornell Box rendered to cornell_box.ppm\n";
    return 0;
}