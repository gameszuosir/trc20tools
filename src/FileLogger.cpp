#include "FileLogger.hpp"
#include <iostream>
#include <iomanip>
#include <ctime>

namespace trc20tools {

std::ofstream FileLogger::m_file;
std::mutex FileLogger::m_mutex;
bool FileLogger::m_initialized = false;
std::string FileLogger::m_filename;

bool FileLogger::initialize(const std::string& filename) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (m_initialized) {
        m_file.close();
    }
    
    m_filename = filename;
    m_file.open(filename, std::ios::app);
    
    if (!m_file.is_open()) {
        return false;
    }
    
    // 写入文件头（如果是新文件）
    if (m_file.tellp() == 0) {
        m_file << "========================================\n";
        m_file << "TRC20 Address Generator Results\n";
        m_file << "========================================\n";
        m_file << "Generated addresses and private keys\n";
        m_file << "WARNING: Keep private keys secure!\n";
        m_file << "========================================\n\n";
    }
    
    m_initialized = true;
    return true;
}

void FileLogger::logAddress(const std::string& address, const std::string& privateKey, const std::string& prefix) {
    if (!m_initialized || !m_file.is_open()) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // 获取当前时间
    auto now = std::time(nullptr);
    auto* timeinfo = std::localtime(&now);
    
    // 写入记录
    m_file << "[" << std::put_time(timeinfo, "%Y-%m-%d %H:%M:%S") << "]\n";
    m_file << "Prefix: " << prefix << "\n";
    m_file << "Address: " << address << "\n";
    m_file << "Private Key: " << privateKey << "\n";
    m_file << "----------------------------------------\n\n";
    
    // 立即刷新到磁盘
    m_file.flush();
}

void FileLogger::close() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (m_file.is_open()) {
        m_file.close();
    }
    
    m_initialized = false;
}

} // namespace trc20tools
