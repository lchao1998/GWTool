/**
* @file         IniReader.hpp
* @brief        INI configuration reader,
* @details      Just read  INI configuration value for logger class
* @author       xu.qiang@zlingsmart.com
* @date         2023-06-16
* @version      v0.0.1
* @copyright    Copyright (c) 2022, zlingsmart Corporation.
**********************************************************************************
* @attention 
* 
* @par modity log:
* <table>
* <tr><th>Date        <th>Version  <th>Author    <th>Description
* <tr><td>2022/02/10  <td>v0.0.1   <td>          <td>Create
* </table>
*
**********************************************************************************
*/
#pragma once
#include <string>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <type_traits>
namespace ZL {
class IniReader {
public:
    /**
     * @brief load ini configuration file.
     * @detail read all of the ini content 
     * 
     * @param[in] filePath the path of ini configuration
     * @retval true: success; false: failed 
     * @exception throw error mesasage 
    */
    bool load(const std::string& filePath) {
        std::ifstream file(filePath);
        if (!file) {
           // throw std::runtime_error("Failed to open file: " + filePath);
            return false;
        }

        std::string line;
        std::string currentSection;
        while (std::getline(file, line)) {
            processLine(line, currentSection);
        }

        file.close();
        return true;
    }

    /**
     * @brief getValue function.
     * @detail a template function  to get the value from ini configuration content.
     * 
     * @param[in] filePath the path of ini configuration
     * @retval null
     * 
     * @note you can set a default value when ini has no value you want to get.
    */
    
	template<typename T>
    T getValue(const std::string& section, const std::string& key, const T& defaultValue) const {
        const auto& it = data.find(section);
        if (it != data.end()) {
            const auto& sectionData = it->second;
            const auto& valueIt = sectionData.find(key);
            if (valueIt != sectionData.end()) {
                if constexpr (std::is_same_v<T, std::string>) {
                    std::string value = valueIt->second;
                    return value;
                }else{
                    std::stringstream ss(valueIt->second);
                    T value;
                    ss >> value;
                    return value;
                }
                std::string value = valueIt->second;
                return value;
            }
        }
        return defaultValue;
    }
    /**
     * @brief check whether ini configuration has the section that you input.
     * 
     * @param[in] section application name.
     * @retval find :true; not find: false.
    */
    bool checkSection(const std::string& section){
        const auto& it = data.find(section);
        if(it != data.end())
            return true;
        return false;
    }
private:

    /**
     * @brief processLine function.
     * @detail a template function  to get the value from ini configuration content.
     * 
     * @param[in] filePath the path of ini configuration
     * @retval null
     * 
     * @note you can set a default value when ini has no value you that want to get.
    */
    void processLine(const std::string& line, std::string& currentSection) {
        if (line.empty()) {
            return;
        }

        if (line[0] == ';') {
            return;  // Skip comments
        }

        if (line[0] == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            return;
        }

        size_t equalsPos = line.find('=');
        if (equalsPos != std::string::npos) {
            std::string key = line.substr(0, equalsPos);
            std::string value = line.substr(equalsPos + 1);
            data[currentSection][key] = value;
        }
    }

    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> data;
};
} // namespace ZL