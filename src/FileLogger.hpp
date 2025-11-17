#pragma once

#include <string>
#include <fstream>
#include <mutex>

namespace trc20tools {

class FileLogger {
public:
    // 初始化日志文件
    static bool initialize(const std::string& filename);
    
    // 记录地址和私钥
    static void logAddress(const std::string& address, const std::string& privateKey, const std::string& prefix);
    
    // 关闭日志文件
    static void close();
    
    // 检查是否已初始化
    static bool isInitialized() { return m_initialized; }

private:
    static std::ofstream m_file;
    static std::mutex m_mutex;
    static bool m_initialized;
    static std::string m_filename;
};

} // namespace trc20tools
