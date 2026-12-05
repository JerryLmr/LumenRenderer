# LumenRenderer

A modular physically based rendering project in C++.

## Roadmap

- [ ] Baseline CPU path tracer
- [ ] Light field camera
- [ ] Interactive refocusing
- [ ] Volumetric scattering
- [ ] GPU path tracing with NVIDIA OptiX
- [ ] Advanced material rendering (Glints)

## Persistent light fields

Build with `cmake -S . -B build && cmake --build build` and run the render
command from `build` so the existing `../models` paths resolve:

```sh
cd build
./LumenRenderer render lightfield.bin
./LumenRenderer refocus 900 lightfield.bin focus-900.ppm
./LumenRenderer refocus 1100 lightfield.bin focus-1100.ppm
./LumenRenderer refocus 1359 lightfield.bin focus-1359.ppm
```

`render [file [width height]]` defaults to `lightfield.bin`, 784×784,
3×3 cameras, spacing 4, and 64 samples per pixel. It saves the linear RGB
light field and nine preview PPMs. For a quick execution check, use
`./LumenRenderer render lightfield.bin 128 128`.

`refocus <depth> [file] [output]` defaults to `lightfield.bin` and
`refocused.ppm`. It loads only the saved data, performs the existing
nearest-pixel Shift-and-Sum, and writes the PPM. It never constructs a scene,
builds a BVH, or invokes the path tracer, and can run from any directory.
PPMs retain the existing clamp and power-0.6 display conversion.

The binary format has a 32-byte header: eight magic bytes `LUMENLF\0`,
uint32 version (1), uint32 width, height, grid size, then float32 spacing and
FOV in degrees. All numbers are little endian. The payload is unmodified
IEEE-754 float32 RGB triples, camera-major (v then u), then row-major pixels.
The loader validates the signature, version, dimensions, finite metadata,
FOV range, nonnegative spacing, exact file length, and finite RGB values.
Payloads over 512 MiB are rejected before allocation. Files contain no
compiler-dependent struct padding.

Run CLI regression checks from the repository root:

```sh
python3 tests/test_workflow.py build/LumenRenderer
```

These check depths 900, 1100, and 1359 against an independent Shift-and-Sum
reference, distinct focus outputs, invalid depths, missing files, corrupt
headers, truncated/oversized payloads, and non-finite data.
