#include <iostream>
#include <algorithm> // 先包含algorithm头文件，确保std::find的正确声明
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cctype>
#include <filesystem>
#include <regex>
namespace fs = std::filesystem;

// 检查字符串是否为空串或全0
bool isEmptyOrAllZero(const std::string &str) {
    std::string trimmed = str;
    trimmed.erase(0, trimmed.find_first_not_of(" \t")); // Trim leading spaces
    trimmed.erase(trimmed.find_last_not_of(" \t") + 1); // Trim trailing spaces

    if (trimmed.empty()) {
        return true;
    }

    // Check for null characters
    if (trimmed.find('\0') != std::string::npos) {
        return true;
    }

    // Use regex to check if the string is a valid numeric representation of 0
    std::regex zeroRegex(R"(^[+-]?(0+(\.0*)?|\.0+)$)");
    return std::regex_match(trimmed, zeroRegex);
}
// 去除字段两侧的引号
std::string stripQuotes(const std::string &str) {
    if (str.size() >= 2 && str.front() == '"' && str.back() == '"') {
        return str.substr(1, str.size() - 2);
    }
    return str;
}

// 检查一行数据是否符合要求
bool checkRow(const std::vector<std::string> &fields,
		const std::vector<std::string> &requiredFields,
		const std::vector<std::string> &headers) {
	if (fields.size() < headers.size()) {
		return false;
	}

	for (const auto &requiredField : requiredFields) {
		auto it = std::find(headers.begin(), headers.end(), requiredField);
		if (it == headers.end()) {
			return false; // Required field not found in headers
		}
		size_t index = std::distance(headers.begin(), it);
		if (isEmptyOrAllZero(fields[index])) {
			return false; // Required field is empty or all zeros
		}
	}

	return true;
}

// 检查单个文件
void processFile(const fs::path &filePath) {
	std::ifstream file(filePath);
	if (!file.is_open()) {
		std::cerr << "无法打开文件: " << filePath << std::endl;
		return;
	}

	std::string line;
	std::vector<std::string> headers;
	int validRows = 0;
	int invalidRows = 0;

	// 读取字段名称（第一行）
	if (!std::getline(file, line)) {
		std::cerr << "文件为空: " << filePath << std::endl;
		return;
	}
	std::istringstream headerStream(line);
	std::string header;
	while (std::getline(headerStream, header, ',')) {
		headers.push_back(header);
	}

	// 读取数据行（第二行开始）
	while (std::getline(file, line)) {
        // Skip empty lines
        if (line.empty() || std::all_of(line.begin(), line.end(), isspace)) {
            continue;
        }
        if (std::all_of(line.begin(), line.end(), [](char c) { return c == '\0'; })) {
            continue;
        }

		std::istringstream rowStream(line);
		std::vector<std::string> fields;
		std::string field;

		while (std::getline(rowStream, field, ',')) {
			fields.push_back(stripQuotes(field));
		}

		// 动态选择 requiredFields
		auto modeIt = std::find(headers.begin(), headers.end(),
				std::string("mode"));
		if (modeIt == headers.end()) {
			std::cerr << "未找到 mode 字段: " << filePath << std::endl;
			++invalidRows;
			continue;
		}
		size_t modeIndex = std::distance(headers.begin(), modeIt);
		std::string mode = fields[modeIndex];

		std::vector<std::string> requiredFields;
		if (mode == "LTE") {
			requiredFields = { "create_time", "latitude", "longitude",
					"altitude", "state", "mode", "is_tdd", "MCC", "MNC",
					"cellID", "PCID", "earfcn", "freq_band_ind", "UL_bandwidth",
					"DL_bandwidth", "TAC", "RSRP" };
		} else if (mode == "NR5G-SA") {
			requiredFields = { "create_time", "latitude", "longitude",
					"altitude", "state", "mode", "duplex_mode", "MCC", "MNC",
					"cellID", "PCID", "TAC", "ARFCN", "band", "NR_DL_bandwidth",
					"RSRP", "RSRQ"};
		} else {
			++invalidRows;
			continue; // Skip rows with unsupported mode
		}

		// 验证行
		if (checkRow(fields, requiredFields, headers)) {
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

int main(int argc, char *argv[]) {
	if (argc != 2) {
		std::cerr << "用法: " << argv[0] << " <目录路径>" << std::endl;
		return 1;
	}

	fs::path dirPath(argv[1]);
	if (!fs::is_directory(dirPath)) {
		std::cerr << "输入路径不是有效的目录: " << dirPath << std::endl;
		return 1;
	}

	// 遍历目录中的所有 .csv 文件
	for (const auto &entry : fs::directory_iterator(dirPath)) {
		if (entry.is_regular_file() && entry.path().extension() == ".csv1") {
			processFile(entry.path());
		}
	}

	return 0;
}
