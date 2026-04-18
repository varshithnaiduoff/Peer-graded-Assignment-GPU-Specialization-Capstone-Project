# GPU Image Rotation with NVIDIA NPP (CUDA Capstone)

## Project Title
GPU-Accelerated Image Rotation Using NVIDIA NPP

## Overview
This project demonstrates GPU-accelerated image transformation using CUDA and the NVIDIA Performance Primitives (NPP) library. The application loads a grayscale image, performs rotation on the GPU, benchmarks rotation time over multiple iterations, and saves the output image to disk.

The capstone focus is practical GPU computing for computer vision/image preprocessing workloads. This is directly applicable to data pipelines where geometric transforms become a bottleneck on CPU.

## Why this project is interesting
- It shows how to offload a common image-processing operation to GPU hardware.
- It uses production-grade NVIDIA libraries (`NPP`) rather than a toy custom kernel.
- It highlights how command-line driven programs can scale to larger datasets in batch workflows.

## Repository Structure
- [src/imageRotationNPP.cpp](src/imageRotationNPP.cpp): Main CUDA/NPP source implementation.
- [data/](data/): Input examples (includes `Lena.png`).
- [bin/](bin/): Build output directory for executables.
- [Makefile](Makefile): Build automation.
- [run.sh](run.sh): Example run script.
- [INSTALL](INSTALL): Environment setup and install instructions.

## Requirements
- Linux (Ubuntu recommended) or WSL2
- NVIDIA GPU with CUDA support
- CUDA Toolkit (tested with CUDA 12.x style layout)
- NVIDIA NPP libraries
- CUDA Samples common headers (`helper_cuda.h`, `helper_string.h`)

## Build
From the repository root:

```bash
make
```

This produces:
- `bin/imageRotationNPP`

## Run
Default run:

```bash
./bin/imageRotationNPP
```

With command-line arguments:

```bash
./bin/imageRotationNPP --input=data/Lena.png --output=data/Lena_rotate.pgm --angle=33.5 --interp=linear --iterations=100
```

Equivalent helper script:

```bash
./run.sh
```

## Command-Line Arguments
- `--input=<path>`: Input image path.
- `--output=<path>`: Output image path.
- `--angle=<degrees>`: Rotation angle in degrees (default: `45.0`).
- `--interp=nn|linear|cubic`: NPP interpolation mode (default: `nn`).
- `--iterations=<N>`: Number of timed GPU iterations for benchmarking (default: `50`).

If `--output` is omitted, the filename is auto-generated with parameters, for example:
- `input_rotate_a45.0_nn.pgm`

## Proof of Execution Artifacts (what to include for submission)
For Coursera submission, package a zip or tar.gz with evidence such as:
- Console logs showing successful build/run.
- Input image and output rotated image.
- Any benchmark notes or screenshots from `nvidia-smi` / runtime output.

Suggested artifact filenames:
- `artifacts/build_log.txt`
- `artifacts/run_log.txt`
- `artifacts/input_Lena.png`
- `artifacts/output_Lena_rotate.pgm`

## Capstone Description (submission-ready text)
I implemented a GPU-based image rotation program using CUDA and NVIDIA NPP. The program reads an image from disk, uploads it to device memory, computes the rotation transformation on the GPU, and writes the transformed image back to disk. I selected this topic because image preprocessing is a common workload in computer vision pipelines, and GPU acceleration can significantly improve throughput when processing large batches of images.

During development, I worked through CUDA/NPP setup details, image I/O handling, and bounding-box sizing for rotated images. One key lesson was that using optimized NVIDIA libraries can reduce implementation complexity while still delivering high-performance GPU execution. This project reinforced practical skills in host/device memory flow, command-line tool design, and reproducible build/run documentation.

The resulting codebase is structured for reproducibility with a clear `Makefile`, install steps, and command-line execution. The project can be extended with interpolation options, batched processing, and timing metrics to compare CPU and GPU performance at scale.

## Project Presentation / Demonstration
Use this section in your submission page:
- Demo URL: `<add your public demo video link>`
- Repository URL: `<add your public GitHub/GitLab URL>`

## Style and Conventions
- C++ source follows consistent style with clear naming and comments.
- Build and execution are documented for reproducibility.

