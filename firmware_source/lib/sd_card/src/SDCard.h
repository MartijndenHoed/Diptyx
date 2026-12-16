#pragma once

#include <hal/gpio_types.h>
#include <driver/sdmmc_types.h>
#include <driver/sdspi_host.h>

#include <string>

class SDCard
{
private:
  std::string m_mount_point;
  sdmmc_card_t *m_card;
  sdmmc_host_t m_host = SDSPI_HOST_DEFAULT();

public:
  SDCard(const char *mount_point,gpio_num_t clk, gpio_num_t cmd, gpio_num_t d0);
  ~SDCard();
  const std::string &get_mount_point() { return m_mount_point; }
  // First cluster of a directory under the mount point, or 0 for the root or if it
  // cannot be opened. FAT has no inode numbers and the VFS layer reports st_ino as 0,
  // so this is the only way to tell whether two paths name the same directory. It
  // reads a FatFS internal and lives alone in SDCardFatfs.cpp for that reason.
  uint32_t directoryCluster(const std::string &path);
  bool mountedSuccesfully = false;
};