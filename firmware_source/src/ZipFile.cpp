
#include <esp_log.h>
#include "ZipFile.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TAG "ZIP"


ZipFile::ZipFile(const char *filename)
{
  m_filename = filename;
    memset(&m_zip_archive, 0, sizeof(m_zip_archive));
   // vTaskDelay(5);
//ESP_LOGE(TAG, "OPENING A NEW ZIP FILE");
    bool status = mz_zip_reader_init_file(&m_zip_archive, m_filename.c_str(), 0);
    if (!status)
    {
      ESP_LOGE(TAG, "mz_zip_reader_init_file() failed!\n");
      ESP_LOGE(TAG, "Error %s\n", mz_zip_get_error_string(m_zip_archive.m_last_error));
    }

}

ZipFile::~ZipFile()
{
  mz_zip_reader_end(&m_zip_archive);
  //ESP_LOGE(TAG, "CLOSING A NEW ZIP FILE");
  //vTaskDelay(5);
}

// read a file from the zip file allocating the required memory for the data
uint8_t *ZipFile::read_file_to_memory(const char *filename, size_t *size)
{
  // open up the epub file using miniz
  uint64_t t0 = esp_timer_get_time();
  // find the file
  mz_uint32 file_index = 0;
  if (!mz_zip_reader_locate_file_v2(&m_zip_archive, filename, nullptr, 0, &file_index))
  {
    ESP_LOGE(TAG, "Could not find file %s", filename);
    return nullptr;
  }
  uint64_t t1 = esp_timer_get_time();
  uint64_t t2 = esp_timer_get_time();
  // get the file size - we do this all manually so we can add a null terminator to any strings
  mz_zip_archive_file_stat file_stat;
  if (!mz_zip_reader_file_stat(&m_zip_archive, file_index, &file_stat))
  {
    ESP_LOGE(TAG, "mz_zip_reader_file_stat() failed!\n");
    ESP_LOGE(TAG, "Error %s\n", mz_zip_get_error_string(m_zip_archive.m_last_error));
    return nullptr;
  }
  uint64_t t3 = esp_timer_get_time();
  // allocate memory for the file
  size_t file_size = file_stat.m_uncomp_size;
  uint8_t *file_data = (uint8_t *)calloc(file_size + 1, 1);
  if (!file_data)
  {
    ESP_LOGE(TAG, "Failed to allocate memory for %s\n", file_stat.m_filename);
    return nullptr;
  }
  uint64_t t4 = esp_timer_get_time();
  // read the file
  bool status = mz_zip_reader_extract_to_mem(&m_zip_archive, file_index, file_data, file_size, 0);
  if (!status)
  {
    ESP_LOGE(TAG, "mz_zip_reader_extract_to_mem() failed!\n");
    ESP_LOGE(TAG, "Error %s\n", mz_zip_get_error_string(m_zip_archive.m_last_error));
    free(file_data);
    return nullptr;
  }
  uint64_t t5 = esp_timer_get_time();
  // Close the archive, freeing any resources it was using
  // return the size if required
  if (size)
  {
    *size = file_size;
  }
  ESP_LOGI(TAG,
         "ZIP timings (ms): init=%.2f, locate=%.2f, stat=%.2f, alloc=%.2f, extract=%.2f",
         (t1 - t0) / 1000.0,
         (t2 - t1) / 1000.0,
         (t3 - t2) / 1000.0,
         (t4 - t3) / 1000.0,
         (t5 - t4) / 1000.0);
  return file_data;
}
bool ZipFile::read_file_to_file(const char *filename, const char *dest)
{
  // Run through the archive and find the requiested file
  for (int i = 0; i < (int)mz_zip_reader_get_num_files(&m_zip_archive); i++)
  {
    mz_zip_archive_file_stat file_stat;
    if (!mz_zip_reader_file_stat(&m_zip_archive, i, &file_stat))
    {
      ESP_LOGE(TAG, "mz_zip_reader_file_stat() failed!\n");
      ESP_LOGE(TAG, "Error %s\n", mz_zip_get_error_string(m_zip_archive.m_last_error));
      return false;
    }
    // is this the file we're looking for?
    if (strcmp(filename, file_stat.m_filename) == 0)
    {
      ESP_LOGI(TAG, "Extracting %s\n", file_stat.m_filename);
      mz_zip_reader_extract_file_to_file(&m_zip_archive, file_stat.m_filename, dest, 0);
      return true;
    }
  }
  return false;
}


std::vector<std::string> ZipFile::get_file_list()
{
  std::vector<std::string> fileList;
  // Run through the archive and find the requested file
  for (int i = 0; i < (int)mz_zip_reader_get_num_files(&m_zip_archive); i++)
  {
    mz_zip_archive_file_stat file_stat;
    if (!mz_zip_reader_file_stat(&m_zip_archive, i, &file_stat))
    {
      ESP_LOGE(TAG, "mz_zip_reader_file_stat() failed!\n");
      ESP_LOGE(TAG, "Error %s\n", mz_zip_get_error_string(m_zip_archive.m_last_error));
      return {};
    }
    if (!file_stat.m_is_directory)
    {
        fileList.emplace_back(file_stat.m_filename);
    }
  }
  return fileList;
}
