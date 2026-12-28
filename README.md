# ser
This filter reads SER files, the uncompressed videos of astronomers, and interpolates the colours of their sensors, in YUV 4:2:0, 8 bits.

| Read | Not read |
|---|---|
| grey, RGB, BGR and Bayer (RGGB, GRBG, GBRG, BGGR) pictures, from 1 to 16 bits, in both byte orders | sensors with cyan, yellow and magenta |

The speed comes from the dates of the pictures, when it is between 1 and 240 pictures in a second;
otherwise it is 25. Light is shown as it was recorded, without a curve or a stretch: a faint object
stays faint.

The samples are identical to those of ffmpeg on the three files made for the tests (grey on 12 bits,
Bayer and RGB on 8). No file of a real camera was tried.

## Requirements

[CMake](https://cmake.org/) is used as a build system. To install it, follow
[Debian build instructions](developing_in_debian.md).

[Emscripten SDK](https://emscripten.org/) is required for building
WebAssembly artifacts. To install it, follow the
[Download and Install](https://emscripten.org/docs/getting_started/downloads.html)
guide:

```bash
cd $OPT

# Get the emsdk repo.
git clone https://github.com/emscripten-core/emsdk.git

# Enter that directory.
cd emsdk

# Download and install the latest SDK tools.
./emsdk install latest

# Make the "latest" SDK "active" for the current user. (writes ~/.emscripten file)
./emsdk activate latest
```

## Building the accessor

```bash
# Setup EMSDK and other environment variables. In practice EMSDK is set to be
# $OPT/emsdk.
source $OPT/emsdk/emsdk_env.sh

# Assuming you are in the root level of the cloned repo :
emcmake cmake .
emmake make
```

Once built, you can use and distribute ser_1.wasm with your universal tags.

## Documentation

For more details, please visit our documentation at https://bevara.com/documentation/develop/.
