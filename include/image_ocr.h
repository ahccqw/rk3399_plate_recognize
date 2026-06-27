#ifndef IMAGE_OCR_H
#define IMAGE_OCR_H

#include <string>

/**
 * @brief 识别车牌信息
 * @param filename 本地车牌图片路径
 */
int recognize_plate(const char* filename, char* plate_num, char* plate_color);

/**
 * @brief 识别图片中的通用文字
 * @param filename 本地图片路径
 */
void recognize_text(const char* filename);

#endif // IMAGE_OCR_H
