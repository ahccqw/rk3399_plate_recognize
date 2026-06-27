#include "image_ocr.h"
#include <iostream>
#include <map>
#include <string>

// 引入百度OCR SDK头文件
#include "ocr.h" 

using namespace std;

// ==================== 配置区：统一的密钥配置 ====================
static const string APP_ID     = "123593937"; 
static const string API_KEY    = "e39oNMecUYKSENqoY6YEbM3Z";
static const string SECRET_KEY = "bCWwleTZSkeeAfwmeFXKvh99AScFPcha";
// ===================================================================
aip::Ocr client(APP_ID, API_KEY, SECRET_KEY);

int recognize_plate(const char* filename, char* plate_num, char* plate_color) {
    if (filename == nullptr) {
        cout << "Error: Filename cannot be null." << endl;
        return -1;
    }

    Json::Value result;
    map<string, string> options;
    options["multi_detect"] = "true";

    string image_content;
    aip::get_file_content(filename, &image_content);

    result = client.license_plate(image_content, options);

    // 【关键修改】检查 API 是否返回了错误码
    if (result.isMember("error_code") && result["error_code"].asInt() != 0) {
        cout << "API Error: " << result["error_msg"].asString() << endl;
        return -1; // 识别失败
    }

    // 尝试获取结果
    try {
        string number = result["words_result"][0]["number"].asString();
        string color = result["words_result"][0]["color"].asString();

        // 【关键修改】将 C++ string 拷贝到 C 语言字符数组中
        strcpy(plate_num, number.c_str());
        strcpy(plate_color, color.c_str());

        printf("识别成功 -> 车牌: %s, 颜色: %s\n", plate_num, plate_color);
        return 0; // 返回成功
    } catch (...) {
        // 防止因为 JSON 结构不对导致程序崩溃
        cout << "Parse JSON Error or No Result found." << endl;
        return -1;
    }
}


void recognize_text(const char* filename) {
	if (filename == nullptr) {
		cout << "Error: Text image filename cannot be null." << endl;
		return;
	}

	Json::Value result;

	map<string, string> options;
	options["language_type"]    = "CHN_ENG";
	options["detect_direction"] = "true";
	options["detect_language"]  = "true";
	options["probability"]      = "true";

	string image_content;
	aip::get_file_content(filename, &image_content);
	result = client.general_basic(image_content, options);

	cout << result.toStyledString() << endl;
}
