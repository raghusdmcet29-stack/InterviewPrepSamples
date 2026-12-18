//
//  PngWriter.hpp
//  imagetool
//
//  Created by Anussha on 18/12/26.
//

#ifndef PngWriter_hpp
#define PngWriter_hpp

#include <cstdint>
#include <string>
#include <vector>

// Writes an 8-bit RGB image as a PNG file.
//
// Parameters:
//   path   - the output file name, for example "merged.png"
//   width  - image width in pixels
//   height - image height in pixels
//   rgb    - the pixels, 3 bytes each (R, G, B), row by row from top to bottom.
//            Its size must be width * height * 3.
//
// Returns true if the file was written, false otherwise.
bool writePng(const std::string& path, std::uint32_t width, std::uint32_t height,
              const std::vector<unsigned char>& rgb);

#endif /* PngWriter_hpp */
