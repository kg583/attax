#ifndef CRAMMER_H
#define CRAMMER_H

#include <string>
#include "params.h"


std::string encode(const int64_t arr[NUM_INPUTS], bool offset_mode);
std::string cram(const int64_t arr[NUM_INPUTS]);
std::string compress_int_array(const int64_t arr[NUM_INPUTS]);
std::string ascii_shorten(const int64_t arr[NUM_INPUTS]);

#endif
