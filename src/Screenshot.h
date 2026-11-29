// Screenshot.h
// Saves the current frame as a .bmp file (BMP writer written by hand, no image library).
#pragma once
#include <string>

bool saveScreenshotBMP(const std::string& fileName, int width, int height);
