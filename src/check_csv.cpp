#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cctype>
#include <filesystem>
namespace fs = std::filesystem;
// 检查字符串是否为空串或全0
bool isEmptyOrAllZero(const std::string& str) {
    if (str.empty()) {
        return true;
    }
    for (char c : str) {
        if (!std::isspace(c) && c != '0') {
            return false;
        }
    }
    return true;
}

// 检查一行数据是否符合要求
bool checkRow(const std::string& line, const std::vector<std::string>& requiredFields) {
    std::istringstream iss(line);
    std::vector<std::string> fields;
    std::string field;

    // 解析 CSV 行
    while (std::getline(iss, field, ',')) {
        fields.push_back(field);
    }

    // 检查所有行字段是否完整
    if (fields.size() <= requiredFields.size()) {
        return false;
    }

    // 检查必填字段是否为空串或全0
    for (size_t i = 0; i < requiredFields.size(); ++i) {

    	if (isEmptyOrAllZero(fields[i])) {
    	    return false;
    	}

    }

    return true;
}

// 检查单个文件
void processFile(const fs::path& filePath, const std::vector<std::string>& requiredFields) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "无法打开文件: " << filePath << std::endl;
        return;
    }

    std::string line;
    int validRows = 0;
    int invalidRows = 0;

    // 读取文件的每一行并检查
    while (std::getline(file, line)) {
        if (checkRow(line, requiredFields)) {
            ++validRows;
        } else {
            ++invalidRows;
        }
    }

    file.close();

    // 输出结果
    std::cout << "文件: " << filePath.filename() << "\n";
    std::cout << "合格行数: " << validRows << "\n";
    std::cout << "不合格行数: " << invalidRows << "\n";
    std::cout << "--------------------------\n";
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "用法: " << argv[0] << " <目录路径>" << std::endl;
        return 1;
    }

    fs::path dirPath(argv[1]);
    if (!fs::is_directory(dirPath)) {
        std::cerr << "输入路径不是有效的目录: " << dirPath << std::endl;
        return 1;
    }

    std::vector<std::string> requiredFields = {
        "create_time", "latitude", "longitude", "altitude", "state", "mode", "is_tdd",
        "MCC", "MNC", "cellID", "PCID", "earfcn", "freq_band_ind", "UL_bandwidth",
        "DL_bandwidth", "TAC", "RSRP"
    };

    // 遍历目录中的所有 .csv 文件
    for (const auto& entry : fs::directory_iterator(dirPath)) {
        if (entry.is_regular_file() && entry.path().extension() == ".csv") {
            processFile(entry.path(), requiredFields);
        }
    }

    return 0;
}
