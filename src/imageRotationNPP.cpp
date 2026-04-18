/* Copyright (c) 2019, NVIDIA CORPORATION. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *  * Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *  * Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *  * Neither the name of NVIDIA CORPORATION nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#if defined(WIN32) || defined(_WIN32) || defined(WIN64) || defined(_WIN64)
#define WINDOWS_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#pragma warning(disable : 4819)
#endif

#include <Exceptions.h>
#include <ImageIO.h>
#include <ImagesCPU.h>
#include <ImagesNPP.h>

#include <string.h>
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>

#include <cuda_runtime.h>
#include <npp.h>

#include <helper_cuda.h>
#include <helper_string.h>

bool printfNPPinfo(int argc, char *argv[])
{
    const NppLibraryVersion *libVer = nppGetLibVersion();

    printf("NPP Library Version %d.%d.%d\n", libVer->major, libVer->minor,
           libVer->build);

    int driverVersion, runtimeVersion;
    cudaDriverGetVersion(&driverVersion);
    cudaRuntimeGetVersion(&runtimeVersion);

    printf("  CUDA Driver  Version: %d.%d\n", driverVersion / 1000,
           (driverVersion % 100) / 10);
    printf("  CUDA Runtime Version: %d.%d\n", runtimeVersion / 1000,
           (runtimeVersion % 100) / 10);

    // Min spec is SM 1.0 devices
    bool bVal = checkCudaCapabilities(1, 0);
    return bVal;
}

struct ProgramOptions
{
    std::string input_path;
    std::string output_path;
    double angle_degrees = 45.0;
    int interpolation_mode = NPPI_INTER_NN;
    std::string interpolation_name = "nn";
    int iterations = 50;
};

static bool startsWith(const std::string &value, const std::string &prefix)
{
    return value.rfind(prefix, 0) == 0;
}

static bool parseInt(const std::string &text, int *out)
{
    std::istringstream iss(text);
    int v;
    iss >> v;
    if (iss.fail() || !iss.eof())
    {
        return false;
    }
    *out = v;
    return true;
}

static bool parseDouble(const std::string &text, double *out)
{
    std::istringstream iss(text);
    double v;
    iss >> v;
    if (iss.fail() || !iss.eof())
    {
        return false;
    }
    *out = v;
    return true;
}

static bool parseInterpolation(const std::string &value, int *mode, std::string *name)
{
    if (value == "nn" || value == "nearest")
    {
        *mode = NPPI_INTER_NN;
        *name = "nn";
        return true;
    }
    if (value == "linear" || value == "bilinear")
    {
        *mode = NPPI_INTER_LINEAR;
        *name = "linear";
        return true;
    }
    if (value == "cubic")
    {
        *mode = NPPI_INTER_CUBIC;
        *name = "cubic";
        return true;
    }
    return false;
}

static void printUsage(const char *program)
{
    std::cout << "Usage: " << program << " [--input=<file>] [--output=<file>] [--angle=<degrees>]"
              << " [--interp=nn|linear|cubic] [--iterations=<N>]" << std::endl;
}

static bool parseCustomArgs(int argc, char *argv[], ProgramOptions *options)
{
    for (int i = 1; i < argc; ++i)
    {
        const std::string arg(argv[i]);

        if (arg == "--help" || arg == "-h")
        {
            printUsage(argv[0]);
            return false;
        }

        if (startsWith(arg, "--angle="))
        {
            const std::string value = arg.substr(strlen("--angle="));
            if (!parseDouble(value, &options->angle_degrees))
            {
                std::cerr << "Invalid --angle value: " << value << std::endl;
                return false;
            }
            continue;
        }

        if (startsWith(arg, "--interp="))
        {
            const std::string value = arg.substr(strlen("--interp="));
            if (!parseInterpolation(value, &options->interpolation_mode,
                                    &options->interpolation_name))
            {
                std::cerr << "Invalid --interp value: " << value
                          << " (expected nn|linear|cubic)" << std::endl;
                return false;
            }
            continue;
        }

        if (startsWith(arg, "--iterations="))
        {
            const std::string value = arg.substr(strlen("--iterations="));
            if (!parseInt(value, &options->iterations) || options->iterations < 1)
            {
                std::cerr << "Invalid --iterations value: " << value
                          << " (must be >= 1)" << std::endl;
                return false;
            }
            continue;
        }
    }
    return true;
}

static std::string defaultOutputName(const std::string &input_filename,
                                     double angle,
                                     const std::string &interp_name)
{
    std::string result = input_filename;
    std::string::size_type dot = result.rfind('.');
    if (dot != std::string::npos)
    {
        result = result.substr(0, dot);
    }

    std::ostringstream oss;
    oss << result << "_rotate_a" << std::fixed << std::setprecision(1) << angle
        << "_" << interp_name << ".pgm";
    return oss.str();
}

int main(int argc, char *argv[])
{
    printf("%s Starting...\n\n", argv[0]);

    try
    {
        ProgramOptions options;
        std::string sFilename;
        char *filePath;

        findCudaDevice(argc, (const char **)argv);

        if (printfNPPinfo(argc, argv) == false)
        {
            exit(EXIT_SUCCESS);
        }

        if (checkCmdLineFlag(argc, (const char **)argv, "input"))
        {
            getCmdLineArgumentString(argc, (const char **)argv, "input", &filePath);
        }
        else
        {
            filePath = sdkFindFilePath("Lena.pgm", argv[0]);
        }

        if (filePath)
        {
            sFilename = filePath;
        }
        else
        {
            sFilename = "Lena.pgm";
        }

        options.input_path = sFilename;

        if (!parseCustomArgs(argc, argv, &options))
        {
            return EXIT_FAILURE;
        }

        sFilename = options.input_path;

        // if we specify the filename at the command line, then we only test
        // sFilename[0].
        int file_errors = 0;
        std::ifstream infile(sFilename.data(), std::ifstream::in);

        if (infile.good())
        {
            std::cout << "nppiRotate opened: <" << sFilename.data()
                      << "> successfully!" << std::endl;
            file_errors = 0;
            infile.close();
        }
        else
        {
            std::cout << "nppiRotate unable to open: <" << sFilename.data() << ">"
                      << std::endl;
            file_errors++;
            infile.close();
        }

        if (file_errors > 0)
        {
            exit(EXIT_FAILURE);
        }

        std::string sResultFilename = defaultOutputName(
            sFilename, options.angle_degrees, options.interpolation_name);

        if (checkCmdLineFlag(argc, (const char **)argv, "output"))
        {
            char *outputFilePath;
            getCmdLineArgumentString(argc, (const char **)argv, "output",
                                     &outputFilePath);
            sResultFilename = outputFilePath;
        }

        options.output_path = sResultFilename;

        std::cout << "Rotation angle: " << options.angle_degrees << " degrees" << std::endl;
        std::cout << "Interpolation: " << options.interpolation_name << std::endl;
        std::cout << "Iterations: " << options.iterations << std::endl;

        // declare a host image object for an 8-bit grayscale image
        npp::ImageCPU_8u_C1 oHostSrc;
        // load gray-scale image from disk
        npp::loadImage(sFilename, oHostSrc);
        // declare a device image and copy construct from the host image,
        // i.e. upload host to device
        npp::ImageNPP_8u_C1 oDeviceSrc(oHostSrc);

        // create struct with the ROI size
        NppiSize oSrcSize = {(int)oDeviceSrc.width(), (int)oDeviceSrc.height()};
        NppiPoint oSrcOffset = {0, 0};
        NppiSize oSizeROI = {(int)oDeviceSrc.width(), (int)oDeviceSrc.height()};
        (void)oSizeROI;

        // Calculate the bounding box of the rotated image
        NppiRect oBoundingBox;
        NPP_CHECK_NPP(nppiGetRotateBound(oSrcSize, options.angle_degrees,
                         &oBoundingBox));

        // allocate device image for the rotated image
        npp::ImageNPP_8u_C1 oDeviceDst(oBoundingBox.width, oBoundingBox.height);

        // Set the rotation point (center of the image)
        NppiPoint oRotationCenter = {(int)(oSrcSize.width / 2), (int)(oSrcSize.height / 2)};

        // Benchmark GPU rotation and keep last output in oDeviceDst.
        cudaEvent_t start_event;
        cudaEvent_t stop_event;
        checkCudaErrors(cudaEventCreate(&start_event));
        checkCudaErrors(cudaEventCreate(&stop_event));

        checkCudaErrors(cudaEventRecord(start_event));
        for (int i = 0; i < options.iterations; ++i)
        {
            NPP_CHECK_NPP(nppiRotate_8u_C1R(
                oDeviceSrc.data(), oSrcSize, oDeviceSrc.pitch(), oSrcOffset,
                oDeviceDst.data(), oDeviceDst.pitch(), oBoundingBox,
                options.angle_degrees, oRotationCenter,
                (NppiInterpolationMode)options.interpolation_mode));
        }
        checkCudaErrors(cudaEventRecord(stop_event));
        checkCudaErrors(cudaEventSynchronize(stop_event));

        float elapsed_ms = 0.0f;
        checkCudaErrors(cudaEventElapsedTime(&elapsed_ms, start_event, stop_event));
        checkCudaErrors(cudaEventDestroy(start_event));
        checkCudaErrors(cudaEventDestroy(stop_event));

        const float avg_ms = elapsed_ms / options.iterations;
        const double pixels = static_cast<double>(oSrcSize.width) * oSrcSize.height;
        const double megapixels_per_second = (pixels / (avg_ms / 1000.0)) / 1.0e6;

        std::cout << std::fixed << std::setprecision(3)
                  << "Average kernel time: " << avg_ms << " ms ("
                  << megapixels_per_second << " MPix/s)" << std::endl;

        // declare a host image for the result
        npp::ImageCPU_8u_C1 oHostDst(oDeviceDst.size());
        // and copy the device result data into it
        oDeviceDst.copyTo(oHostDst.data(), oHostDst.pitch());

        saveImage(sResultFilename, oHostDst);
        std::cout << "Saved image: " << sResultFilename << std::endl;

        exit(EXIT_SUCCESS);
    }
    catch (npp::Exception &rException)
    {
        std::cerr << "Program error! The following exception occurred: \n";
        std::cerr << rException << std::endl;
        std::cerr << "Aborting." << std::endl;

        exit(EXIT_FAILURE);
    }
    catch (...)
    {
        std::cerr << "Program error! An unknown type of exception occurred. \n";
        std::cerr << "Aborting." << std::endl;

        exit(EXIT_FAILURE);
        return -1;
    }

    return 0;
}
