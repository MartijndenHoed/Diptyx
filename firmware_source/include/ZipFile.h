#pragma once
#include <vector>
#include <string>
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#include "miniz_custom.h"

class ZipFile
{
private:
  std::string m_filename;
  mz_zip_archive m_zip_archive = {};

public:
  ZipFile(const char *filename);
  ~ZipFile();
  // read a file from the zip file allocating the required memory for the data
  uint8_t *read_file_to_memory(const char *filename, size_t *size = nullptr);
  bool read_file_to_file(const char *filename, const char *dest);
  std::vector<std::string> get_file_list();
};