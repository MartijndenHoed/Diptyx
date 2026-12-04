#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <esp_log.h>
#include <map>
#include "tinyxml2.h"
#include "ZipFile.h"
#include "CbzParser.h"
#include "device.h"
#include <cstdio>
#include "styleHandler.h"
#include "esp_timer.h"

#define TAG "CBZ"

bool checkImageExtension(const std::string& fileName)
{
    if (fileName.empty() || fileName[0] == '.')
    {
        return false;
    }

    std::string extension = fileName.substr(fileName.find_last_of('.') + 1);

    // Convert extension to lowercase
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    return extension == "jpg" ||
           extension == "jpeg" ||
           extension == "png";
}

CbzParser::CbzParser(const std::string &path)
    : FileParser(path),
      filePath(path),zip(path.c_str())
{
}

int CbzParser::getCurrentPageInChapter(int currentPage)
{
    return currentPage%2;
}

int CbzParser::getCurrentChapter(int currentPage)
{
    return currentPage/2;
}

bool CbzParser::load(Book *activeBook)
{
    this->activeBook = activeBook;
    activeBook->path = filePath;
    activeBook->author = "CBZ files";
    activeBook->title = activeBook->fileName;

    activeBook->chapterPageCounts.clear();
    activeBook->cachedImages.clear();
    activeBook->totalPageCount = 0;
    activeBook->chapterCount = 0;
    
    fileList = zip.get_file_list();
    for(int i=0;i<fileList.size();i++)
    {
       if(checkImageExtension(fileList[i])) 
       {
            imageList.push_back(fileList[i]);
       }
    }
    std::sort(imageList.begin(), imageList.end());
    int pages = imageList.size();
    if(pages%2) pages+=1;
    activeBook->totalPageCount = pages;
    for(int i=0;i<pages/2;i++)
    {
        activeBook->chapterPageCounts.push_back(2);
    }

        char *meta_info = (char *)zip.read_file_to_memory("ComicInfo.xml");
    if (!meta_info)
    {
    ESP_LOGE(TAG, "Could not find ComicInfo.xml");
    return true;
    }
    

    tinyxml2::XMLDocument comicInfoDoc;
    auto result = comicInfoDoc.Parse(meta_info);
    // finished with the data as it's been parsed
    free(meta_info);
    if (result != tinyxml2::XML_SUCCESS)
    {
        ESP_LOGE(TAG, "Could not parse META-INF/container.xml");
        return true;
    }
    auto comicInfoElement = comicInfoDoc.FirstChildElement("container");
    if (!comicInfoElement)
    {
        ESP_LOGE(TAG, "Could not find container element in META-INF/container.xml");
        return true;
    }

    auto title = comicInfoElement->FirstChildElement("Title");
    if (title)
    {
        activeBook->title = title->GetText();
    }

    auto writer = comicInfoElement->FirstChildElement("Writer");
    if (writer)
    {
        activeBook->author = writer->GetText();
    }

    return true;
}

int CbzParser::getTOCLength()
{
    return activeBook->totalPageCount/2;
}

int CbzParser::getChapterIndexFromTOCindex(int TOCitemIndex)
{
    return TOCitemIndex;
}

int CbzParser::getTocIndexFromChapterindex(int ChapteritemIndex)
{
    return ChapteritemIndex;
}

std::string CbzParser::getPath() {
  return filePath;
}

std::string CbzParser::getCoverImagePath() {
  return "";
}

std::string CbzParser::getTOCItemTitle(int chapterIndex) {
    return std::to_string(chapterIndex*2+1) + "-" + std::to_string(chapterIndex*2+2);
}


bool CbzParser::renderPageToBuffers(int pageNumber, unsigned char *leftScreenBuffer, unsigned char *rightScreenBuffer, int pageCacheIndex)
{
    //decode image, and render it to the pages
    Device::getInstance().renderer->framebuffer = leftScreenBuffer;
    Device::getInstance().renderer->clearScreenBuffer();
    ESP_LOGE(TAG, "rendering page %d",pageNumber);
    int time = esp_timer_get_time();
    ESP_LOGI(TAG, "timestamp 1 %d %d",1,esp_timer_get_time());
    if(pageNumber<imageList.size())
    {
        Image image_left = Image(imageList[pageNumber],getPath());
         
        //image_left.prepare()
        image_left.zip = &(this->zip);
        image_left.decodeAndScale(480,648);
        image_left.floydSteinbergDither();
        Device::getInstance().renderer->drawImage(image_left,0,0);
    }
ESP_LOGI(TAG, "timestamp 2 %d %d",1,esp_timer_get_time());
    Device::getInstance().renderer->framebuffer = rightScreenBuffer;
    Device::getInstance().renderer->clearScreenBuffer();
    if(pageNumber+1<imageList.size())
    {
        Image image_right = Image(imageList[pageNumber+1],getPath());
        //image_right.prepare();
        image_right.zip = &(this->zip);
        image_right.decodeAndScale(480,648);
        image_right.floydSteinbergDither();
        Device::getInstance().renderer->drawImage(image_right,0,0);
    }
    ESP_LOGI(TAG, "timestamp 3 %d %d",1,esp_timer_get_time());
    int newTime = esp_timer_get_time();
    ESP_LOGI(TAG, "delta time %d",newTime - time);
    pageImagePresent[pageCacheIndex] = true;
    return true;
}

bool CbzParser::indexChapters() {
    //cbz files don't really need indexing; each image is a single page
    activeBook->chapterPageCounts.clear();
    activeBook->cachedImages.clear();
    activeBook->totalPageCount = 0;
    activeBook->chapterCount = 0;
    
    fileList = zip.get_file_list();

    for(int i=0;i<fileList.size();i++)
    {
       if(checkImageExtension(fileList[i])) 
       {
            imageList.push_back(fileList[i]);
       }
    }
    std::sort(imageList.begin(), imageList.end());
    int pages = imageList.size();
    if(pages%2) pages+=1;
    activeBook->totalPageCount = pages;
    for(int i=0;i<pages/2;i++)
    {
        activeBook->chapterPageCounts.push_back(2);
    }

    return true;
}

bool CbzParser::blockPageOverlay() {
    return true;
}