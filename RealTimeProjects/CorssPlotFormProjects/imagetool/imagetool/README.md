imagetool

imagetool is a small C++ command-line program that joins two or more PNG images side by side into one PNG. It runs on macOS and Windows.

Usage
imagetool <a.png> <b.png> <out.png>
At least two input PNGs are required, and the last argument is the output file.
Inputs are placed left to right in the order given.
The output width is the sum of the input widths. The output height is the tallest input. Shorter images get white space below them.
The output is always an RGB PNG, even if the inputs are gray or have transparency.

Example (Mac):

./imagetool frame1.png frame2.png merged.png

Example (Windows, MSYS2 UCRT64):

./imagetool.exe C:/Projects/frames/frame1.png C:/Projects/frames/frame2.png C:/Projects/frames/merged.png
Supported and unsupported input
Feature	Status
PNG files with 8-bit depth	Supported
Color types: gray, RGB, gray+alpha, RGBA	Supported
Filter types 0 to 4 (None, Sub, Up, Average, Paeth)	Supported
Interlaced PNG (Adam7)	Not supported
Bit depths other than 8 (1, 2, 4, 16)	Not supported
Palette PNG (color type 3)	Not supported
JPG, BMP, or other formats	Not supported

Alpha is ignored during merge: the output takes the RGB values of each pixel and has no transparency.

Build

Both platforms need zlib. The build uses the same four source files.

Mac (Terminal, from the Xcode Release folder or the source folder):

g++ -std=c++17 main.cpp png_utils.cpp Merge.cpp PngWriter.cpp -o imagetool -lz

Windows (MSYS2 UCRT64):

g++ -std=c++17 main.cpp png_utils.cpp Merge.cpp PngWriter.cpp -o imagetool.exe -lz

In Xcode, add all source and header files to the imagetool target and link libz.tbd.

Source files
File	Purpose
main.cpp	Reads arguments, checks inputs, decodes, merges, and reports the result. Contains only main().
png_utils.hpp / .cpp	Reading PNG files: signature check, chunk parsing, IDAT collection, zlib decompression, filter reversal, and decodePng(). Also defines the Image struct.
Merge.hpp / .cpp	mergeRow(): builds the combined RGB pixel buffer and passes it to the writer.
PngWriter.hpp / .cpp	writePng(): writes an RGB buffer as a valid PNG using filter type 0 and zlib compression.
How it works
Check. Each input's first 8 bytes are compared with the PNG signature (137 80 78 71 13 10 26 10). A non-PNG stops the program before any decoding.
Decode (decodePng):
Read width, height, bit depth, and color type from the IHDR chunk.
Join the data of all IDAT chunks.
Decompress the joined data with zlib. The result has one filter-type byte before each row.
Reverse the filter on each row, using the already restored row above.
Merge (mergeRow): for each output pixel, find which input it falls in, convert gray to RGB if needed, and write white where an image is shorter.
Write (writePng): add the filter byte 0 to each row, compress with zlib, then write the signature, IHDR, IDAT, and IEND chunks. Each chunk includes a CRC32 checksum.
PNG filters

PNG stores each row as differences from a prediction, which compresses better. Each row begins with a filter-type byte:

0 None: the value is stored as is.
1 Sub: prediction is the pixel to the left.
2 Up: prediction is the pixel above.
3 Average: prediction is the average of the left and above pixels.
4 Paeth: prediction is whichever of left, above, or upper-left is closest to left + above - upper-left.

Each stored byte is added to its prediction, modulo 256, to get the real value.

Limits
Maximum width or height of any input is 16384 pixels.
The merged width must also stay within 16384 pixels.
The whole image is held in memory, so very large inputs use a lot of RAM.
The output file name is not checked. Naming it .ppm still writes PNG data.
Input CRC values are not verified. A damaged file may decode with wrong pixels rather than fail.
Only the merge operation exists. Margin, filters, and grayscale were removed from the program.
Testing done
Test	Mac	Windows
Two 1280×720 PNG frames merged	Passed, output 2560×720	Passed
Three frames merged	Passed, output 3840×720	Passed, 3840×720
Four frames merged	Passed, output 5120×720	Not run
Screen capture with Average/Paeth filters merged	Passed	Passed
Non-PNG input (JPG) rejected	Passed	Not run
Output checked with file command	Passed	Passed
