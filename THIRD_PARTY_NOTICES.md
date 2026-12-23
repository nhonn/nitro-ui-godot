# Third-party notices

nitro-ui-godot is licensed under the [MIT License](LICENSE). It builds on the third-party software below.

## Godot Engine 4.8

- Source: <https://github.com/godotengine/godot>, tag `4.8-stable` with the patches in [`godot/patches/4.8-stable`](godot/patches/4.8-stable)
- License: MIT
- Used in: the prebuilt LibGodot libraries, headers and Android classes that the `godot-v*` releases contain and apps link

```
Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md).
Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

Godot includes other third-party software, such as FreeType, HarfBuzz and Mbed TLS. Its [`COPYRIGHT.txt`](https://github.com/godotengine/godot/blob/4.8-stable/COPYRIGHT.txt) lists the copyright holders and licenses. Each engine release has that file as `GODOT_COPYRIGHT.txt`.

Apps that ship the engine must include Godot's license, and the notices that its third-party software requires. See [Complying with licenses](https://docs.godotengine.org/en/4.8/about/complying_with_licenses.html).

## LibGodot patches by Migeran

- Source: <https://github.com/migeran/godot/tree/migeran_libgodot_master>, commit `a3e54bf159f20e053f32d56e46846740fef57cc5`
- Authors: Gabor Koncz, Roland Vigh and Migeran
- License: MIT, the license of the Godot fork they belong to
- Used in: patches 0001 to 0030 in [`godot/patches/4.8-stable`](godot/patches/4.8-stable), which keep their original authors. Patches 0031 and 0032 adapt them to Godot 4.8 for this project.

The patches are contributions to Godot Engine. The copyright notice and license above apply to them.
