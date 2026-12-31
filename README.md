# MLDN SDK

MLDN is a machine-learning denoiser for real-time ray-traced and path-traced frames. Your renderer passes it the noisy
colour, a G-buffer and the camera each frame; it records the denoise, and an upscale if you want one, into your command
list. A renderer that already feeds DLSS Ray Reconstruction has every input it needs.

It runs on Direct3D 12 and Vulkan, on 64-bit Windows. Shaders and models are inside the one DLL.

**Playing, not developing?** You want
[OptiScaler + MLDN](https://github.com/kd-11/OptiScaler/releases/latest), which adds MLDN to games.

## Download

This repository holds the headers, the guide and the samples. The DLL and its import library are in the SDK archive of
each [release](https://github.com/kd-11/neurotic-mldn/releases/latest), next to the same headers, guide and samples.

| Path | In this repository | In the SDK archive |
|---|---|---|
| `include/` | yes | yes |
| `docs/INTEGRATION.md` | yes | yes |
| `samples/minimal/` | yes | yes |
| `bin/nr_mldn.dll` | | yes |
| `lib/nr_mldn.lib` | | yes |

Each release is tagged here, so comparing two tags shows what changed for your integration.

## Get started

The [integration guide](docs/INTEGRATION.md) goes from loading the DLL to a denoised, upscaled frame, and has the
reference for inputs, conventions and errors.

| API | Requirement |
|---|---|
| Direct3D 12 | Shader Model 6.6 with 32-lane waves, and a direct (graphics) command list |
| Vulkan | 1.3, plus what `mldnVkGetDeviceRequirements` returns |

Tested on an AMD Radeon RX 7900 GRE and an NVIDIA GeForce RTX 3050. Other GPUs may work but are untested, so keep a
fallback for when `mldnCreateContext` fails.

## Models

| | MLDN v10 (quality, the default) | MLDN v7.5 (performance) |
|---|---|---|
| 1280x720 to 2560x1440 | 9.3 ms | 5.6 ms |
| 1524x857 to 2560x1440 | 14.3 ms | 8.6 ms |
| GPU memory at 1524x857 | 0.9 GB | 1.0 GB |

GPU time per frame for the denoise, on an RX 7900 GRE at stock clocks. FSR 4 adds about 1.6 ms. Both models are tuned
for 2x upscaling; other ratios work but were not tuned separately.

## Build the samples

[main_d3d12.c](samples/minimal/main_d3d12.c) and [main_vulkan.c](samples/minimal/main_vulkan.c) are complete programs in
C. From the folder of the extracted SDK archive, in an "x64 Native Tools Command Prompt" of Visual Studio:

```bat
cl /D_CRT_SECURE_NO_WARNINGS /DMLDN_NO_VULKAN_INCLUDE /Iinclude samples\minimal\main_d3d12.c /Fe:bin\sample_d3d12.exe ^
   /link lib\nr_mldn.lib d3d12.lib dxgi.lib dxguid.lib

cl /D_CRT_SECURE_NO_WARNINGS /Iinclude /I"%VULKAN_SDK%\Include" samples\minimal\main_vulkan.c /Fe:bin\sample_vulkan.exe ^
   /link lib\nr_mldn.lib "%VULKAN_SDK%\Lib\vulkan-1.lib"
```

Each one plays a short recorded scene, given with `--scene`. [scene.h](samples/minimal/scene.h) describes the file
format; the comment at the top of each program lists its options.

## Versions

This is an early release: a later one may change the interface (the "contract" version in `nr_mldn_contract.h`). Rebuild
against the matching headers whenever you update the DLL. Changes are listed in [CHANGELOG.md](CHANGELOG.md).

## License

MLDN is proprietary and free of charge, for personal and commercial use. In short:

- You may link your application against MLDN and sell it.
- You may use and change the sample code, and the code examples in the guide, in your own applications.
- You may not redistribute the DLL. Your users get it from the official releases.
- You may keep unmodified copies of the headers in your own repository, together with the license file.

[LICENSE.md](LICENSE.md) is the text that counts. Third-party notices: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).

## Report a problem

Open an [issue](https://github.com/kd-11/neurotic-mldn/issues) with the GPU, the driver version, the API, the render and
output resolution, the model, and what the log callback and `mldnGetLastError` said.

## Support the project

MLDN is free to use. If you would like to support its development, you can do so on
[Patreon](https://www.patreon.com/kd-11) or [Ko-fi](https://ko-fi.com/kd117).
