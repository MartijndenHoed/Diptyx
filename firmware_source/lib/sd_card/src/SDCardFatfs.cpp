// The one place that reaches below the VFS layer into FatFS; see SDCard.h

#include "SDCard.h"
#include "ff.h"
#include "diskio_sdmmc.h"

uint32_t SDCard::directoryCluster(const std::string &path)
{
    if (!mountedSuccesfully || path.compare(0, m_mount_point.size(), m_mount_point) != 0) return 0;
    // FatFS names volumes by drive number rather than by the VFS mount point
    std::string fatPath = std::to_string(ff_diskio_get_pdrv_card(m_card)) + ":" + path.substr(m_mount_point.size());
    if (fatPath.back() == ':') fatPath += "/";
    FF_DIR dir;
    if (f_opendir(&dir, fatPath.c_str()) != FR_OK) return 0;
    // obj.sclust is declared in ff.h but is not part of the documented FatFS API
    uint32_t cluster = dir.obj.sclust;
    f_closedir(&dir);
    return cluster;
}
