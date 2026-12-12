// Builds the image decoder (stb_image, public domain) for profile pictures. PNG, JPEG and BMP only.
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#define STBI_MAX_DIMENSIONS 8192
#include "stb_image.h"
