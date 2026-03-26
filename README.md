# Project #6: Texturing

A ray caster that renders 3D scenes with sphere and plane primitives, Phong shading, shadows, and texture mapping.

# Authors

Alexandra Curry — acc668@nau.edu

# Usage

Build the program with:

```
make
```

Run the program with:

```
raycast width height input.scene output.ppm
```

- `width` and `height` are the dimensions in pixels of the output image
- `input.scene` is the scene description file
- `output.ppm` is the output image file in PPM (P6) format

Example scene file:

```
img410scene
camera width: 2 height: 2;
sphere texture: "earth.ppm" c_spec: 1 1 1 position: 0 1 -5 radius: 2;
plane c_diff: 0.3 0.3 0.3 position: 0 -1 0 normal: 0 1 0;
light color: 1 1 1 radial_a2: 0 radial_a1: 0 radial_a0: 1 position: 10 10 3;
end
```

# Known Issues

None known.