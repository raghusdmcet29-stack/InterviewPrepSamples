//
//  Merge.hpp
//  imagetool
//
//  Created by Anussha on 18/12/26.
//

#ifndef Merge_hpp
#define Merge_hpp

#include <string>
#include <vector>
#include "png_utils.hpp"

// Places all images side by side, left to right, and writes one PNG.
// The total width is the sum of all widths. The height is the tallest image.
// Shorter images get white space below them.
bool mergeRow(const std::vector<Image>& images, const std::string& outPath);

#endif /* Merge_hpp */
